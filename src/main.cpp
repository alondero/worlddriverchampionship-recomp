// Bounded startup diagnostic for the real translated USA game.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include "guest_call.h"
#include "librecomp/game.hpp"
#include "ultramodern/events.hpp"
#include "ultramodern/error_handling.hpp"
#include "boss_rsp.h"
#include "controller_pak.h"
#include "game_warp.h"
#include "game_native_saves.h"
#include "game_save_hooks.h"
#include "game_vfx.h"
#include "game_race_config.h"
#include "graphics_config.h"
#include "leaderboard_client.h"
#include "picture_export.h"
#include "mod_manager.h"
#include "mod_packs.h"
#include "native_saves.h"
#include "race_rules.h"
#include "game_netplay.h"
#include "game_scenario.h"
#include "netplay.h"
#include "ghost_verifier.h"
#include "launch_options.h"
#include "game_replay_director.h"
#include "replay_director.h"
#include "savestate.h"
#include "scenario_host.h"
#include "game_menu_extras.h"
#include "wdc_rom_path.h"
#ifdef WDC_PLAYER
#ifdef WDC_ENABLE_FRONTEND
#include "ui/saves_page.h" // before X11's macros
#include "ui/hub_page.h"
#include "ui/sdl_host.h"
#endif
#include <SDL.h>
#include <SDL_syswm.h>
#ifndef __ANDROID__
#include <nfd.h>
#endif
#include "audio.h"
#include "graphics_window.h"
#include "render_statistics.h"
#include "texture_packs.h"
#include "audio_packs.h"
#include "game_audio_modern.h"
#include "ui/frontend.h"
#ifdef WDC_ENABLE_FRONTEND
#include "ui/input.h"
#endif
// SDL_syswm.h includes X11/X.h on Linux, and X11 defines these names as
// macros. That turns scoped enumerators such as SetupResult::Success into
// SetupResult::0. Undefine them after the headers, mirroring the same block
// in RT64's rt64_application_window.h.
#undef None
#undef Status
#undef LockMask
#undef ControlMask
#undef Success
#undef Always
std::unique_ptr<ultramodern::renderer::RendererContext> wdc_create_renderer(
    uint8_t*, ultramodern::renderer::WindowHandle, bool);
static SDL_Window* window;
#ifndef WDC_ENABLE_FRONTEND
static std::atomic<uint16_t> buttons{};
static std::atomic<int> stick_x{}, stick_y{};
#endif
#endif

extern "C" void recomp_entrypoint(uint8_t*, recomp_context*);
void register_overlays();
extern "C" [[noreturn]] void wdc_unimplemented(const char*);
static std::atomic<unsigned> threads{}, vis{}, graphics{};
static std::atomic<bool> booted{};

class BootRenderer final : public ultramodern::renderer::RendererContext {
    uint8_t* rdram;
public:
    explicit BootRenderer(uint8_t* memory) : rdram(memory) { setup_result = ultramodern::renderer::SetupResult::Success; }
    bool owns_task_interrupts() const override { return true; }
    bool valid() override { return true; }
    bool update_config(const ultramodern::renderer::GraphicsConfig&, const ultramodern::renderer::GraphicsConfig&) override { return false; }
    void enable_instant_present() override {}
    void send_dl(const OSTask* task) override {
        ++graphics;
        wdc::scenario::graphics_task();
        wdc::log(wdc::LogLevel::Debug, "[wdc] graphics task: ucode=%08x data=%08x size=%x\n",
                     task->t.ucode, task->t.data_ptr, task->t.data_size);
        wdc::rsp::run(rdram, task, [](void*, uint8_t*, uint32_t start, uint32_t end) {
            static unsigned batches = 0;
            if (++batches < 10) wdc::log(wdc::LogLevel::Trace, "[wdc] RDP output %08x..%08x\n", start, end);
        }, nullptr);
        wdc::rsp::signal_dp_complete();
    }
    void send_dummy_workload(uint32_t) override {}
    void update_screen() override {}
    void shutdown() override {}
    uint32_t get_display_framerate() const override { return 60; }
    float get_resolution_scale() const override { return 1; }
};

