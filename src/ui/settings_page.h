#pragma once
#include "librecomp/config.hpp"
#include "recompui/recompui.h"
#include <functional>
#include <string>
#include <vector>

namespace wdc::ui {
// Presentation only: a page arranges options that live in one or more Config
// objects. Moving an option between pages or sections never changes how or
// where it is stored.
struct PageOption {
    recomp::config::Config* config;
    std::string id;
    // Replace the wording of options created by RecompFrontend. Empty keeps it.
    std::string title{}, description{};
};
struct PageSection {
    std::string title;
    std::vector<PageOption> options;
    // A non-empty label starts the section collapsed behind a button. The
    // open/closed state lasts until the application closes.
    std::string expand_label{};
    bool two_columns = false;
    // Extra content below the options, for controls an option list cannot show.
    std::function<void(recompui::ContextId, recompui::Element*)> extra{};
};
struct PageLayout {
    std::string intro; // Shown in the side panel until an option is highlighted.
    std::vector<PageSection> sections;
    // Live configs with no save of their own. They are written when the tab
    // closes, and only if a value changed while it was open.
    std::vector<recomp::config::Config*> save_on_close{};
    // Stays in sight below the help text while the page scrolls.
    std::function<void(recompui::ContextId, recompui::Element*)> side{};
};
// Add a tab. The layout is built each time the tab opens, on the presentation
// thread. Configs with requires_confirmation share one Apply button and an
// apply-or-discard prompt.
void add_settings_page(const std::string& name, const std::string& id,
    std::function<PageLayout()> layout, std::function<void()> on_close = {});
// Tell pages whether the player last used the pointer or keys/controller.
// Safe from any thread. Without it, a row that scrolls under a resting pointer
// would replace the description of the row that has focus.
void set_pointer_active(bool active);
}
