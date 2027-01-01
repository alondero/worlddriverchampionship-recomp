#pragma once
#include "recompui/recompui.h"

namespace wdc::ui {
// The rows of the Driving page that say what a steering wheel's axes and
// buttons do, and let the player change that by moving them. Presentation thread.
void create_wheel_rows(recompui::ContextId context, recompui::Element* parent);
}