namespace {
int launch_message(const char* message, bool error) {
    FILE* stream = error ? stderr : stdout;
#if defined(_WIN32) && defined(WDC_PLAYER)
    wdc::open_launch_console(false);
    if (std::fputs(message, stream) < 0 || std::fflush(stream) != 0)
        wdc::show_launch_message(message, error);
#else
    std::fputs(message, stream);
#endif
    return error ? 2 : 0;
}

std::string path_to_utf8(const std::filesystem::path& path) {
    const auto utf8 = path.u8string();
    return std::string(utf8.begin(), utf8.end());
}

std::filesystem::path path_from_utf8(std::string_view value) {
#ifdef _WIN32
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
#else
    return std::filesystem::path(std::string(value));
#endif
}

enum class StartupRomResult { Ready, Cancelled, Failed };

recomp::RomValidationError validate_startup_rom(const std::filesystem::path& path,
                                                const std::u8string& game_id) {
    using recomp::RomValidationError;
    wdc::log(wdc::LogLevel::Info, "[wdc] ROM: %s\n", path_to_utf8(path).c_str());
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error) return RomValidationError::FailedToOpen;
    if (size < 64) return RomValidationError::NotARom;
    if (size > 0x1000000) return RomValidationError::IncorrectRom;
    return recomp::select_rom(path, game_id);
}

const char* rom_error_message(recomp::RomValidationError error) {
    using recomp::RomValidationError;
    if (error == RomValidationError::FailedToOpen) return "The file could not be opened.";
    if (error == RomValidationError::NotARom) return "The file is not a Nintendo 64 ROM.";
    if (error == RomValidationError::IncorrectVersion)
        return "The ROM is a different version of World Driver Championship.";
    return "The ROM does not match World Driver Championship (USA).";
}

bool has_stored_startup_rom(const recomp::GameEntry& game) {
    std::error_code error;
    const auto path = recomp::get_config_path() / game.stored_filename();
    if (!std::filesystem::is_regular_file(path, error)) return false;
    try {
        return recomp::load_stored_rom(game.game_id);
    } catch (const std::filesystem::filesystem_error& e) {
        wdc::log(wdc::LogLevel::Warn, "[wdc:rom] Could not check the saved ROM: %s\n", e.what());
        return false;
    }
}

StartupRomResult startup_rom_storage_failure() {
    wdc::log(wdc::LogLevel::Error, "[wdc:rom] Could not save the selected ROM in %s\n",
             path_to_utf8(recomp::get_config_path()).c_str());
    return StartupRomResult::Failed;
}

#if defined(WDC_PLAYER) && !defined(__ANDROID__)
constexpr char rom_dialog_title[] = "World Driver Championship ROM";

StartupRomResult pick_startup_rom(const char* detail, const recomp::GameEntry& game,
                                  std::filesystem::path& selected_rom) {
    constexpr SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Browse…"},
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit"},
    };
    constexpr nfdu8filteritem_t filters[] = {{"Nintendo 64 ROMs", "z64,n64,v64"}};
    for (;;) {
        const std::string message = std::string(detail) +
            "\n\nChoose your World Driver Championship (USA) Nintendo 64 ROM.";
        const SDL_MessageBoxData prompt{
            SDL_MESSAGEBOX_INFORMATION, nullptr, rom_dialog_title, message.c_str(), 2, buttons, nullptr,
        };
        int button = 0;
        if (SDL_ShowMessageBox(&prompt, &button) == 0 && button != 1)
            return StartupRomResult::Cancelled;

        nfdu8char_t* selected = nullptr;
        auto result = NFD_Init();
        if (result == NFD_OKAY) {
            result = NFD_OpenDialogU8(&selected, filters, 1, nullptr);
            NFD_Quit();
        }
        if (result == NFD_CANCEL) return StartupRomResult::Cancelled;
        if (result != NFD_OKAY) {
            const char* error = NFD_GetError();
            wdc::log(wdc::LogLevel::Error, "[wdc:rom] Could not open the ROM picker: %s\n",
                     error ? error : "unknown error");
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, rom_dialog_title,
                "The ROM picker could not open. Place World Driver Championship (USA).z64 beside the game, "
                "or start it with --rom PATH.", nullptr);
            return StartupRomResult::Failed;
        }

        const auto path = path_from_utf8(selected);
        NFD_FreePathU8(selected);
        const auto validation = validate_startup_rom(path, game.game_id);
        if (validation == recomp::RomValidationError::Good) {
            if (has_stored_startup_rom(game)) {
                selected_rom = path;
                return StartupRomResult::Ready;
            }
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, rom_dialog_title,
                "The game could not save the ROM in your data folder.", nullptr);
            return startup_rom_storage_failure();
        }
        detail = rom_error_message(validation);
        wdc::log(wdc::LogLevel::Warn, "[wdc:rom] Could not load ROM '%s'. %s\n",
                 path_to_utf8(path).c_str(), detail);
    }
}
#endif

