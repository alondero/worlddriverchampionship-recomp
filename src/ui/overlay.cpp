#include "canvas.h"
#include "race_hud.h"
#include "core/ui_context.h"
#include "recompui/recompui.h"
#include "util/file.h"
#include "RmlUi/Core/Context.h"
#include "RmlUi/Core/Element.h"
#include "RmlUi/Core/ElementInstancer.h"
#include "RmlUi/Core/Factory.h"
#include <chrono>

namespace wdc::ui {
namespace {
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
        const bool detailed = settings.performance_overlay == graphics::PerformanceOverlay::Detailed;
        if (settings.performance_overlay != graphics::PerformanceOverlay::Off)
            draw_performance(canvas, perf::snapshot(now), detailed, detailed ? 44.0f : 8.0f, detailed ? 140.0f : 8.0f);
    }
private:
    RaceHud hud_;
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
    const bool wanted = !settings_open && (settings.hud_style != graphics::HudStyle::Classic ||
        settings.performance_overlay != graphics::PerformanceOverlay::Off);
    if (wanted == recompui::is_context_shown(context)) return;
    if (wanted) recompui::show_context(context, "");
    else recompui::hide_context(context);
}
}
