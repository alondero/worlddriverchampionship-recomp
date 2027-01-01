#undef NDEBUG
#include "game_menu_modern.h"
#include "race_hub.h"
#include <cassert>
#include <cmath>
#include <numbers>

// Host part of the menus' additions: names, the view round a car, the speed, and what
// the page that starts a race accepts.
using namespace wdc;
using namespace wdc::menu_modern;

static void test_names() {
    assert(name_letter('A') == 'a' && name_letter('z') == 'z' && name_letter('7') == '7' && name_letter('#') == '#' && name_letter(' ') == ' ');
    for (const uint32_t none : {uint32_t('<'), uint32_t('~'), uint32_t('\n'), uint32_t(0), uint32_t('"'), uint32_t(0xE9), uint32_t(0x1F600)}) assert(!name_letter(none));
    std::string name;
    assert(!type(name, {Key::Backspace}) && name.empty());
    for (const char c : std::string_view("abcdefghijkl")) assert(type(name, {Key::Letter, c}));
    assert(!type(name, {Key::Letter, 'm'}) && name == "abcdefghijkl" && int(name.size()) == longest_name);
    assert(type(name, {Key::Backspace}) && name == "abcdefghijk");
    assert(!type(name, {Key::Enter}) && name == "abcdefghijk");

    // Nothing is kept while no page takes a name.
    typed("early");
    take_names(true);
    assert(takes_names() && !next_press());
    typed("R\xC3\xA9" "d<~\xF0\x9F\x98\x80 9\xFF"); // an accent, keys of the ROM's keyboard, a picture and a broken byte
    pressed(Key::Backspace);
    pressed(Key::Enter);
    name.clear();
    bool entered = false;
    while (const auto press = next_press()) {
        type(name, *press);
        entered = press->key == Key::Enter;
    }
    assert(name == "rd " && entered);
    typed("late");
    take_names(false);
    take_names(true);
    assert(!next_press());
    take_names(false);
    assert(!takes_names());
}

static void test_view() {
    constexpr float pi = std::numbers::pi_v<float>;
    assert(std::abs(wrapped(3 * pi) - pi) < 1e-4f || std::abs(wrapped(3 * pi) + pi) < 1e-4f);
    assert(std::abs(wrapped(-7) - (2 * pi - 7)) < 1e-4f && wrapped(1) == 1);
    for (const float pitch : {-100.0f, -0.2f, 0.5f, 100.0f, NAN})
        for (const float distance : {-1.0f, 4.0f, 1000.0f, NAN}) {
            const auto orbit = clamped({12.0f, pitch, distance});
            const auto shot = shot_of(orbit);
            assert(std::abs(orbit.yaw) <= pi + 1e-4f && orbit.pitch <= highest_pitch && orbit.distance >= nearest && orbit.distance <= farthest);
            assert(shot.height >= least_height(orbit.distance) - 1e-3f && shot.distance > 0);
        }
    Camera camera;
    constexpr Shot stock{stock_yaw, stock_height, stock_distance};
    auto shot = camera.advance(stock);
    assert(!camera.away() && shot.yaw == stock.yaw);
    camera.turn(1.0f, 0);
    camera.zoom(100);
    Shot last = stock;
    for (int i = 0; i < 300; ++i) {
        shot = camera.advance(stock);
        assert(std::abs(wrapped(shot.yaw - last.yaw)) < 0.3f && std::abs(shot.distance - last.distance) < 0.5f); // no jumps
        last = shot;
    }
    assert(camera.away() && std::abs(wrapped(shot.yaw - stock_yaw - 1)) < 0.02f);
    assert(camera.wanted().distance == nearest);
    camera.leave();
    for (int i = 0; i < 300; ++i) shot = camera.advance(stock);
    assert(!camera.away() && std::abs(shot.yaw - stock.yaw) < 1e-3f && std::abs(shot.distance - stock.distance) < 1e-3f);

    ask({.yaw = 1});
    show_car(true);
    assert(shows_car() && take_wishes().yaw == 0); // from before the car was there
    ask({.yaw = 1});
    ask({.yaw = 0.5f, .headlights = true});
    rev(true);
    const auto wish = take_wishes();
    assert(wish.yaw == 1.5f && wish.headlights && wish.revving);
    const auto next = take_wishes();
    assert(next.yaw == 0 && !next.headlights && next.revving);
    rev(false);
    assert(!take_wishes().revving);
    show_car(false);

    Lamps lamps;
    step_lamps(lamps); assert(lamps.head && !lamps.brake);
    step_lamps(lamps); assert(lamps.head && lamps.brake);
    step_lamps(lamps); assert(!lamps.head && lamps.brake);
    step_lamps(lamps); assert(!lamps.head && !lamps.brake);

    Engine engine;
    engine.advance(false);
    assert(!engine.runs());
    for (int i = 0; i < 240; ++i) { engine.advance(true); assert(engine.rpm() <= Engine::limit && engine.volume() >= 0 && engine.volume() <= 1); }
    assert(engine.rpm() > 6000);
    int until_quiet = 0;
    while (engine.runs()) { engine.advance(false); assert(++until_quiet < 1200); }
}

