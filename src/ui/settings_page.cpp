#include "settings_page.h"
#include "config/ui_config_option.h"
#include "elements/ui_button.h"
#include "elements/ui_config_page.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "recompui/config.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <unordered_map>

namespace wdc::ui {
namespace {
using namespace recompui;
using recomp::config::Config;
using recomp::config::ConfigOptionType;
using recomp::config::ConfigOptionUpdateType;
using recomp::config::ConfigValueVariant;
using ExpandedSections = std::unordered_map<size_t, bool>; // By section index.
using OpenedValues = std::vector<std::pair<Config*, nlohmann::json>>;
constexpr float side_panel_percent = 34;
// Keep switches and notes near the text they belong to.
constexpr float switch_row_width = 620;
constexpr float row_width = 900;
std::atomic<bool> pointer_active{true};

std::vector<Config*> page_configs(const PageLayout& layout) {
    std::vector<Config*> result;
    for (const auto& section : layout.sections)
        for (const auto& option : section.options)
            if (std::ranges::find(result, option.config) == result.end()) result.push_back(option.config);
    return result;
}
bool any_dirty(const std::vector<Config*>& configs) {
    return std::ranges::any_of(configs, [](Config* config) { return config->requires_confirmation && config->is_dirty(); });
}
void apply(const std::vector<Config*>& configs) {
    for (auto* config : configs)
        if (config->requires_confirmation && config->is_dirty()) config->save_config();
}

template <typename Base>
struct TitledOption final : Base {
    void process_event(const Event& event) override {
        if (event.type != EventType::Hover || pointer_active) Base::process_event(event);
    }
    template <typename... Args>
    TitledOption(ResourceId rid, Element* parent, const std::string& title, Args&&... args)
        : Base(rid, parent, std::forward<Args>(args)...) {
        if (!title.empty()) this->name_label->set_text(title);
        if constexpr (std::is_same_v<Base, ConfigOptionEnum>) {
            this->details_label->set_color(theme::color::SecondaryL);
            this->details_label->set_white_space(WhiteSpace::Nowrap);
            this->details_label->set_margin_left(12);
        }
    }
};

class SettingsPage final : public ConfigPage {
    struct Row {
        PageOption option;
        size_t index;
        ConfigOptionElement* element;
    };
    PageLayout layout;
    std::vector<Config*> configs;
    std::vector<Row> rows;
    std::shared_ptr<ExpandedSections> expanded;
    Label* panel_title{};
    Label* panel_text{};
    const Row* highlighted{};
    Button* apply_button{};

    std::string_view get_type_name() override { return "SettingsPage"; }

