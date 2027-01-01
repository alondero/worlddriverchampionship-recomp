#include "leaderboard_client.h"
#include "atomic_file.h"
#include "log.h"
#include "ui/game_names.h"
#include "json/json.hpp"
#include <algorithm>

namespace wdc::leaderboard {
namespace {
constexpr size_t most_settings_bytes = 1 << 20, most_list_bytes = 256 * 1024, most_name = 32, most_friends = 50, most_waiting = 200;
constexpr int32_t longest_race_ms = 36'000'000;

std::string plain(const std::string& text) {
    std::string result;
    for (const char c : text)
        if (c >= ' ' && c <= '~' && result.size() < most_name) result += c;
    const size_t first = result.find_first_not_of(' '), last = result.find_last_not_of(' ');
    return first == std::string::npos ? std::string{} : result.substr(first, last - first + 1);
}
std::string escaped(const std::string& text) {
    std::string result;
    for (const unsigned char c : text) {
        constexpr const char* digits = "0123456789ABCDEF";
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == '.') result += char(c);
        else ((result += '%') += digits[c >> 4]) += digits[c & 15];
    }
    return result;
}
bool good_id(const std::string& id) {
    return !id.empty() && id.size() <= 64 && std::ranges::all_of(id, [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_'; });
}
std::string failure(const http::Response& response) {
    if (response.status == 0) return response.problem;
    if (response.status == 404) return "the server does not have it";
    if (response.status >= 500) return "the server has a problem (" + std::to_string(response.status) + ")";
    return "the server refused (" + std::to_string(response.status) + ")";
}
}

std::optional<std::string> clean_url(std::string url) {
    constexpr const char* blanks = " \t\r\n"; // around a pasted one; within it they are wrong
    url.erase(0, url.find_first_not_of(blanks));
    url.erase(url.find_last_not_of(blanks) + 1);
    while (url.ends_with('/')) url.pop_back();
    const size_t scheme = url.starts_with("https://") ? 8 : url.starts_with("http://") ? 7 : 0;
    if (scheme == 0 || url.size() <= scheme || url.size() > 500 || url[scheme] == '/') return std::nullopt;
    if (std::ranges::any_of(url, [](char c) { return c <= ' ' || c > '~' || c == '?' || c == '#' || c == '@' || c == '\\' || c == '"'; })) return std::nullopt;
    return url;
}
std::vector<std::string> split_names(const std::string& text) {
    std::vector<std::string> names;
    for (size_t at = 0; at <= text.size() && names.size() < most_friends;) {
        const size_t end = std::min(text.find(',', at), text.size());
        if (auto name = plain(text.substr(at, end - at)); !name.empty()) names.push_back(std::move(name));
        at = end + 1;
    }
    return names;
}
std::string join_names(const std::vector<std::string>& names) {
    std::string text;
    for (const auto& name : names) text += (text.empty() ? "" : ", ") + name;
    return text;
}

std::string list_url(const std::string& base, const Query& query, const std::vector<std::string>& friends) {
    const auto& race = query.board.race;
    std::string url = base + "/v1/ghosts?course=" + std::to_string(race.place) + "&layout=" + std::to_string(race.layout) + "&reversed=" + (race.reversed ? "1" : "0") +
        "&mirrored=" + (race.mirrored ? "1" : "0") + "&laps=" + std::to_string(race.laps);
    if (query.board.car_class) url += std::string("&class=") + query.board.car_class;
    switch (query.view) {
    case View::Top: url += "&view=top"; break;
    case View::Friends: url += "&view=friends&names=" + escaped(join_names(friends)); break;
    case View::Rival: url += "&view=rival&player=" + escaped(query.player) + "&time_ms=" + std::to_string(query.time_ms); break;
    }
    return url;
}
std::optional<std::vector<Entry>> read_list(const std::string& text) {
    const auto json = nlohmann::json::parse(text, nullptr, false);
    if (!json.is_object() || !json.contains("entries") || !json["entries"].is_array()) return std::nullopt;
    std::vector<Entry> entries;
    for (const auto& item : json["entries"]) {
        if (entries.size() == most_entries) break;
        try {
            Entry entry{item.at("id").get<std::string>(), plain(item.at("player").get<std::string>()), item.at("rank").get<int>(), item.at("car").get<int>(),
                item.at("total_ms").get<int32_t>(), item.at("best_lap_ms").get<int32_t>(), {}};
            if (!good_id(entry.id) || entry.rank < 1 || entry.car < 0 || size_t(entry.car) >= ui::car_names.size() || entry.total_ms <= 0 ||
                entry.total_ms > longest_race_ms || entry.best_lap_ms < 0 || entry.best_lap_ms > entry.total_ms) continue;
            if (entry.player.empty()) entry.player = "Player";
            entries.push_back(std::move(entry));
        } catch (const nlohmann::json::exception&) {
        }
    }
    std::ranges::stable_sort(entries, {}, &Entry::total_ms);
    return entries;
}

void Client::open(const std::filesystem::path& data_dir) {
    std::lock_guard lock(mutex);
    if (worker.joinable()) return;
    file = data_dir / "leaderboard.json";
    if (const auto data = files::read(file, most_settings_bytes)) {
        try {
            const auto json = nlohmann::json::parse(data->begin(), data->end());
            chosen.enabled = json.value("enabled", false);
            chosen.upload = json.value("upload", false);
            chosen.url = clean_url(json.value("url", std::string{})).value_or("");
            chosen.friends = split_names(join_names(json.value("friends", std::vector<std::string>{})));
            for (const auto& name : json.value("waiting", std::vector<std::string>{}))
                if (uploads.size() < most_waiting) uploads.push_back(name);
        } catch (const nlohmann::json::exception&) {
            log(LogLevel::Warn, "[wdc] leaderboard.json cannot be read and is not used\n");
            chosen = {};
            uploads.clear();
        }
    }
    now.waiting_uploads = int(uploads.size());
    may_upload = true;
    worker = std::thread([this] { run(); });
}
void Client::close() {
    {
        std::lock_guard lock(mutex);
        closing = true;
        cancelled = true;
    }
    wake.notify_all();
    if (worker.joinable()) worker.join();
}
Settings Client::settings() const {
    std::lock_guard lock(mutex);
    return chosen;
}
void Client::configure(const Settings& settings) {
    {
        std::lock_guard lock(mutex);
        Settings next = settings;
        if (!next.url.empty()) next.url = clean_url(next.url).value_or("");
        next.friends = split_names(join_names(next.friends));
        if (next == chosen) return;
        if (!next.enabled || next.url != chosen.url) {
            cancelled = true;
            wanted_list.reset();
            wanted_ghost.reset();
            now.list = now.download = State::Idle;
            now.entries.clear();
        }
        if (!next.enabled || !next.upload || next.url != chosen.url) { // what was not sent stays here
            uploads.clear();
            now.waiting_uploads = 0;
            now.upload_note.clear();
        }
        chosen = std::move(next);
        may_upload = save_wanted = true;
        ++now.changes;
    }
    wake.notify_all();
}
void Client::list(const Query& query) {
    {
        std::lock_guard lock(mutex);
        now.entries.clear();
        now.board = query.board;
        now.problem.clear();
        ++now.changes;
        if (!chosen.enabled || chosen.url.empty()) {
            now.list = State::Failed;
            now.problem = chosen.enabled ? "no server is set" : "online times are off";
            return;
        }
        now.list = State::Loading;
        wanted_list = query;
        if (work == Work::List) cancelled = true;
    }
    wake.notify_all();
}
void Client::fetch(const Entry& entry) {
    {
        std::lock_guard lock(mutex);
        if (!chosen.enabled || chosen.url.empty()) return;
        now.download = State::Loading;
        now.download_id = entry.id;
        now.download_file.clear();
        now.download_problem.clear();
        ++now.changes;
        wanted_ghost = entry;
        if (work == Work::Ghost) cancelled = true;
    }
    wake.notify_all();
}
void Client::cancel() {
    std::lock_guard lock(mutex);
    wanted_list.reset();
    wanted_ghost.reset();
    if (work == Work::List || work == Work::Ghost) cancelled = true;
    if (now.list == State::Loading) now.list = State::Idle;
    if (now.download == State::Loading) now.download = State::Idle;
    ++now.changes;
}
void Client::offer(const std::string& name, const ghosts::Recording& recording) {
    {
        std::lock_guard lock(mutex);
        if (!chosen.enabled || !chosen.upload || chosen.url.empty() || recording.kind != ghosts::Kind::Ghost || !recording.authentic()) return;
        if (uploads.size() == most_waiting) uploads.pop_front();
        uploads.push_back(name);
        now.waiting_uploads = int(uploads.size());
        may_upload = save_wanted = true;
        ++now.changes;
    }
    wake.notify_all();
}
State Client::state() const {
    std::lock_guard lock(mutex);
    return now;
}

void Client::run() {
    std::unique_lock lock(mutex);
    for (;;) {
        wake.wait(lock, [&] { return closing || save_wanted || wanted_list || wanted_ghost || (may_upload && !uploads.empty()); });
        if (save_wanted) {
            write(lock);
            continue;
        }
        if (closing) return;
        cancelled = false;
        if (wanted_list) load_list(lock);
        else if (wanted_ghost) load_ghost(lock);
        else send_ghost(lock);
        work = Work::None;
        ++now.changes;
    }
}
void Client::load_list(std::unique_lock<std::mutex>& lock) {
    work = Work::List;
    const auto query = *std::exchange(wanted_list, std::nullopt);
    const http::Request request{.url = list_url(chosen.url, query, chosen.friends), .most_bytes = most_list_bytes};
    lock.unlock();
    const auto response = http::send(request, cancelled);
    auto entries = response.ok() ? read_list({response.body.begin(), response.body.end()}) : std::nullopt;
    if (entries) for (auto& entry : *entries) entry.board = query.board;
    lock.lock();
    if (cancelled) return; // whoever did it has said what the list shows now
    now.list = entries ? State::Ready : State::Failed;
    if (entries) now.entries = *entries;
    else now.problem = response.ok() ? "the server's answer cannot be read" : failure(response);
}
void Client::load_ghost(std::unique_lock<std::mutex>& lock) {
    work = Work::Ghost;
    const auto entry = *std::exchange(wanted_ghost, std::nullopt);
    const auto& listed = entry.board.race;
    const http::Request request{.url = chosen.url + "/v1/ghosts/" + entry.id, .most_bytes = ghosts::most_file_bytes};
    lock.unlock();
    std::string problem, added;
    const auto response = http::send(request, cancelled);
    ghosts::Recording recording;
    if (!response.ok()) problem = failure(response);
    else if (problem = ghosts::decode(response.body, recording); problem.empty()) {
        const auto race = ghosts::race_of(recording.setup);
        if (!recording.authentic()) problem = "it was driven with aids, tuning or cheats";
        else if (recording.kind != ghosts::Kind::Ghost || race.mode != ghosts::TimeAttack || !race.same_track(listed) || race.laps != listed.laps || race.car != entry.car ||
            recording.total_ms != entry.total_ms || recording.best_lap_ms != entry.best_lap_ms)
            problem = "it is another race than the list says";
        else if (!cancelled && (added = store.add(recording, true)).empty()) problem = "it could not be saved";
    }
    lock.lock();
    if (cancelled) return;
    now.download = problem.empty() ? State::Ready : State::Failed;
    now.download_problem = problem;
    now.download_file = added;
}
void Client::send_ghost(std::unique_lock<std::mutex>& lock) {
    work = Work::Upload;
    const std::string name = uploads.front();
    const std::string url = chosen.url + "/v1/ghosts";
    const bool wanted = chosen.enabled && chosen.upload && !chosen.url.empty();
    lock.unlock();
    // A ghost that was deleted since is not sent.
    const auto recording = wanted ? store.load(ghosts::Kind::Ghost, name) : std::nullopt;
    http::Response response;
    if (recording) response = http::send({.url = url, .body = ghosts::encode(*recording), .most_bytes = most_list_bytes}, cancelled);
    lock.lock();
    if (recording && cancelled) return; // it is sent the next time, if it is still there
    const bool again = recording && (response.status == 0 || response.status >= 500 || response.status == 429);
    if (again) {
        may_upload = false; // until the next race or start
        now.upload_note = "A ghost waits to be sent: " + failure(response) + ".";
    } else {
        if (!uploads.empty() && uploads.front() == name) uploads.pop_front();
        save_wanted = true;
        if (recording) now.upload_note = response.ok() ? "Sent " + ghosts::time_text(recording->total_ms) + " on " + ghosts::describe_track(ghosts::race_of(recording->setup)) + "."
            : "A ghost was not taken: " + failure(response) + ".";
    }
    now.waiting_uploads = int(uploads.size());
    if (!now.upload_note.empty()) log(LogLevel::Info, "[wdc:leaderboard] %s\n", now.upload_note.c_str());
}
void Client::write(std::unique_lock<std::mutex>& lock) {
    save_wanted = false;
    const nlohmann::json json{{"enabled", chosen.enabled}, {"upload", chosen.upload}, {"url", chosen.url}, {"friends", chosen.friends},
        {"waiting", std::vector<std::string>(uploads.begin(), uploads.end())}};
    const auto path = file;
    lock.unlock();
    if (const auto failed = files::replace(path, json.dump(2) + "\n"); failed)
        log(LogLevel::Error, "[wdc] could not save leaderboard.json: %s\n", failed.message().c_str());
    lock.lock();
}
Client& client() {
    static Client own(saves::store());
    return own;
}
}
