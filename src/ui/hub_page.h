#pragma once
#include "game_warp.h"
#include "settings_page.h"
#include <atomic>
#include <functional>

// The first part of the Race tab: a race that starts from here. Presentation thread.
namespace wdc::ui {
// Set before the first picture; empty in tests.
struct HubActions {
    std::function<void(warp::Request)> start; // leaves the settings too
};
inline HubActions hub_actions;
void create_hub_rows(recompui::ContextId context, recompui::Element* parent);
void create_hub_side(recompui::ContextId context, recompui::Element* parent); // the course, seen from above
void close_hub();

// The element that draws the map, src/ui/course_map.cpp. What it shows is a course of
// src/race_hub.h, 1 to 58.
inline constexpr const char* course_map_tag = "wdc-course-map";
void register_course_map();             // before the page is opened
inline std::atomic<int> mapped_course{1};
inline std::atomic<bool> mapped_mirrored{false};
}
