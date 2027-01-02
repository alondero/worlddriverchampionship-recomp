#include "canvas.h"
#include "online_overlay.h"
#include "photo_panel.h"
#include "race_hud.h"
#include "replay_bar.h"
#include "game_menu_modern.h"
#include "input.h"
#include "core/ui_context.h"
#include "recompui/recompui.h"
#include "util/file.h"
#include "RmlUi/Core/Context.h"
#include "RmlUi/Core/Element.h"
#include "RmlUi/Core/ElementInstancer.h"
#include "RmlUi/Core/Factory.h"
#include <algorithm>
#include <chrono>

namespace wdc::ui {
namespace {
// What the port adds to a page of the game's menus cannot be seen there. So a line
// below it says so, for the first seconds of each visit.
class MenuHint {
public:
    static bool wanted() { return menu_modern::shows_car() || menu_modern::takes_names(); }
    void draw(Canvas& canvas, float width, float height, double now) {
        constexpr double stays = 7, fades = 0.4;
        const bool names = menu_modern::takes_names();
        if (!wanted() || names != names_ || now - seen_ > 1) began_ = now;
        names_ = names;
        seen_ = now;
        const double age = now - began_;
        if (!wanted() || age >= stays) return;
        const std::string text = names ? "Type on your keyboard. Enter finishes." : input::used_gamepad() ?
            "Right stick: look around   Left stick click: zoom   X: rev   LB: lights" :
            "Drag: look around   Wheel: zoom   E: rev   V: headlights   B: brake lights";
        constexpr float size = 24;
        const float wide = canvas.text_width(text, size, false) + 48;
        canvas.fade(float(std::min({age / fades, (stays - age) / fades, 1.0})));
        canvas.rectangle((width - wide) / 2, height - 66, wide, 44, rgb(0x0B1017, 0.78f), 10);
        canvas.text(text, width / 2, height - 36, size, rgb(0xF5F7FA), Align::Center, false);
        canvas.fade(1);
    }
private:
    double began_ = 0, seen_ = -10;
    bool names_ = false;
};
// Its document is assets/race_hud.rml. What it draws changes with every picture,
// so it is no tree of elements but one that paints itself.
class OverlayElement final : public Rml::Element {
public:
    explicit OverlayElement(const Rml::String& tag) : Rml::Element(tag) {}
protected:
    void OnRender() override {
        auto* context = GetContext();
        auto* manager = GetRenderManager();
        if (!context || !manager) return;
        const float scale = context->GetDensityIndependentPixelRatio();
        const auto pixels = context->GetDimensions();
        if (!(scale > 0) || pixels.x <= 0 || pixels.y <= 0) return;
        const float width = float(pixels.x) / scale, height = float(pixels.y) / scale;
        const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        const auto settings = graphics::snapshot();
        Canvas canvas(*manager, scale);
        const auto snapshot = telemetry::latest();
        if (settings.hud_style != graphics::HudStyle::Classic)
            hud_.draw(canvas, snapshot, settings, hud_area(settings, width, height), now);
        canvas.fade(1);
        hint_.draw(canvas, width, height, now);
        draw_online(canvas, width, height);
        draw_bar(canvas, width, height, now);
        draw_photo_panel(canvas, width, height, now);
        const bool detailed = settings.performance_overlay == graphics::PerformanceOverlay::Detailed;
        if (settings.performance_overlay != graphics::PerformanceOverlay::Off)
            draw_performance(canvas, perf::snapshot(now), detailed, detailed ? 44.0f : 8.0f, detailed ? 348.0f : 8.0f);
    }
private:
    RaceHud hud_;
    MenuHint hint_;
};
recompui::ContextId context = recompui::ContextId::null();
}

void create_overlay() {
    static Rml::ElementInstancerGeneric<OverlayElement> instancer;
    Rml::Factory::RegisterElementInstancer("wdc-overlay", &instancer);
    context = recompui::create_context(recompui::file::get_asset_path("race_hud.rml"));
    context.set_captures_input(false);
    context.set_captures_mouse(false);
}
void update_overlay(bool settings_open) {
    if (context == recompui::ContextId::null()) return;
    const auto settings = graphics::snapshot();
    const bool wanted = !settings_open && (MenuHint::wanted() || online_wanted() || bar_wanted() || photo_panel_wanted() || settings.hud_style != graphics::HudStyle::Classic ||
        settings.performance_overlay != graphics::PerformanceOverlay::Off);
    if (wanted == recompui::is_context_shown(context)) return;
    if (wanted) recompui::show_context(context, "");
    else recompui::hide_context(context);
}
}
