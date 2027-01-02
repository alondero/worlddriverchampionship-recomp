#include "frontend.h"
#include "frontend_settings.h"
#include "race_hud.h"
#include "settings_page.h"
#include "hub_page.h"
#include "game_menu_modern.h"
#include "overlay_state.h"
#include "sdl_host.h"
#include "input.h"
#include "recompinput/input_binding.h"
#include "recompinput/profiles.h"
#include "graphics_window.h"
#include "log.h"
#include "camera_input.h"
#include "photo_mode.h"
#include "picture_export.h"
#include "postfx.h"
#include "race_telemetry.h"
#include "render3d.h"
#include "recompui/recompui.h"
#include "recompui/config.h"
#include "recompui/program_config.h"
#include "elements/ui_label.h"
#include "librecomp/game.hpp"
#include "ultramodern/ultramodern.hpp"
#include "rt64_render_hooks.h"
#include <atomic>
#include <exception>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

// Required RecompFrontend host symbols. WDC retains its own RT64 context.
SDL_Window* window = nullptr;
std::vector<recomp::GameEntry> supported_games;
void init_hook(plume::RenderInterface*, plume::RenderDevice*);
void draw_hook(plume::RenderCommandList*, plume::RenderFramebuffer*);
void deinit_hook();

namespace wdc::ui {
namespace {
// Presentation thread, like all render hooks.
plume::RenderDevice* effects_device{};
bool effects_spirv{}, effects_broken{};
std::unique_ptr<postfx::Renderer> effects;
postfx::Constants effect_constants;
std::unique_ptr<picture_export::Exporter> exporter;
bool exporting = false;
// What is over nothing of the picture but the effects: the game's picture as it is.
constexpr postfx::Constants no_effects{};
plume::RenderFramebuffer* begin_picture(plume::RenderCommandList* commands, plume::RenderFramebuffer* output) {
    if (exporter) exporter->collect();
    const auto settings = graphics::snapshot();
    auto choices = settings.post;
    if (render3d::chosen() && choices.preset != postfx::Preset::Off) {
        // These it does itself, with the light as it was before it became a picture.
        choices = postfx::resolve(choices);
        choices.preset = postfx::Preset::Custom;
        choices.tone_mapping = postfx::ToneMapping::Original;
        choices.bloom = choices.vignette = 0;
        choices.grading /= 2;
    }
    const auto photo = photo::view();
    exporting = photo::take_export();
    if (effects_broken) {
        if (exporting) photo::exported({});
        exporting = false;
        return nullptr;
    }
    if (choices.preset == postfx::Preset::Off && !photo.active && !exporting) return nullptr;
    const auto race = telemetry::latest();
    postfx::Scene scene{race.racing, race.held, race.speed, race.weather};
    if (settings.hud_style == graphics::HudStyle::Classic && output->getHeight() != 0 && (!photo.active || photo.hud)) {
        const float width = float(output->getWidth()) * 1080.0f / float(output->getHeight());
        const Area area = hud_area(settings, width, 1080.0f);
        scene.panel = {area.left / width, area.top / 1080.0f, area.right / width, area.bottom / 1080.0f};
    }
    const bool packed = postfx::pack(choices, scene, output->getWidth(), output->getHeight(), effect_constants);
    if (!packed) effect_constants = no_effects;
    const auto chosen = [&](photo::Control control) { return photo.look.value[int(control)]; };
    const bool looks = photo.active && postfx::add({chosen(photo::Control::Exposure), chosen(photo::Control::Contrast) * 0.01f,
        chosen(photo::Control::Vignette) * 0.01f, chosen(photo::Control::Blur) * 0.01f, photo.focus}, effect_constants);
    if (!packed && !looks && !exporting) return nullptr;
    try {
        // RT64's own pipelines are made for this format of the swap chain.
        constexpr auto format = plume::RenderFormat::B8G8R8A8_UNORM;
        if (!effects) {
            effects = std::make_unique<postfx::Renderer>(effects_device, effects_spirv, format, format);
            wdc::log(wdc::LogLevel::Info, "[wdc:postfx] picture effects are on\n");
        }
        if (exporting && !exporter) exporter = std::make_unique<picture_export::Exporter>(effects_device);
        return effects->begin(commands, output->getWidth(), output->getHeight());
    } catch (const std::exception& e) {
        effects_broken = true;
        if (exporting) photo::exported({});
        exporting = false;
        wdc::log(wdc::LogLevel::Error, "[wdc:postfx] no picture effects: %s\n", e.what());
        return nullptr;
    }
}
void end_picture(plume::RenderCommandList* commands, plume::RenderFramebuffer* output) {
    effects->finish(commands, output, effect_constants);
    if (!std::exchange(exporting, false)) return;
    // Once more, to a target that can be copied. Panels and menus come later and are not on it.
    try {
        effects->finish(commands, exporter->begin(commands, output->getWidth(), output->getHeight()), effect_constants);
        exporter->finish(commands);
    } catch (const std::exception& e) {
        photo::exported({});
        wdc::log(wdc::LogLevel::Error, "[wdc:photo] no export: %s\n", e.what());
    }
}
OverlayState overlay;
std::atomic<const char*> opens_at{nullptr}; // a tab that a key or a dropped file asks for
bool awaiting_game_start = true;
std::mutex settings_mutex;
struct SettingsRequest {
    graphics::Settings settings;
    bool reset_window_mode;
};
std::optional<SettingsRequest> pending_settings;
std::string error;
recompui::Button* restore_defaults{};
// The visible tabs come first and in SettingsTab order (see create_settings).
std::optional<SettingsTab> active_settings_tab() {
    auto* active = recompui::config::get_config_modal()->get_active_tab();
    if (!active) return std::nullopt;
    const int index = static_cast<recompui::TabSet*>(active->get_parent())->get_active_tab();
    if (index < 0 || index > int(SettingsTab::Cheats)) return std::nullopt;
    return SettingsTab(index);
}
void initialize(plume::RenderInterface* interface, plume::RenderDevice* device) {
    std::lock_guard input_lock(input::mutex());
    awaiting_game_start = true;
    effects_device = device;
    effects_broken = false; // a new device may do what the last one could not
    effects_spirv = interface->getCapabilities().shaderFormat == plume::RenderShaderFormat::SPIRV;
    render3d::attach(device, effects_spirv);
    init_hook(interface, device);
    auto context = recompui::config::get_config_context_id();
    context.open();
    auto* modal = recompui::config::get_config_modal();
    auto* button = context.create_element<recompui::Button>(modal->get_header()->get_right(),
        "Defaults", recompui::ButtonStyle::Tertiary, recompui::ButtonSize::Medium);
    restore_defaults = button;
    button->set_white_space(recompui::WhiteSpace::Nowrap);
    button->set_flex_shrink(0.0f);
    button->set_margin_right(12);
    button->add_pressed_callback([] {
        // Use each tab's edit policy: Graphics stages; the others are live.
        if (const auto tab = active_settings_tab()) stage_defaults(*tab);
    });
    context.close();
    register_course_map();
    create_overlay();
}
void render(plume::RenderCommandList* commands, plume::RenderFramebuffer* framebuffer) {
    std::lock_guard input_lock(input::mutex());
    // The frontend can show the launcher before WDC's automatic start.
    // Its launch button normally hides it, but this port starts the ROM directly.
    if (awaiting_game_start && ultramodern::is_game_started()) {
        const auto launcher = recompui::get_launcher_context_id();
        if (recompui::is_context_shown(launcher)) recompui::hide_context(launcher);
        awaiting_game_start = false;
    }
    const auto request = overlay.take_request();
    // Keep capture raised while consuming an Open, including before contexts
    // are visible. The SDL/game threads may read the gate during this callback.
    if (request == OverlayState::Request::Open) overlay.publish_capture(true);
    {
        std::lock_guard lock(settings_mutex);
        // Apply crosses to SDL before refreshing, avoiding a stale snapshot in
        // the frame between pressing Apply and the main thread processing it.
        if (!pending_settings) refresh_settings();
        if (!error.empty()) {
            recompui::open_info_prompt("Settings", error, "OK", {}, recompui::ButtonStyle::Warning);
            error.clear();
        }
    }
    if (request == OverlayState::Request::Open) {
        update_overlay(true);
        recompui::config::open();
        const char* asked = opens_at.exchange(nullptr);
        recompui::config::set_tab(asked ? asked : graphics_page_id);
    } else if (request == OverlayState::Request::Close) {
        if (recompui::is_prompt_open()) recompui::close_prompt();
        else if (recompui::config::close()) recompui::hide_all_contexts();
    }
    // Controls has its own device-specific Reset, and Online nothing to reset.
    auto context = recompui::config::get_config_context_id();
    context.open();
    if (active_settings_tab() == SettingsTab::Controls || active_settings_tab() == SettingsTab::Mods || active_settings_tab() == SettingsTab::Online) restore_defaults->display_hide();
    else restore_defaults->display_show();
    context.close();
    // Below nothing else: a menu, a prompt or the launcher hides it.
    update_overlay(recompui::is_context_shown(recompui::config::get_config_context_id()) || recompui::is_prompt_open() ||
        recompui::is_context_shown(recompui::get_launcher_context_id()) || !ultramodern::is_game_started());
    draw_hook(commands, framebuffer);
    overlay.publish_capture(recompui::is_context_capturing_input());
}
void deinitialize() {
    std::lock_guard input_lock(input::mutex());
    render3d::detach();
    exporter.reset();
    effects.reset();
    deinit_hook();
    overlay.publish_capture(false);
}
}
void install() {
    install_host_services();
    recompui::programconfig::set_program_name("World Driver Championship: Recompiled");
    recompui::programconfig::set_program_id(u8"WorldDriverChampionshipRecomp");
    recompui::register_primary_font("LatoLatin-Regular.ttf", "LatoLatin");
    recompui::register_extra_font("LatoLatin-Bold.ttf");
    input::configure();
    create_settings();
    recompui::config::finalize();
    // WDC starts its selected ROM automatically. The default frontend launcher
    // assumes supported_games[0] exists and also offers unsupported mod flows.
    recompui::register_launcher_init_callback([](recompui::LauncherMenu* menu) {
        auto context = recompui::get_launcher_context_id();
        auto* content = menu->get_menu_container();
        context.create_element<recompui::Label>(content, "Starting World Driver Championship...", recompui::LabelStyle::Large);
    });
    RT64::SetRenderHooks(initialize, render, deinitialize);
    RT64::SetRenderPictureHooks(begin_picture, end_picture);
}
void set_window(SDL_Window* value) { window = value; attach_host_window(value); }
bool captures_input() { return overlay.captures_input(); }
void open_saves() {
    if (captures_input()) return;
    opens_at = saves_page_id;
    overlay.open();
}
void open_online() {
    if (captures_input()) return;
    opens_at = online_page_id;
    overlay.open();
}
void close_settings() { if (captures_input()) overlay.close(); }
void toggle_settings() { if (captures_input()) overlay.close(); else overlay.open(); }
void track_pointer(const SDL_Event& event) {
    switch (event.type) {
    case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEWHEEL: set_pointer_active(true); break;
    case SDL_KEYDOWN: case SDL_CONTROLLERBUTTONDOWN: set_pointer_active(false); break;
    case SDL_CONTROLLERAXISMOTION: // Same threshold as RecompFrontend's stick navigation.
        if (std::abs(int(event.caxis.value)) > 16384) set_pointer_active(false);
        break;
    }
}
bool handle_event(const SDL_Event& event) {
    track_pointer(event);
    if (event.type == SDL_KEYDOWN && (event.key.keysym.mod & KMOD_CTRL)) snapshot_host_input();
    if (!captures_input() && handle_camera_event(event)) return true;
    if (!recompinput::binding::is_binding() && event.type == SDL_KEYDOWN && (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_F1)) {
        if (!event.key.repeat) toggle_settings();
        return true;
    }
    if (!captures_input() && event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_n && (event.key.keysym.mod & KMOD_CTRL)) {
        opens_at = race_page_id;
        overlay.open();
        return true;
    }
    if (!captures_input() && input::handle_menu_event(event)) return true;
    // Raise WDC's capture gate immediately for a mapped controller menu open.
    // Native UI events close it and handle navigation/remapping on presentation.
    if (!captures_input() && !recompinput::binding::is_binding() && event.type == SDL_CONTROLLERBUTTONDOWN) {
        const int profile = recompinput::profiles::get_sp_controller_profile_index();
        for (size_t i = 0; i < recompinput::num_bindings_per_input; ++i) {
            const auto field = recompinput::profiles::get_input_binding(profile, recompinput::GameInput::TOGGLE_MENU, i);
            if (field.input_type == recompinput::InputType::ControllerDigital && field.input_id == event.cbutton.button) {
                toggle_settings();
                // Do not queue the opening press: the native menu would close
                // itself again when processing it after our Open request.
                return true;
            }
        }
    }
    auto copy = event;
    input::handle_event(copy);
    return captures_input();
}
void request_settings(graphics::Settings settings, bool reset_window_mode) {
    std::lock_guard lock(settings_mutex);
    reset_window_mode |= pending_settings && pending_settings->reset_window_mode;
    pending_settings = SettingsRequest{settings, reset_window_mode};
}
graphics::Settings requested_settings() {
    std::lock_guard lock(settings_mutex);
    return pending_settings ? pending_settings->settings : graphics::snapshot();
}
void pump() {
    pump_host_services();
    std::lock_guard lock(settings_mutex);
    if (pending_settings) {
        const auto result = graphics::apply_window_settings(window, pending_settings->settings,
            pending_settings->reset_window_mode);
        pending_settings.reset();
        if (!result.empty()) error = result;
    }
}
void shutdown() { shutdown_host_services(); }
}
