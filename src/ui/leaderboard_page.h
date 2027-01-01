#pragma once
#include "recompui/recompui.h"
#include <filesystem>

// The part of the Saves tab that shows other players' times and fetches their
// ghosts (src/leaderboard_client.h). Presentation thread.
namespace wdc::ui {
void create_leaderboard(recompui::ContextId context, recompui::Element* parent);
void create_leaderboard_settings(recompui::ContextId context, recompui::Element* parent);
}