StartupRomResult prepare_startup_rom(const wdc::LaunchOptions& launch,
                                     const std::optional<std::filesystem::path>& executable_dir,
                                     const recomp::GameEntry& game,
                                     std::filesystem::path& source_rom) {
    const bool explicit_rom = !launch.rom.empty();
    const auto path = explicit_rom ? std::optional(launch.rom)
                                   : wdc::find_default_rom_path(executable_dir);
    const auto validation = path ? validate_startup_rom(*path, game.game_id)
                                 : recomp::RomValidationError::FailedToOpen;
    if (validation == recomp::RomValidationError::Good) {
        if (has_stored_startup_rom(game)) {
            if (path) source_rom = *path;
            return StartupRomResult::Ready;
        }
        return startup_rom_storage_failure();
    }

    const char* detail = rom_error_message(validation);
#if defined(WDC_PLAYER) && !defined(__ANDROID__)
    const bool scripted = wdc::scenario::enabled() || std::getenv("WDC_DIAGNOSTIC");
    if (!explicit_rom && !scripted) {
        if (!path && has_stored_startup_rom(game)) {
            source_rom = recomp::get_config_path() / game.stored_filename();
            return StartupRomResult::Ready;
        }
        return pick_startup_rom(path ? detail : "The game could not find a ROM.", game, source_rom);
    }
#endif
    const std::string rom_text = path ? path_to_utf8(*path) : wdc::default_rom_filename;
    wdc::log(wdc::LogLevel::Error, "[wdc:rom] Could not load ROM '%s'. %s Use --rom PATH to select a USA ROM.\n",
             rom_text.c_str(), detail);
    return StartupRomResult::Failed;
}

int run_player(int argc, char** argv) {
    wdc::LaunchOptions launch;
#ifndef WDC_PLAYER
    const bool verifies = wdc::verifier::wanted(argc, argv);
    if (verifies) {
        if (const int code = wdc::verifier::begin(argc, argv, launch); code >= 0) return code;
    } else
#endif
    if (const auto error = wdc::parse_launch_options(argc, argv, launch); !error.empty())
        return launch_message((error + "\nRun with --help for usage.\n").c_str(), true);
    if (launch.action == wdc::LaunchAction::Help) return launch_message(wdc::launch_help(), false);
    if (launch.action == wdc::LaunchAction::Version)
        return launch_message("worlddriverchampionship_modern " WDC_VERSION "\n", false);

    std::filesystem::path executable_dir;
#if defined(WDC_PLAYER) && !defined(__ANDROID__)
    if (char* base = SDL_GetBasePath()) {
        executable_dir = std::filesystem::path(reinterpret_cast<const char8_t*>(base));
        SDL_free(base);
    }
#endif
    if (launch.portable && executable_dir.empty())
        return launch_message("--portable requires a desktop player with a known executable directory.\n", true);
#ifndef WDC_PLAYER
    if (launch.fullscreen.has_value())
        return launch_message("Window mode requires the graphical player.\n", true);
#endif

    std::filesystem::path environment_data;
    if (const char* value = std::getenv("RECOMPLAUNCHER_DATA"); value && *value)
        environment_data = path_from_utf8(value);
    const auto data_directory = wdc::resolve_launch_data_directory(launch, executable_dir,
        environment_data, wdc::portable_launch_marker_present(executable_dir));
    std::error_code config_error;
    auto config_path = std::filesystem::absolute(data_directory.path, config_error);
    if (config_error)
        return launch_message(("Cannot resolve the data directory: " + config_error.message() + "\n").c_str(), true);
#if defined(_WIN32) && defined(WDC_PLAYER)
    if (launch.console) wdc::open_launch_console(true);
    const auto log_path = wdc::open_launch_log(config_path);
#elif defined(WDC_PLAYER) && !defined(__ANDROID__)
    const std::filesystem::path log_path;
#endif
#ifdef WDC_PLAYER
    wdc::log_level = launch.log_level.value_or(wdc::LogLevel::Info);
#else
    wdc::log_level = launch.log_level.value_or(wdc::LogLevel::Trace);
#endif
    if (!wdc::warp::configure_from_environment() || !wdc::scenario::configure()) return 1;
    // For tests: the whole game's clock runs this many times as fast.
    if (const char* speed = std::getenv("WDC_TEST_SPEED")) ultramodern::set_speed_multiplier(uint32_t(std::clamp(std::atoi(speed), 1, 32)));
#ifdef WDC_PLAYER
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE, "1");
#ifdef _WIN32
    // Zelda64Recomp and BanjoRecomp avoid DirectSound's queued-audio issues.
    // Respect an explicit SDL_AUDIODRIVER, including test/dummy devices.
    SDL_setenv("SDL_AUDIODRIVER", "wasapi", 0);
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) {
        wdc::log(wdc::LogLevel::Error, "SDL: %s\n", SDL_GetError());
        return 1;
    }