    // The row and the side panel light up together.
    void highlight(const Row* row) {
        if (highlighted) highlighted->element->set_background_color(theme::color::Transparent);
        highlighted = row;
        if (row) row->element->set_background_color(theme::color::TextA5);
        if (!row) {
            panel_title->display_hide();
            panel_text->set_text(layout.intro);
            return;
        }
        const auto& option = row->option.config->get_option(row->index);
        panel_title->display_show();
        panel_title->set_text(row->option.title.empty() ? option.name : row->option.title);
        panel_text->set_text(row->option.description.empty() ? option.description : row->option.description);
    }
    void add_option(ContextId context, Element* parent, const PageOption& option, bool two_columns) {
        const auto slot = rows.size();
        const auto index = option.config->get_config_schema().options_by_id.at(option.id);
        auto set_value = [config = option.config](const std::string& id, ConfigValueVariant value) {
            config->set_option_value(id, value);
        };
        auto hover = [this, slot](const std::string&) { highlight(&rows[slot]); };
        auto create = [&]<typename T>() -> ConfigOptionElement* {
            return context.create_element<TitledOption<T>>(parent, option.title, option.id, index,
                option.config, set_value, hover);
        };
        ConfigOptionElement* element = nullptr;
        switch (option.config->get_option(index).type) {
        case ConfigOptionType::Enum: element = create.operator()<ConfigOptionEnum>(); break;
        case ConfigOptionType::Number: element = create.operator()<ConfigOptionNumber>(); break;
        case ConfigOptionType::String: element = create.operator()<ConfigOptionString>(); break;
        case ConfigOptionType::Bool:
            element = create.operator()<ConfigOptionBool>();
            // One line per switch: the name on the left, the switch on the right.
            element->set_flex_direction(FlexDirection::Row);
            element->set_align_items(AlignItems::Center);
            element->set_justify_content(JustifyContent::SpaceBetween);
            break;
        default: return;
        }
        element->set_max_width(option.config->get_option(index).type == ConfigOptionType::Bool ? switch_row_width : row_width);
        element->set_padding_top(9);
        element->set_padding_bottom(9);
        element->set_border_radius(theme::border::radius_md);
        if (two_columns) {
            element->set_width(50, Unit::Percent);
            element->set_padding_right(36);
        }
        element->update_disabled();
        element->update_hidden();
        rows.push_back({option, index, element});
    }
    void add_section(ContextId context, Element* parent, const PageSection& section, size_t section_index) {
        auto* box = context.create_element<Container>(parent, FlexDirection::Column, JustifyContent::FlexStart);
        box->set_width(100, Unit::Percent);
        box->set_height_auto();
        box->set_padding_bottom(10);
        box->set_align_items(AlignItems::FlexStart);
        box->set_as_navigation_container(NavigationType::Vertical);
        if (section_index != 0) {
            box->set_border_top_width(theme::border::width);
            box->set_border_top_color(theme::color::BorderSoft);
            box->set_padding_top(10);
        }
        if (!section.title.empty()) {
            auto* title = context.create_element<Label>(box, section.title, theme::Typography::LabelSM);
            title->set_color(theme::color::PrimaryL);
            title->set_text_transform(TextTransform::Uppercase);
            title->set_padding_left(12);
            title->set_padding_bottom(4);
        }
        Button* toggle = nullptr;
        if (!section.expand_label.empty()) {
            toggle = context.create_element<Button>(box, section.expand_label, ButtonStyle::Tertiary, ButtonSize::Medium);
            toggle->set_white_space(WhiteSpace::Nowrap);
            toggle->set_margin_left(12);
            toggle->set_margin_top(4);
        }
        auto* content = context.create_element<Container>(box,
            section.two_columns ? FlexDirection::Row : FlexDirection::Column, JustifyContent::FlexStart);
        content->set_width(100, Unit::Percent);
        content->set_height_auto();
        if (section.two_columns) content->set_flex_wrap(FlexWrap::Wrap);
        content->set_as_navigation_container(section.two_columns ? NavigationType::Auto : NavigationType::Vertical);
        for (const auto& option : section.options) add_option(context, content, option, section.two_columns);
        if (section.extra) section.extra(context, content);
        if (!toggle) return;
        auto show = [toggle, content, label = section.expand_label](bool open) {
            toggle->set_text((open ? "Hide " : "Show ") + label);
            // Disabled content also leaves keyboard and controller navigation.
            content->set_enabled(open);
            if (open) content->display_show(); else content->display_hide();
        };
        show((*expanded)[section_index]);
        toggle->add_pressed_callback([this, show, section_index] {
            auto& open = (*expanded)[section_index];
            open = !open;
            show(open);
        });
    }
    void refresh_options() {
        for (auto* config : configs) {
            for (const auto& change : config->get_config_option_updates()) {
                const auto row = std::ranges::find_if(rows, [&](const Row& candidate) {
                    return candidate.option.config == config && candidate.index == change.option_index;
                });
                if (row == rows.end()) continue;
                for (const auto update : change.updates) switch (update) {
                case ConfigOptionUpdateType::Disabled: row->element->update_disabled(); break;
                case ConfigOptionUpdateType::Hidden: row->element->update_hidden(); break;
                case ConfigOptionUpdateType::Value: row->element->update_value(); break;
                case ConfigOptionUpdateType::EnumDetails:
                    static_cast<ConfigOptionEnum*>(row->element)->update_enum_details(); break;
                case ConfigOptionUpdateType::EnumDisabled:
                    static_cast<ConfigOptionEnum*>(row->element)->update_enum_disabled(); break;
                case ConfigOptionUpdateType::Description:
                    if (highlighted == &*row) highlight(highlighted);
                    break;
                }
            }
            config->clear_config_option_updates();
        }
    }
    void process_event(const Event& event) override {
        if (event.type == EventType::Hover) {
            if (pointer_active && !std::get<EventHover>(event.variant).active) highlight(nullptr);
        } else if (event.type == EventType::Update) {
            refresh_options();
            if (apply_button && apply_button->is_enabled() != any_dirty(configs)) apply_button->set_enabled(any_dirty(configs));
            queue_update();
        } else if (event.type == EventType::MenuAction) {
            if (std::get<EventMenuAction>(event.variant).action == MenuAction::Apply) apply(configs);
        }
    }
public:
    SettingsPage(ResourceId rid, Element* parent, PageLayout page_layout, std::shared_ptr<ExpandedSections> expanded_sections)
        : ConfigPage(rid, parent, Events(EventType::Hover, EventType::Update, EventType::MenuAction)),
          layout(std::move(page_layout)), configs(page_configs(layout)), expanded(std::move(expanded_sections)) {
        auto context = get_current_context();
        set_as_navigation_container(NavigationType::Vertical);
        size_t option_count = 0;
        for (const auto& section : layout.sections) option_count += section.options.size();
        rows.reserve(option_count); // The side panel keeps a pointer to a row.

        auto* left = body->get_left();
        left->set_padding(0);
        left->set_display(Display::Block);
        left->set_position(Position::Relative);
        left->set_height(100, Unit::Percent);
        left->set_flex_basis(100 - side_panel_percent, Unit::Percent);
        auto* scroll = context.create_element<Element>(left, 0, "div", false);
        scroll->set_display(Display::Block);
        scroll->set_width(100, Unit::Percent);
        scroll->set_min_height(100, Unit::Percent);
        scroll->set_max_height(100, Unit::Percent);
        scroll->set_padding(16);
        scroll->set_overflow_y(Overflow::Auto);
        scroll->set_as_navigation_container(NavigationType::Vertical);
        for (size_t i = 0; i < layout.sections.size(); ++i) add_section(context, scroll, layout.sections[i], i);

        auto* right = body->get_right();
        right->set_flex_basis(side_panel_percent, Unit::Percent);
        right->set_padding(24);
        right->set_border_left_width(theme::border::width);
        right->set_border_left_color(theme::color::BorderSoft);
        panel_title = context.create_element<Label>(right, theme::Typography::LabelMD);
        panel_title->set_margin_bottom(12);
        panel_text = context.create_element<Label>(right, theme::Typography::Body);
        panel_text->set_line_height(30);
        panel_text->set_color(theme::color::TextA80);
        highlight(nullptr);
        if (layout.side) layout.side(context, right);

        if (std::ranges::any_of(configs, &Config::requires_confirmation)) {
            add_footer()->set_as_navigation_container(NavigationType::Horizontal);
            apply_button = context.create_element<Button>(footer->get_right(), "Apply", ButtonStyle::Secondary);
            apply_button->set_enabled(any_dirty(configs));
            apply_button->set_as_primary_focus();
            apply_button->add_pressed_callback([this] { apply(configs); });
        }
        queue_update();
    }
};
}
void set_pointer_active(bool active) { pointer_active = active; }
void add_settings_page(const std::string& name, const std::string& id,
    std::function<PageLayout()> layout, std::function<void()> on_close) {
    auto expanded = std::make_shared<ExpandedSections>();
    auto opened = std::make_shared<OpenedValues>();
    recompui::config::create_tab(name, id,
        [layout, expanded, opened](ContextId context, Element* parent) {
            auto page = layout();
            opened->clear();
            for (auto* config : page.save_on_close) opened->emplace_back(config, config->get_json_config());
            context.create_element<SettingsPage>(parent, std::move(page), expanded);
        },
        [layout, name](TabCloseContext reason) {
            const auto configs = page_configs(layout());
            if (!any_dirty(configs)) return true;
            const auto finish = [reason] { if (reason == TabCloseContext::ModalClose) recompui::config::close(); };
            open_choice_prompt("Apply your " + name + " changes?", "You changed some settings but have not applied them yet.",
                "Apply", "Discard",
                [configs, finish] { apply(configs); finish(); },
                [configs, finish] {
                    for (auto* config : configs) if (config->requires_confirmation) config->revert_temp_config();
                    finish();
                },
                ButtonStyle::Success, ButtonStyle::Danger, true);
            return false;
        },
        [opened, on_close](TabCloseContext) {
            for (const auto& [config, values] : *opened)
                if (config->get_json_config() != values) config->save_config();
            opened->clear();
            if (on_close) on_close();
        });
}
}
