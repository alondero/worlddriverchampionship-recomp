// The leaderboard client against the server of tests/test_leaderboard_client.py, which
// starts this with its address and an empty folder.
#undef NDEBUG
#include "ghost_fixture.h"
#include "leaderboard_client.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string_view>

using namespace wdc;
using namespace std::chrono_literals;
namespace online = wdc::leaderboard;
using State = online::State;
namespace {
using Clock = std::chrono::steady_clock;
State wait_for(online::Client& client, auto done) {
    const auto until = Clock::now() + 30s;
    for (;;) {
        const auto state = client.state();
        if (done(state)) return state;
        assert(Clock::now() < until);
        std::this_thread::sleep_for(2ms);
    }
}
State list(online::Client& client, const online::Query& query) {
    client.list(query);
    return wait_for(client, [](const State& s) { return s.list != State::Loading; });
}
State fetch(online::Client& client, const online::Entry& entry) {
    client.fetch(entry);
    return wait_for(client, [](const State& s) { return s.download != State::Loading; });
}
void no_network() {
    assert(online::clean_url(" https://times.example/wdc/ ") == "https://times.example/wdc" && online::clean_url("http://127.0.0.1:80"));
    for (const char* wrong : {"", "times.example", "file:///etc/passwd", "ftp://a", "https://", "https:///x", "https://a?b", "https://a#b", "https://me:pw@a", "http://a\"b", "https://a b"})
        assert(!online::clean_url(wrong));
    assert((online::split_names(" Ann, ,Bo B ,") == std::vector<std::string>{"Ann", "Bo B"}) && online::join_names({"Ann", "Bo"}) == "Ann, Bo");
    online::Query query{{ghosts::race_of(test_ghost(1000).setup), 'B'}, online::View::Rival, "A&B c", 123};
    assert(online::list_url("http://a", query, {}) == "http://a/v1/ghosts?course=1&layout=1&reversed=0&mirrored=0&laps=2&class=B&view=rival&player=A%26B%20c&time_ms=123");
    query.view = online::View::Friends;
    assert(online::list_url("http://a", query, {"Ann", "Bo"}).ends_with("&view=friends&names=Ann%2C%20Bo"));
    for (const char* wrong : {"", "[]", "{}", "{\"entries\":{}}", "{\"entries\":[", "null"}) assert(!online::read_list(wrong));
    const auto list = online::read_list(R"({"entries":[{"id":"../x","rank":1,"player":"a","car":1,"total_ms":9,"best_lap_ms":9},{"id":"b","rank":1,"player":"a","car":99,
        "total_ms":9,"best_lap_ms":9},{"id":"c","rank":"1"},5,{"id":"d","rank":2,"player":"\u0007 Z\u00e9 ","car":1,"total_ms":20,"best_lap_ms":9},
        {"id":"e","rank":1,"player":"","car":1,"total_ms":10,"best_lap_ms":9}]})");
    assert(list && list->size() == 2 && (*list)[0].id == "e" && (*list)[0].player == "Player" && (*list)[1].player == "Z");
}
}