#endif
    register_overlays();
    // The BOSS device posts OS events through this sink. The offline replay
    // tool installs none, so a replay cannot signal the game.
    wdc::rsp::set_game_event_sink(&wdc::rsp::post_game_event);
    std::filesystem::create_directories(config_path, config_error);
    if (config_error) {
        wdc::log(wdc::LogLevel::Error, "[wdc] Cannot create the data directory: %s\n", config_error.message().c_str());
        return 1;
    }
    recomp::register_config_path(config_path);
    wdc::pak::configure(launch.controller_pak.empty()
        ? config_path / "saves" / "worlddriverchampionship.us.mpk" : launch.controller_pak);
    if (!wdc::state::configure(config_path / "wdc_savestate.wstate")) return 1;
    wdc::race_rules::open(config_path / "race-rules.json");
    wdc::tuning::open(config_path);
    wdc::graphics::load(config_path / "graphics.json", launch.fullscreen);
    wdc::saves::store().open(config_path);
    wdc::saves::game::install();
    wdc::menu_modern::install();
    wdc::director::install();
#ifndef WDC_PLAYER
    wdc::director::enabled = true; // the headless build has no settings
#endif
    wdc::netrace::install();
    wdc::netplay::service().open(config_path);
    if (!wdc::netrace::configure_from_environment() || !wdc::netplay::service().configure_from_environment()) return 1;
    wdc::scenario::install_host();
    wdc::verifier::start();
#ifdef WDC_PLAYER
    wdc::leaderboard::client().open(config_path);
    wdc::picture_export::open(config_path / "screenshots");
    wdc::saves::hooks::new_best = [](const std::string& file, const wdc::ghosts::Recording& race) { wdc::leaderboard::client().offer(file, race); };
#endif
    if (!launch.race_ghost.empty()) {
        const auto ghost = wdc::saves::store().import_race(launch.race_ghost);
        const auto problem = ghost.problem.empty() ? wdc::saves::game::play(ghost.kind, ghost.file, ghost.kind != wdc::ghosts::Kind::Ghost) : ghost.problem;
        if (!problem.empty()) {
            wdc::log(wdc::LogLevel::Error, "[wdc] Cannot race the ghost: %s\n", problem.c_str());
            return 1;
        }
    }
#ifdef WDC_PLAYER
    wdc::texture_packs::open(config_path);
    wdc::audio_packs::open(config_path);
    wdc::mods::connect_packs();
    wdc::mods::open(config_path, WDC_VERSION);
#ifdef WDC_ENABLE_FRONTEND
    wdc::vfx::events = &wdc::vfx::game_events();
#endif
    wdc::audio::modern::install();
#ifdef WDC_ENABLE_FRONTEND
    wdc::ui::hub_actions.start = [](wdc::warp::Request race) {
        if (wdc::warp::request(race)) wdc::ui::toggle_settings();
    };
    wdc::netrace::open_page = wdc::ui::open_online;
    wdc::netrace::close_page = wdc::ui::close_settings;
    wdc::ui::saves_actions = {wdc::saves::game::active_profile, wdc::saves::game::waiting_profile, wdc::saves::game::continue_profile,
        [](wdc::ghosts::Kind kind, const std::string& file, bool watch) { return wdc::saves::game::play(kind, file, watch); },
        wdc::ui::toggle_settings, launch.controller_pak.empty() ? config_path / "saves" / "worlddriverchampionship.us.mpk" : launch.controller_pak,
        wdc::ui::open_folder};
