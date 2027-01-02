#include "mods_page.h"
#include "frontend.h"
#include "mod_packs.h"
#include "pack_files.h"
#include "saves_page.h"
#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_toggle.h"
#include <array>
#include <memory>
#include <set>
#include <system_error>

namespace wdc::ui {
namespace {
using namespace recompui;

// A few mods of the list, with texts and buttons that change in place: an element
// is never removed while one of its own buttons runs.
class ModList : public std::enable_shared_from_this<ModList> {
public:
    static constexpr int shown = 6;
    void create(ContextId context, Element* parent) {
        const auto self = weak_from_this();
        const auto row_of = [&](Element* above) {
            auto* row = context.create_element<Container>(above, FlexDirection::Row, JustifyContent::FlexStart);
            row->set_gap(12);
            row->set_align_items(AlignItems::Center);
            row->set_as_navigation_container(NavigationType::Horizontal);
            return row;
        };
        const auto button_of = [&](Element* row, const char* text, auto act) {
            auto* button = context.create_element<Button>(row, text, ButtonStyle::Tertiary, ButtonSize::Medium);
            button->set_white_space(WhiteSpace::Nowrap);
            button->add_pressed_callback([self, act] { if (const auto list = self.lock()) act(*list); });
            return button;
        };
        auto* content = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
        content->set_padding_left(12);
        content->set_padding_right(12);
        content->set_gap(16);
        content->set_as_navigation_container(NavigationType::Vertical);
        hint = context.create_element<Label>(content, LabelStyle::Small);
        hint->set_color(theme::color::TextA80);
        for (int i = 0; i < shown; ++i) {
            auto& row = rows[size_t(i)];
            row.element = context.create_element<Container>(content, FlexDirection::Column, JustifyContent::FlexStart);
            row.element->set_gap(4);
            auto* head = row_of(row.element);
            row.title = context.create_element<Label>(head, LabelStyle::Normal);
            row.title->set_width(400);
            row.title->set_flex_shrink(0);
            row.toggle = context.create_element<Toggle>(head, ToggleSize::Medium);
            // `show` sets the switch as well. A value that is there already changes nothing.
            row.toggle->add_checked_callback([self, i](bool on) {
                const auto list = self.lock();
                if (!list || list->showing || list->rows[size_t(i)].folder.empty()) return;
                mods::set_enabled(list->rows[size_t(i)].folder, on);
                list->show();
            });
            row.up = button_of(head, "Up", [i](ModList& list) { list.move(i, -1); });
            row.down = button_of(head, "Down", [i](ModList& list) { list.move(i, 1); });
            row.view = button_of(head, "Use its view", [i](ModList& list) { list.view(i); });
            row.about = context.create_element<Label>(row.element, LabelStyle::Small);
            row.about->set_color(theme::color::TextA80);
            row.state = context.create_element<Label>(row.element, LabelStyle::Small);
            row.state->set_color(theme::color::WarningL);
        }
        pages = row_of(content);
        before = button_of(pages, "Previous", [](ModList& list) { --list.page; list.show(); });
        after = button_of(pages, "Next", [](ModList& list) { ++list.page; list.show(); });
        auto* tools = row_of(content);
        button_of(tools, "Open folder", [](ModList&) {
            std::error_code error;
            std::filesystem::create_directories(mods::directory(), error);
            if (saves_actions.open_folder) saves_actions.open_folder(mods::directory());
        });
        button_of(tools, "Look for changes", [](ModList& list) { mods::rescan(); list.show(); });
        show();
    }
    void show() {
        seen = mods::revision();
        const auto found = mods::list();
        const int last = found.empty() ? 0 : int(found.size() - 1) / shown;
        page = std::clamp(page, 0, last);
        hint->set_text(found.empty() ? "No mods yet. Put the folder of a mod in " + pack_files::utf8(mods::directory()) + "." :
            "Where two mods change the same thing, the upper one wins.");
        showing = true;
        for (int i = 0; i < shown; ++i) {
            auto& row = rows[size_t(i)];
            const size_t at = size_t(page * shown + i);
            display(row.element, at < found.size());
            row.folder = at < found.size() ? found[at].folder : std::string{};
            if (at >= found.size()) continue;
            const auto& mod = found[at];
            row.title->set_text(mod.name + (mod.version_text.empty() ? "" : " " + mod.version_text));
            if (row.toggle->is_checked() != mod.enabled) row.toggle->set_checked(mod.enabled);
            row.up->set_enabled(at > 0);
            row.down->set_enabled(at + 1 < found.size());
            display(row.view, mod.usable() && !(mod.provides.camera.empty() && mod.provides.hud.empty()));
            std::string about = mod.author.empty() ? "" : "By " + mod.author + ". ";
            if (const auto contents = describe_contents(mod); !contents.empty()) about += "Has " + contents + ".";
            if (!mod.description.empty()) about += (about.empty() ? "" : "\n") + mod.description;
            text(row.about, about);
            text(row.state, describe_state(mod));
        }
        showing = false;
        display(pages, last > 0);
        before->set_enabled(page > 0);
        after->set_enabled(page < last);
    }
    // A model that cannot be loaded is found out while the page is open.
    void update() { if (seen != mods::revision()) show(); }

private:
    struct Row {
        Container* element = nullptr;
        Label* title = nullptr;
        Label* about = nullptr;
        Label* state = nullptr;
        Toggle* toggle = nullptr;
        Button* up = nullptr;
        Button* down = nullptr;
        Button* view = nullptr;
        std::string folder;
    };
    static void display(Element* element, bool on) { element->set_display(on ? Display::Flex : Display::None); }
    static void text(Label* label, const std::string& words) {
        label->set_text(words);
        label->set_display(words.empty() ? Display::None : Display::Block);
    }
    void move(int i, int places) {
        mods::move(rows[size_t(i)].folder, places);
        show();
    }
    void view(int i) {
        for (const auto& mod : mods::list()) if (mod.folder == rows[size_t(i)].folder) use_view(mod);
    }
    std::array<Row, shown> rows;
    Label* hint = nullptr;
    Container* pages = nullptr;
    Button* before = nullptr;
    Button* after = nullptr;
    int page = 0;
    bool showing = false;
    uint64_t seen = 0;
};
std::shared_ptr<ModList> list;

class Watcher : public Element {
public:
    Watcher(ResourceId rid, Element* parent) : Element(rid, parent, Events(EventType::Update)) { queue_update(); }
protected:
    std::string_view get_type_name() override { return "ModWatcher"; }
    void process_event(const Event& event) override {
        if (event.type != EventType::Update) return;
        if (list) list->update();
        queue_update();
    }
};
}

std::string describe_contents(const mods::Mod& mod) {
    const auto& own = mod.provides;
    std::string text;
    const auto add = [&](size_t count, const char* one, const char* many) {
        if (count) text += (text.empty() ? "" : ", ") + std::to_string(count) + " " + (count == 1 ? one : many);
    };
    const auto name = [&](bool has, const char* what) { if (has) text += (text.empty() ? "" : ", ") + std::string(what); };
    std::set<std::filesystem::path> props;      // one model may stand in many places
    for (const auto& [id, prop] : own.props) props.insert(prop.model);
    for (const auto& [id, prop] : own.shapes) props.insert(prop.model);
    add(own.cars.size(), "car", "cars");
    add(props.size(), "trackside model", "trackside models");
    add(own.liveries.size(), "livery", "liveries");
    add(own.tunings.size(), "car setup", "car setups");
    name(!own.textures.empty(), "textures");
    name(!own.audio.empty(), "sounds");
    name(!own.camera.empty(), "cameras");
    name(!own.hud.empty(), "a race display");
    return text;
}
std::string describe_state(const mods::Mod& mod) {
    std::string text;
    const auto add = [&](const std::string& line) { text += (text.empty() ? "" : "\n") + line; };
    const auto& problem = mod.enabled ? mod.problem : mod.damage;
    if (!problem.empty()) add("Not used. " + problem + ".");
    if (!mod.usable()) return text;
    const auto& own = mod.provides;
    if (!mods::models_drawn() && !(own.cars.empty() && own.props.empty() && own.shapes.empty() && own.liveries.empty()))
        add("Its models do not show with the picture settings in use.");
    for (const auto& note : mod.notes) add(note);
    for (const auto& note : mods::pack_problems(mod)) add(note);
    return text;
}
void use_view(const mods::Mod& mod) {
    auto settings = requested_settings();
    for (const auto* theme : {&mod.provides.camera, &mod.provides.hud})
        for (const auto& [key, value] : *theme) graphics::set_value(settings, key, value);
    request_settings(graphics::normalize(settings));
}

PageLayout mods_page() {
    return {"Mods change how the game looks and sounds: cars, trackside models, textures, music and more. None changes a race by itself, so your times still count.\n\n"
            "Changes are saved and used at once. A new model shows from the next race.", {
        {"Mods", {}, "", false, [](ContextId context, Element* parent) {
            mods::rescan();
            list = std::make_shared<ModList>();
            list->create(context, parent);
            context.create_element<Watcher>(parent);
        }},
    }};
}
void close_mods() { list.reset(); }
}
