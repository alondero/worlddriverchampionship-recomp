#pragma once
#include "ghost_format.h"
#include "http_client.h"
#include "native_saves.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

// The times and ghosts of other players, from a server of the player's choice. Off until
// the player switches it on and names a server; docs/reference/leaderboard.md says what
// is sent. One thread of its own does all that waits. What a server sends is
// not trusted: a ghost must be a whole file of the race that was asked for.
namespace wdc::leaderboard {
struct Settings {
    bool enabled = false;
    bool upload = false;                // send each own best that was driven by the original's rules
    std::string url;
    std::vector<std::string> friends;   // names of players
    bool operator==(const Settings&) const = default;
};
// An address without what does not belong there, or nothing.
std::optional<std::string> clean_url(std::string url);
std::vector<std::string> split_names(const std::string& text); // at commas
std::string join_names(const std::vector<std::string>& names);

enum class View { Top, Friends, Rival }; // the best 100, those of friends, and those just ahead of the player
struct Board {
    ghosts::Race race;                  // its track and laps
    char car_class = 0;                 // 'A' to 'C', or any
    bool operator==(const Board&) const = default;
};
struct Query {
    Board board;
    View view = View::Top;
    std::string player;
    int32_t time_ms = 0;                // the player's own best, or 0
};
struct Entry {
    std::string id, player;
    int rank = 0, car = 0;
    int32_t total_ms = 0, best_lap_ms = 0;
    Board board;                        // of the list it is on
    bool operator==(const Entry&) const = default;
};
inline constexpr size_t most_entries = 100;
// The address of a list, and what one says. Ends that are wrong are left out.
std::string list_url(const std::string& base, const Query& query, const std::vector<std::string>& friends);
std::optional<std::vector<Entry>> read_list(const std::string& json);

struct State {
    enum Phase { Idle, Loading, Ready, Failed };
    Phase list = Idle;
    std::string problem;                // of the list
    std::vector<Entry> entries;
    Board board;                        // that they belong to
    Phase download = Idle;
    std::string download_id, download_file, download_problem; // the file is in the library
    int waiting_uploads = 0;
    std::string upload_note;            // how the last one went
    uint64_t changes = 0;
};

class Client {
public:
    explicit Client(saves::Store& library) : store(library) {}
    ~Client() { close(); }
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    void open(const std::filesystem::path& data_dir); // main thread, once
    void close();                       // ends what is under way
    // Any thread; none of these waits for the network or the disk.
    Settings settings() const;
    void configure(const Settings& settings);
    void list(const Query& query);      // replaces a list that is still loading
    void fetch(const Entry& entry);     // the ghost goes to the library
    void cancel();                      // the list and the ghost, not uploads
    void offer(const std::string& file, const ghosts::Recording& recording); // an own new best
    State state() const;

private:
    saves::Store& store;
    mutable std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    std::filesystem::path file;
    Settings chosen;
    State now;
    std::optional<Query> wanted_list;
    std::optional<Entry> wanted_ghost;
    std::deque<std::string> uploads;    // files of the library
    bool may_upload = false, save_wanted = false, closing = false;
    std::atomic<bool> cancelled{false};
    enum class Work { None, List, Ghost, Upload } work = Work::None;

    void run();
    void load_list(std::unique_lock<std::mutex>& lock);
    void load_ghost(std::unique_lock<std::mutex>& lock);
    void send_ghost(std::unique_lock<std::mutex>& lock);
    void write(std::unique_lock<std::mutex>& lock);
};
Client& client();                       // with saves::store()
}