#endif
#endif
    recomp::GameEntry game{};
    game.rom_hash = 0x1BF1E67DCFA21FB8ULL;
    game.internal_name = "WORLD DRIVER CHAMP  ";
    game.display_name = "World Driver Championship";
    game.game_id = u8"worlddriverchampionship.us";
    game.is_enabled = true;
    game.entrypoint_address = (int32_t)wdc::guest::program_start;
    game.entrypoint = recomp_entrypoint;
    game.on_init_callback = [](uint8_t*, recomp_context*) {
        booted = true;
        wdc::log(wdc::LogLevel::Info, "[wdc] entering translated ROM entrypoint\n");
    };
    game.thread_create_callback = [](uint8_t*, recomp_context*) {
        wdc::log(wdc::LogLevel::Debug, "[wdc] guest thread started: %u\n", ++threads);
    };
    recomp::register_game(game);

    std::filesystem::path rom_path;
    const auto rom_result = prepare_startup_rom(launch, executable_dir, game, rom_path);
    if (rom_result == StartupRomResult::Cancelled) return 0;
    if (rom_result == StartupRomResult::Failed) return 1;
    wdc::log(wdc::LogLevel::Info, "[wdc] ROM validated; experimental recompiled player\n");
#if defined(WDC_PLAYER) && !defined(__ANDROID__)
    const std::filesystem::path invoked(reinterpret_cast<const char8_t*>(argv[0]));
    const bool local_record = data_directory.source != wdc::LaunchDataSource::Default ||
        wdc::scenario::enabled() || std::getenv("WDC_LAUNCH_RECORD_LOCAL");
    wdc::write_launch_record(executable_dir.empty() ? invoked : executable_dir / invoked.filename(),
        rom_path, config_path, log_path, !local_record);
#endif
#ifdef WDC_PLAYER
    wdc::ui::install();
#ifdef WDC_ENABLE_FRONTEND
    wdc::input::initialize_controllers(executable_dir, config_path);
#endif
#endif
    recomp::Configuration cfg{};
    recomp::Version::from_string(WDC_VERSION, cfg.project_version);
    cfg.rsp_callbacks.get_rsp_microcode = [](const OSTask*) -> RspUcodeFunc* {
        wdc_unimplemented("unidentified RSP task");
    };
    cfg.renderer_callbacks.create_render_context = [](uint8_t* memory, ultramodern::renderer::WindowHandle, bool)
        -> std::unique_ptr<ultramodern::renderer::RendererContext> { return std::make_unique<BootRenderer>(memory); };
    cfg.gfx_callbacks.create_window = [](void*) { return ultramodern::renderer::WindowHandle{}; };
    cfg.gfx_callbacks.update_gfx = [](void*) {};
