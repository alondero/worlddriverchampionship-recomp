#include "wheel_page.h"
#include "wheel_device.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include <array>

namespace wdc::ui {
namespace {
using namespace recompui;
namespace device = wheel_device;
struct Role { const char *name, *ask; };
constexpr Role role_texts[device::roles] = {
    {"Steering", "Turn the wheel to the left"}, {"Throttle", "Press the throttle pedal"}, {"Brake", "Press the brake pedal"},
    {"A / Accelerate / Select", "Press a button"}, {"B / Brake / Back", "Press a button"}, {"Start / Pause", "Press a button"},
    {"Z", "Press a button"}, {"R", "Press a button"}, {"L", "Press a button"}};

// Looks at the wheel's state while the page is open.
class WheelRows : public Element {
public:
    WheelRows(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update)) {
        ContextId context = get_current_context();
        set_display(Display::Flex);
        set_flex_direction(FlexDirection::Column);
        set_padding_left(12);
        set_padding_right(12);
        set_gap(8);
        set_as_navigation_container(NavigationType::Vertical);
        note = context.create_element<Label>(this, LabelStyle::Small);
        note->set_color(theme::color::TextA80);
        list = context.create_element<Container>(this, FlexDirection::Column, JustifyContent::FlexStart);
        list->set_gap(8);
        list->set_as_navigation_container(NavigationType::Vertical);
        for (int role = 0; role < device::roles; ++role) {
            auto* row = context.create_element<Container>(list, FlexDirection::Row, JustifyContent::FlexStart);
            row->set_gap(16);
            row->set_align_items(AlignItems::Center);
            row->set_as_navigation_container(NavigationType::Horizontal);
            auto* label = context.create_element<Label>(row, role_texts[role].name, LabelStyle::Small);
            label->set_width(220);
            label->set_flex_shrink(0);
            values[size_t(role)] = context.create_element<Label>(row, LabelStyle::Small);
            values[size_t(role)]->set_width(280);
            values[size_t(role)]->set_flex_shrink(0);
            auto* button = context.create_element<Button>(row, "Change", ButtonStyle::Tertiary, ButtonSize::Medium);
            button->add_pressed_callback([role] { device::learn(device::status().learning == role ? -1 : role); });
        }
        auto* last = context.create_element<Container>(list, FlexDirection::Row, JustifyContent::FlexStart);
        auto* reset = context.create_element<Button>(last, "Usual layout", ButtonStyle::Tertiary, ButtonSize::Medium);
        reset->add_pressed_callback([] { device::reset_bindings(); });
        show();
        queue_update();
    }
    ~WheelRows() override { device::learn(-1); }
protected:
    std::string_view get_type_name() override { return "WheelRows"; }
    void process_event(const Event& event) override {
        if (event.type != EventType::Update) return;
        show();
        queue_update();
    }
private:
    void show() {
        const auto now = device::status();
        set(note, now.wheel.empty() ? "No steering wheel found. For a wheel or pedals that are not recognized, choose Change next to Steering and turn it." :
            now.wheel + (now.force ? " with force feedback." : ". Its motor cannot be used."), shown_note);
        for (size_t i = 0; i < values.size(); ++i)
            set(values[i], now.learning == int(i) ? std::string(role_texts[i].ask) + "..." : now.bound[i], shown[i]);
    }
    static void set(Label* label, const std::string& text, std::string& last) {
        if (text == last) return;
        last = text;
        label->set_text(text);
    }
    Label* note = nullptr;
    Container* list = nullptr;
    std::array<Label*, device::roles> values{};
    std::array<std::string, device::roles> shown;
    std::string shown_note;
};
}
void create_wheel_rows(ContextId context, Element* parent) { context.create_element<WheelRows>(parent); }
}