static void test_speed() {
    int left = 10;
    const auto moving = [&] { return left > 0; };
    const auto update = [&] { --left; };
    assert(hurry(Speed::Original, moving, update) == 0 && left == 10);
    assert(hurry(Speed::Fast, moving, update) == 1 && left == 9);
    assert(hurry(Speed::Instant, moving, update) == 9 && left == 0 && hurry(Speed::Instant, moving, update) == 0);
    assert(hurry(Speed::Instant, [] { return true; }, [] {}) == most_updates); // a page that never rests
    assert(normalize({Speed(9), true}) == (Choices{Speed::Original, true}));
}

static void test_hub() {
    using namespace hub;
    int seen = 0;
    for (int venue = -1; venue <= venues; ++venue)
        for (int layout = -1; layout < 4; ++layout)
            for (const bool reversed : {false, true}) {
                const Course way{venue, layout, reversed};
                const auto n = number(way);
                assert(n.has_value() == (venue >= 0 && venue < venues && layout >= 0 && layout < layouts(venue)));
                if (!n) continue;
                assert(course(*n) == way);
                ++seen;
            }
    assert(seen == courses && !course(0) && !course(59) && number({1, 0, false}) == 1); // the ROM's first course is in Hawaii
    constexpr uint64_t all = (uint64_t{1} << cars) - 1;
    int cases = 0;
    for (int n = 1; n <= courses; ++n)
        for (int car = 0; car < cars; ++car)
            for (const auto mode : modes) {
                const Choice choice{*course(n), car, mode};
                const auto race = request(choice, all);
                assert(race && race->track == n && race->car == car && race->mode == mode && race->gearbox == warp::Gearbox::Usual);
                assert(check(choice, all & ~(uint64_t{1} << car)) == Problem::Locked && !request(choice, 0));
                ++cases;
            }
    assert(cases == 58 * 35 * 3);
    Choice choice{{0, 0, false}, 0, warp::Mode::Arcade};
    for (const int car : {-1, 35, 1000}) { auto c = choice; c.car = car; assert(check(c, ~uint64_t{}) == Problem::Car); }
    for (const Course place : {Course{9, 2, false}, Course{10, 0, false}, Course{-1, 0, false}}) { auto c = choice; c.course = place; assert(check(c, all) == Problem::Course); }
    for (const auto mode : {warp::Mode::Versus, warp::Mode(99)}) { auto c = choice; c.mode = mode; assert(check(c, all) == Problem::Mode); }
    for (const int laps : {-1, 21}) { auto c = choice; c.laps = laps; assert(check(c, all) == Problem::Laps); }
    choice.gearbox = warp::Gearbox::Manual;
    choice.laps = 5;
    assert(request(choice, all)->gearbox == warp::Gearbox::Manual && request(choice, all)->laps == 5);
    assert(!open_cars());
    publish_open_cars(3);
    assert(open_cars() == 3u);
    assert(line({}, 1).points.empty() && line(std::vector<uint8_t>(1 << 20), 1).points.empty());
}
int main() {
    test_names();
    test_view();
    test_speed();
    test_hub();
}
