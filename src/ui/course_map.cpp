#include "canvas.h"
#include "hub_page.h"
#include "race_hub.h"
#include "librecomp/game.hpp"
#include "RmlUi/Core/Context.h"
#include "RmlUi/Core/Element.h"
#include "RmlUi/Core/ElementInstancer.h"
#include "RmlUi/Core/Factory.h"
#include <algorithm>
#include <cmath>

namespace wdc::ui {
namespace {
// Draws the chosen course and, as it has no other scale, a dot that goes round it the
// way the race does. Presentation thread.
class CourseMap final : public Rml::Element {
public:
    explicit CourseMap(const Rml::String& tag) : Rml::Element(tag) {}
protected:
    void OnRender() override {
        auto* context = GetContext();
        auto* manager = GetRenderManager();
        const float scale = context ? context->GetDensityIndependentPixelRatio() : 0;
        if (!manager || !(scale > 0)) return;
        if (const int number = mapped_course; number != shown_) {
            line_ = hub::line(recomp::get_rom(), number);
            shown_ = number;
        }
        const auto corner = GetAbsoluteOffset(Rml::BoxArea::Content) / scale;
        const auto size = GetBox().GetSize(Rml::BoxArea::Content) / scale;
        if (line_.points.size() < 3 || size.x < 40 || size.y < 40) return;
        auto low = line_.points.front(), high = low;
        for (const auto p : line_.points) {
            low = {std::min(low.x, p.x), std::min(low.y, p.y)};
            high = {std::max(high.x, p.x), std::max(high.y, p.y)};
        }
        constexpr float border = 14;
        const float fit = std::min((size.x - 2 * border) / std::max(high.x - low.x, 1.0f), (size.y - 2 * border) / std::max(high.y - low.y, 1.0f));
        const float flip = mapped_mirrored ? -1.0f : 1.0f;
        std::vector<float> points;
        for (const auto p : line_.points) {
            const float x = corner.x + size.x / 2 + (p.x - (low.x + high.x) / 2) * fit * flip, y = corner.y + size.y / 2 - (p.y - (low.y + high.y) / 2) * fit;
            if (points.size() >= 2 && std::hypot(x - points[points.size() - 2], y - points.back()) < 1.5f) continue;
            points.push_back(x);
            points.push_back(y);
        }
        const size_t count = points.size() / 2;
        if (count < 3) return;
        constexpr Color accent = rgb(0xFFB81C);
        Canvas canvas(*manager, scale);
        canvas.path(points.data(), count, true, 11, rgb(0x0B1017, 0.7f));
        canvas.path(points.data(), count, true, 5, rgb(0xEAF0F6, 0.95f));
        const float dx = points[2] - points[0], dy = points[3] - points[1], length = std::max(std::hypot(dx, dy), 0.01f);
        canvas.line(points[0] - dy / length * 9, points[1] + dx / length * 9, points[0] + dy / length * 9, points[1] - dx / length * 9, 4, accent);
        const double turn = std::fmod(Rml::GetSystemInterface()->GetElapsedTime() / 9.0, 1.0) * double(count);
        const size_t at = size_t(turn) % count, after = (at + 1) % count;
        const float part = float(turn - std::floor(turn));
        canvas.disc(points[2 * at] + (points[2 * after] - points[2 * at]) * part, points[2 * at + 1] + (points[2 * after + 1] - points[2 * at + 1]) * part, 7, accent);
    }
private:
    hub::Line line_;
    int shown_ = 0;
};
}
void register_course_map() {
    static Rml::ElementInstancerGeneric<CourseMap> instancer;
    Rml::Factory::RegisterElementInstancer(course_map_tag, &instancer);
}
}