#ifdef WDC_PLAYER
    cfg.renderer_callbacks.create_render_context = wdc_create_renderer;
    cfg.gfx_callbacks.create_window = [](void*) {
        uint32_t flags = SDL_WINDOW_RESIZABLE;
#ifdef __linux__
        flags |= SDL_WINDOW_VULKAN;
#endif
        window = SDL_CreateWindow("World Driver Championship: Recompiled", SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED, 1280, 720, flags);
        if (!window) wdc_unimplemented(SDL_GetError());
        wdc::ui::set_window(window);
        wdc::graphics::attach_window(window);
#ifdef _WIN32
        SDL_SysWMinfo info{};
        SDL_VERSION(&info.version);
        if (!SDL_GetWindowWMInfo(window, &info)) wdc_unimplemented(SDL_GetError());
        return ultramodern::renderer::WindowHandle{info.info.win.window, GetCurrentThreadId()};
#else
        return window;
#endif
    };
    cfg.gfx_callbacks.update_gfx = [](void*) {
        wdc::audio::modern::update();
        wdc::audio::pump();
        wdc::ui::pump();
        if (const auto distance = wdc::scenario::take_draw_distance_change()) {
            auto settings = wdc::graphics::snapshot();
            settings.draw_distance = *distance;
            const auto error = wdc::graphics::apply_window_settings(window, settings);
            if (!error.empty()) wdc::log(wdc::LogLevel::Warn, "[wdc:scenario] %s\n", error.c_str());
        }
#ifdef WDC_ENABLE_FRONTEND
        std::lock_guard input_lock(wdc::input::mutex());
#endif
        bool captured = wdc::ui::captures_input();
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_WINDOWEVENT && event.window.windowID == SDL_GetWindowID(window) &&
                (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
                 event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) && wdc::render::diagnostics()) {
                wdc::log(wdc::LogLevel::Info, "[wdc:render] window focus=%s\n",
                    event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ? "gained" : "lost");
            }
            if (event.type == SDL_KEYDOWN && !event.key.repeat && !captured &&
                (event.key.keysym.sym == SDLK_F7 || event.key.keysym.sym == SDLK_F8)) {
                if (event.key.keysym.sym == SDLK_F7) wdc::state::request_save();
                else wdc::state::request_load();
                continue;
            }
            // A race that has a Restart line in its pause menu starts again.
            if (event.type == SDL_KEYDOWN && !event.key.repeat && !captured && event.key.keysym.sym == SDLK_r &&
                (event.key.keysym.mod & KMOD_CTRL) && !(event.key.keysym.mod & KMOD_SHIFT)) {
                wdc::race_config::request_restart();
                continue;
            }
            if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_F12) {
                auto settings = wdc::ui::requested_settings();
                settings.performance_overlay = wdc::graphics::PerformanceOverlay((int(settings.performance_overlay) + 1) % 3);
                wdc::ui::request_settings(settings);
                continue;
            }
            if (event.type == SDL_KEYDOWN && !event.key.repeat &&
                (event.key.keysym.mod & KMOD_CTRL) && (event.key.keysym.mod & KMOD_SHIFT)) {
                const auto key = event.key.keysym.sym;
                if (key == SDLK_r) { wdc::warp::repeat(); continue; }
                if (key >= SDLK_0 && key <= SDLK_9) {
                    const int venue = key == SDLK_0 ? 9 : int(key - SDLK_1);
                    wdc::warp::request({venue * 6 + 1});
                    continue;
                }
            }
            // These shortcuts stay owned by WDC, rather than the framework's
            // separate graphics schema. SDL window changes happen here only.
            if (event.type == SDL_KEYDOWN && (event.key.keysym.sym == SDLK_F11 ||
                (event.key.keysym.sym == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT)))) {
                wdc::graphics::handle_event(window, event);
                continue;
            }
            if (event.type == SDL_QUIT) {
#ifdef WDC_ENABLE_FRONTEND
                wdc::input::stop_rumble();
#endif
                wdc::netplay::service().close(); // says goodbye, as _Exit runs no destructors
                std::fflush(nullptr);
                std::_Exit(0);
            }
            if (event.type == SDL_DROPFILE || event.type == SDL_DROPTEXT) {
#ifdef WDC_ENABLE_FRONTEND
                if (event.type == SDL_DROPFILE && event.drop.file) {
                    const std::string name = event.drop.file;
                    wdc::ui::import_races({std::filesystem::path(std::u8string(name.begin(), name.end()))});
                    wdc::ui::open_saves();
                }
#endif
                SDL_free(event.drop.file);
                continue;
            }
            if (wdc::ui::handle_event(event)) { captured = true; continue; }
            wdc::graphics::handle_event(window, event);
#ifndef WDC_ENABLE_FRONTEND
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                wdc::netplay::service().close();
                std::fflush(nullptr);
                std::_Exit(0);
            }
#endif
        }
#ifdef WDC_ENABLE_FRONTEND
        if (!wdc::scenario::enabled()) wdc::input::sample(captured);