int main(int argc, char** argv) {
    assert(argc == 3);
    if (std::string_view(argv[1]) == "--template") { // the ghost that the server has
        auto rival = test_ghost(90'000);
        rival.player = "RIVAL";
        const auto data = ghosts::encode(rival);
        std::ofstream(argv[2], std::ios::binary).write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        rival.rules = R"({"abs":1})";
        const auto aided = ghosts::encode(rival);
        std::ofstream(std::string(argv[2]) + "-aided", std::ios::binary).write(reinterpret_cast<const char*>(aided.data()), std::streamsize(aided.size()));
        return 0;
    }
    no_network();
    if (!http::available()) {
        std::cout << "no libcurl\n";
        return 77;
    }
    const std::string server = argv[1];
    const std::filesystem::path root = argv[2];
    saves::Store store;
    store.open(root);
    const auto mine = test_ghost(100'000);
    const auto own_file = store.add(mine);
    online::Query query{{ghosts::race_of(mine.setup)}};
    {
        // Nothing leaves before the player says so.
        online::Client client(store);
        client.open(root);
        assert(!client.settings().enabled && !client.settings().upload && client.settings().url.empty());
        assert(list(client, query).problem == "online times are off");
        client.configure({.url = server + "/good"});
        client.offer(own_file, mine);
        assert(list(client, query).list == State::Failed);
        client.configure({.enabled = true, .url = server + "/good"});
        client.offer(own_file, mine);
        assert(client.state().waiting_uploads == 0);

        // A list, and a ghost from it.
        auto state = list(client, query);
        assert(state.list == State::Ready && state.entries.size() == online::most_entries && state.board == query.board);
        const auto rival = state.entries[0];
        assert(rival.player == "RIVAL" && rival.total_ms == 90'000);
        state = fetch(client, rival);
        assert(state.download == State::Ready && state.download_file.starts_with("rival-"));
        const auto saved = store.load(ghosts::Kind::Ghost, state.download_file);
        assert(saved && saved->total_ms == 90'000 && store.fastest(query.board.race)->file == state.download_file && store.fastest(query.board.race)->elsewhere);
        const auto again = fetch(client, rival);
        assert(again.download_file == state.download_file && store.library(ghosts::Kind::Ghost).size() == 2);
        for (size_t i = 1; i <= 3; ++i) { // damaged, another time, missing
            state = fetch(client, state.entries[i]);
            assert(state.download == State::Failed && !state.download_problem.empty());
        }
        assert(store.library(ghosts::Kind::Ghost).size() == 2);

        for (const auto& [path, problem] : {std::pair{"/aided", "with aids"}, {"/lap", "another race"}}) { // another best lap than the list's
            client.configure({.enabled = true, .url = server + path});
            state = fetch(client, list(client, query).entries[0]);
            assert(state.download == State::Failed && state.download_problem.find(problem) != std::string::npos);
        }
        assert(store.library(ghosts::Kind::Ghost).size() == 2);
        // A ghost is checked against its own list, also when a newer one is there.
        client.configure({.enabled = true, .url = server + "/good"});
        const auto older = list(client, query).entries[0];
        auto elsewhere = query;
        elsewhere.board.race.laps = 5;
        list(client, elsewhere);
        assert(older.board == query.board && fetch(client, older).download == State::Ready);

        // What a server can do wrong.
        for (const auto& [path, problem] : {std::pair{"/error", "has a problem (500)"}, {"/refuse", "refused (403)"}, {"/junk", "cannot be read"}, {"/long", "too long"},
                {"/moved", "refused (302)"}, {"/cut", "connection failed"}}) {
            client.configure({.enabled = true, .url = server + path});
            state = list(client, query);
            assert(state.list == State::Failed && state.entries.empty() && state.problem.find(problem) != std::string::npos);
        }
        client.configure({.enabled = true, .url = "http://127.0.0.1:1"});
        assert(list(client, query).problem == "the server does not answer");

        // No call waits for the server, and a cancelled one is over soon.
        client.configure({.enabled = true, .url = server + "/slow"});
        const auto quick = [](auto call) {
            const auto began = Clock::now();
            call();
            assert(Clock::now() - began < 100ms);
        };
        quick([&] { client.list(query); });
        std::this_thread::sleep_for(300ms);
        assert(client.state().list == State::Loading);
        quick([&] { client.cancel(); });
        assert(client.state().list == State::Idle);
        quick([&] { client.list(query); });
        std::this_thread::sleep_for(300ms);
        const auto began = Clock::now();
        client.configure({.enabled = true, .url = server + "/good"});
        assert(list(client, query).list == State::Ready && Clock::now() - began < 5s);
        client.configure({.enabled = true, .url = server + "/slow"});
        client.list(query);
        std::this_thread::sleep_for(300ms);
    } // and ends with a request under way
    {
        std::atomic<bool> no{false};
        const auto began = Clock::now();
        const auto late = http::send({.url = server + "/slow/v1/ghosts", .total_ms = 700}, no);
        assert(late.status == 0 && late.problem == "it took too long" && Clock::now() - began < 5s);
    }
    {
        // An upload waits for a server that is away, also until the next start.
        online::Client client(store);
        client.open(root);
        assert(client.settings().url == server + "/slow");
        client.configure({.enabled = true, .upload = true, .url = server + "/away"});
        auto aided = mine;
        aided.rules = R"({"abs":1})";
        client.offer("aided.wdcghost", aided);
        assert(client.state().waiting_uploads == 0);
        client.offer(own_file, mine);
        const auto state = wait_for(client, [](const State& s) { return !s.upload_note.empty(); });
        assert(state.waiting_uploads == 1 && state.upload_note.find("waits") != std::string::npos);
    }
    {
        online::Client client(store); // the server is back
        client.open(root);
        const auto state = wait_for(client, [](const State& s) { return s.waiting_uploads == 0 && !s.upload_note.empty(); });
        assert(state.upload_note.starts_with("Sent 1:40.000"));
        client.configure({.enabled = true, .upload = true, .url = server + "/refuse"});
        client.offer(own_file, mine);
        const auto refused = wait_for(client, [](const State& s) { return s.waiting_uploads == 0 && s.upload_note.find("not taken") != std::string::npos; });
        assert(refused.upload_note.find("403") != std::string::npos);
        client.offer("gone.wdcghost", mine);
        wait_for(client, [](const State& s) { return s.waiting_uploads == 0; });
    }
    std::cout << "leaderboard passed\n";
}