#else
        auto* keys = SDL_GetKeyboardState(nullptr);
        uint16_t next_buttons = (keys[SDL_SCANCODE_RETURN] && !(SDL_GetModState() & KMOD_ALT) ? 0x1000 : 0) | (keys[SDL_SCANCODE_X] ? 0x8000 : 0) |
                  (keys[SDL_SCANCODE_Z] ? 0x4000 : 0) | (keys[SDL_SCANCODE_SPACE] ? 0x2000 : 0) |
                  (keys[SDL_SCANCODE_RSHIFT] ? 0x10 : 0);
        int next_x = (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) - (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]);
        int next_y = (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) - (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]);
        // Closing with a held menu key must not press Start/A or steer the
        // guest. Resume after every mapped gameplay key has been released.
        static bool wait_for_release = false;
        if (captured || wdc::ui::captures_input()) wait_for_release = true;
        const bool held = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_X] || keys[SDL_SCANCODE_Z] ||
            keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_RSHIFT] || keys[SDL_SCANCODE_RIGHT] ||
            keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_DOWN] ||
            keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_S];
        if (!captured && !wdc::ui::captures_input() && !held) wait_for_release = false;
        if (wait_for_release) { next_buttons = 0; next_x = 0; next_y = 0; }
        buttons = next_buttons; stick_x = next_x; stick_y = next_y;
#endif
    };
#endif
    cfg.events_callbacks.vi_callback = [] {
        const auto vi = ++vis;
        wdc::warp::vi_tick(vi);
        wdc::scenario::vi_tick(vi);
    };
    cfg.error_handling_callbacks.message_box = [](const char* message) { wdc::log(wdc::LogLevel::Error, "[wdc] %s\n", message); };
    cfg.input_callbacks.poll_input = [] {};
    cfg.input_callbacks.get_input = [](int port, uint16_t* buttons, float* x, float* y) {
        *buttons = 0; *x = *y = 0; return port == 0;
    };
#ifdef WDC_PLAYER
#ifdef WDC_ENABLE_FRONTEND
    cfg.input_callbacks.get_input = wdc::input::read;
#else
    cfg.input_callbacks.get_input = [](int port, uint16_t* out_buttons, float* x, float* y) {
        if (wdc::ui::captures_input()) { *out_buttons = 0; *x = *y = 0; return port == 0; }
        if (port != 0) { *out_buttons = 0; *x = *y = 0; return false; }
        *out_buttons = buttons.load(); *x = float(stick_x.load()); *y = float(stick_y.load());
        return port == 0;
    };
#endif
#endif
    if (wdc::scenario::enabled()) cfg.input_callbacks.get_input = wdc::scenario::read_input;
    cfg.input_callbacks.get_connected_device_info = wdc::pak::device_info;
    cfg.audio_callbacks.queue_samples = [](int16_t*, size_t) {};
    cfg.audio_callbacks.get_frames_remaining = []() -> size_t { return 0; };
    cfg.audio_callbacks.set_frequency = [](uint32_t frequency) { wdc::log(wdc::LogLevel::Info, "[wdc] audio Hz=%u\n", frequency); };
#ifdef WDC_PLAYER
    cfg.audio_callbacks.set_frequency = wdc::audio::set_frequency;
    cfg.audio_callbacks.queue_samples = wdc::audio::queue_samples;
    cfg.audio_callbacks.get_frames_remaining = wdc::audio::frames_remaining;
#endif
    std::thread([] {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        recomp::start_game(u8"worlddriverchampionship.us", "");
    }).detach();
    if (!wdc::scenario::enabled() && !wdc::netrace::testing() && (std::getenv("WDC_DIAGNOSTIC")
#ifndef WDC_PLAYER
        || !wdc::verifier::running()
#endif
    )) std::thread([] {
        std::this_thread::sleep_for(std::chrono::seconds(15));
        wdc::log(wdc::LogLevel::Error, "[wdc] diagnostic timeout: boot=%u threads=%u vis=%u graphics=%u\n",
                     (unsigned)booted.load(), threads.load(), vis.load(), graphics.load());
        std::fflush(nullptr);
        std::_Exit(2);
    }).detach();
    recomp::start(cfg);
#ifdef WDC_PLAYER
#ifdef WDC_ENABLE_FRONTEND
    wdc::input::stop_rumble();
#endif
    wdc::netplay::service().close();
    wdc::ui::shutdown();
    // RmlUi shut down its elements above; returning would run static
    // destructors against the released UI. Exit as the SDL_QUIT path does.
    std::fflush(nullptr);
    std::_Exit(0);
#else
    return 2;
#endif
}
}

#if defined(_WIN32) && defined(WDC_PLAYER)
int wdc::application_main(int argc, char** argv) { return run_player(argc, argv); }
#else
int main(int argc, char** argv) { return run_player(argc, argv); }
#endif
