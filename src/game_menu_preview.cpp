#include "game_car.h"
#include "game_screen.h"
#include "game_track.h"
#include "race_timebase.h"

extern "C" {
void menu_car_preview_camera(uint8_t*, recomp_context*); // out: the camera the menus' picture uses
void aimed_camera_set_target_height(uint8_t*, recomp_context*); // camera, height: how far above the target's position it looks
void aimed_camera_set_target(uint8_t*, recomp_context*); // camera, matrix: what it looks at
void chase_camera_turn(uint8_t*, recomp_context*); // camera, angle: turn its view round the target
void chase_camera_set_offset(uint8_t*, recomp_context*); // camera, x, y, z: move the view along its own axes
void chase_camera_set_distance(uint8_t*, recomp_context*); // camera, distance
void chase_camera_set_height(uint8_t*, recomp_context*); // camera, height
void rotation_facing_direction(uint8_t*, recomp_context*); // out matrix, up, direction: rotation that faces it
void driving_line_place_at(uint8_t*, recomp_context*); // out place, line, segment, 0 to 1: place on the driving line
void driving_line_move_along(uint8_t*, recomp_context*); // place, metres: move it along the driving line
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void vec3_copy(uint8_t*, recomp_context*); // out, source: copy a vector
void vec3_dot(uint8_t*, recomp_context*); // a, b: dot product in f0
void car_change_paint(uint8_t*, recomp_context*); // car, paint: repaint its loaded model
void career_car_model(uint8_t*, recomp_context*); // car: its model
void car_preview_load(uint8_t*, recomp_context*); // preview: load the wanted car into its slot
void car_preview_request_car(uint8_t*, recomp_context*); // preview, car, again: ask for a load
void car_preview_start_move(uint8_t*, recomp_context*); // preview: start a move to the next or previous slot
void career_driver_is_employed(uint8_t*, recomp_context*); // career: a driver is signed
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_cosf(uint8_t*, recomp_context*); // radians: cosine
}

// The car behind the menus. Three car slots drive along the track 20 m apart,
// and the camera looks at one of them or, on pages without a car, at the empty
// road between two. A new car is loaded into the next slot, forwards or
// backwards, and the camera moves on to it. The slots form a ring: the row
// jumps by its own length, 60 m, when the camera goes past its end. Runtime-
// owned guest RDRAM at menu + 0x100; game thread; a0 is the preview.
namespace {
using namespace wdc::screen;
using wdc::guest::load_float, wdc::guest::store_float;

constexpr int slots = 3;
constexpr float spacing = 20.0f;             // metres

struct Preview {
    // Places on the driving line, src/game_driving_line.cpp.
    static constexpr int place_bytes = 0x4C, place_position = 0x30;
    static constexpr int places = 0x00;      // one for each slot; the first leads the row
    static constexpr int target = 0xE4;      // where the camera looks
    static constexpr int camera = 0x130;     // u32
    static constexpr int angle = 0x134;      // float32 radians, only while it comes or goes
    static constexpr int shown_seconds = 0x138; // float32, counted; nothing here reads it
    static constexpr int distance = 0x13C, height = 0x140; // float32 metres
    static constexpr int sway = 0x144;       // float32 radians, while a car is shown
    static constexpr int progress = 0x148;   // float32, 0 to 1: from the slot before to `slot`
    static constexpr int slot = 0x14C;       // s32
    static constexpr int frames = 0x154;     // s32
    static constexpr int phase = 0x158;      // s32 Phase
    static constexpr int unknown_160 = 0x160; // s32[3], set to -1; purpose unknown
    static constexpr int steps = 0x16C;      // s32, of a change
    static constexpr int unknown_170 = 0x170; // s32, cleared; purpose unknown
    static constexpr int car = 0x174;        // u32: career record of the car shown
    static constexpr int waiting = 0x178, directions = 0x1A8, capacity = 12; // u32 cars and s32 `forwards`
    static constexpr int waiting_count = 0x1D8; // s32; the first is the one being shown
    static constexpr int forwards = 0x1DC;   // s32
    static constexpr int load = 0x1E0;       // u8: `car` still has to be loaded
    static constexpr int bytes = 0x1E4;
};
enum Phase : int32_t { Arrive = 0, Change = 1, Depart = 2, Showing = 3, Away = 4 };

// The camera's two views: along the row, and from the front side of the car.
constexpr float away_angle = 1.55f, away_height = 2.0f, away_distance = 4.0f;
constexpr float car_angle = 2.2f, car_height = 1.9f, car_distance = 4.5f;
constexpr int travel_frames = 60;
constexpr float height_step = (away_height - car_height) / travel_frames;
constexpr float distance_step = (car_distance - away_distance) / travel_frames;
constexpr float angle_step = 0.65f / travel_frames;
constexpr float halfway = 0.5f, progress_step = 0.01f; // `progress` of the empty road
constexpr float first_sway = 0.785f, sway_height = 0.6f, sway_speed = 0.25f;
constexpr float target_height = 0.8f, view_up = 1.8f;

constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds);  // float32
constexpr gpr may_load = address(0x80099968);        // u8, every other call
constexpr uint32_t change_steps = 0x800998F0;        // float32[30], each for two frames, slower and slower
constexpr int change_step_count = 30, longest_change = 60;
constexpr gpr overflow_warning = address(0x8009F8F0); // "WARNING!!!!!! TOGGLE MAX EXCEEDED AT %d\n"

// Fields of a loaded car, see src/game_car_motion.cpp.
constexpr int body = 0x14, body_up = 0x34, body_position = 0x44, old_body_left = 0x64, front_steer = 0x37C;
constexpr float steer_scale = 16.0f;

struct Showroom {
    uint8_t* rdram;
    const Frame& frame;
    gpr preview;

    int32_t get(int field) const { return MEM_W(field, preview); }
    void set(int field, int32_t value) const { MEM_W(field, preview) = value; }
    float real(int field) const { return load_float(rdram, preview, field); }
    void real(int field, float value) const { store_float(rdram, preview, field, value); }
    gpr camera() const { return MEM_W(Preview::camera, preview); }
    void turn(float angle) const { frame.call(chase_camera_turn, camera(), angle); }
    int32_t model(gpr car) const { return frame.call(career_car_model, car); }
    void advance(gpr place, float metres) const { frame.call(driving_line_move_along, place, metres); }

    void start_change() const;
    void change() const;
    bool travel(bool arriving) const;
};

gpr preview_argument(recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Preview::bytes, 4);
    return ctx->r4;
}

// One frame between the two views. True at the end.
bool Showroom::travel(bool arriving) const {
    const float way = arriving ? 1.0f : -1.0f;
    set(Preview::forwards, 1);
    real(Preview::height, real(Preview::height) - way * height_step);
    real(Preview::distance, real(Preview::distance) + way * distance_step);
    frame.call(chase_camera_set_height, camera(), real(Preview::height));
    frame.call(chase_camera_set_distance, camera(), real(Preview::distance));
    const float end = arriving ? 1.0f : halfway, progress = real(Preview::progress);
    const bool going = arriving ? progress < end : progress > end;
    real(Preview::progress, going ? progress + way * progress_step : end);
    real(Preview::angle, real(Preview::angle) + way * angle_step);
    turn(real(Preview::angle));
    set(Preview::frames, get(Preview::frames) + 1);
    if (get(Preview::frames) < travel_frames) return false;
    set(Preview::frames, 0);
    real(Preview::progress, end);
    return true;
}

// One frame of a move to another slot, faster while more cars wait.
void Showroom::change() const {
    const bool hurry = get(Preview::waiting_count) >= 2;
    turn(car_angle);
    int32_t step = 0;
    if (!hurry) {
        step = get(Preview::steps) >> 1;
        wdc_require_guest_index(step, change_step_count);
        set(Preview::steps, get(Preview::steps) + 1);
    }
    real(Preview::progress, real(Preview::progress) + load_float(rdram, address(change_steps + step * 4)));
    if (get(Preview::steps) < longest_change && !(real(Preview::progress) >= 1.0f)) return;

    const int32_t left = get(Preview::waiting_count) - 1;
    set(Preview::waiting_count, left);
    if (left == 0) {
        real(Preview::progress, 1.0f);
        set(Preview::phase, Showing);
    } else {
        set(Preview::phase, Change);
        real(Preview::progress, 0.0f);
        for (int32_t i = 0; i < left; ++i) {
            wdc_require_guest_index(i + 1, Preview::capacity);
            const gpr entry = ADD32(preview, i * 4);
            const int32_t car = MEM_W(Preview::waiting + 4, entry);
            if (car != 0) MEM_W(Preview::waiting, entry) = car;
            MEM_W(Preview::directions, entry) = MEM_W(Preview::directions + 4, entry);
        }
        frame.call(car_preview_request_car, preview, get(Preview::waiting), 0);
        set(Preview::forwards, get(Preview::directions));
        frame.call(car_preview_start_move, preview);
    }
    set(Preview::steps, 0);
}
}

// car_preview_reset(preview): starts away from the cars, 7 m past the start of
// the driving line.
extern "C" void car_preview_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx);
    const Frame frame(rdram, ctx, 0x20);
    const Showroom show{rdram, frame, preview};
    frame.call(menu_car_preview_camera, ADD32(preview, Preview::camera));
    show.set(Preview::phase, Away);
    show.real(Preview::angle, away_angle);
    show.real(Preview::height, away_height);
    show.real(Preview::shown_seconds, 0.0f);
    show.real(Preview::distance, away_distance);
    const gpr road = MEM_W(wdc::track::road + wdc::track::road_first, MEM_W(wdc::track::data, wdc::track::state));
    frame.call(driving_line_place_at, preview, road, 0, 0.0f);
    show.advance(preview, 7.0f);
    frame.call(aimed_camera_set_target, show.camera(), ADD32(preview, Preview::target));
    frame.call(chase_camera_set_offset, show.camera(), 0.0f, view_up, 0);
    for (int i = 0; i < slots; ++i) show.set(Preview::unknown_160 + i * 4, -1);
    show.set(Preview::frames, 0);
    show.set(Preview::slot, 0);
    show.set(Preview::steps, 0);
    show.set(Preview::unknown_170, 0);
    show.set(Preview::forwards, 1);
    show.set(Preview::waiting_count, 0);
    MEM_B(Preview::load, preview) = 0;
    show.real(Preview::progress, halfway);
    show.real(Preview::sway, 1.0f);
}

// car_preview_move_camera(preview): one frame of the camera, and on every other one
// the load of a wanted car. While a car is shown the camera rises and sinks.
extern "C" void car_preview_move_camera(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx);
    const Frame frame(rdram, ctx, 0x20);
    const Showroom show{rdram, frame, preview};
    frame.call(aimed_camera_set_target_height, show.camera(), target_height);
    MEM_B(0, may_load) = MEM_BU(0, may_load) == 0;
    if (MEM_BU(Preview::load, preview) != 0 && show.get(Preview::car) != 0 && MEM_BU(0, may_load) != 0)
        frame.call(car_preview_load, preview);
    switch (show.get(Preview::phase)) {
    case Away:
        show.turn(away_angle);
        frame.call(chase_camera_set_height, show.camera(), show.real(Preview::height));
        frame.call(chase_camera_set_distance, show.camera(), show.real(Preview::distance));
        show.set(Preview::unknown_170, 0);
        show.real(Preview::progress, halfway);
        break;
    case Showing: {
        const float wave = frame.call_float(sdk_cosf, show.real(Preview::sway) * 2.0f);
        frame.call(chase_camera_set_height, show.camera(), wave * sway_height + car_height);
        show.real(Preview::sway, show.real(Preview::sway) + load_float(rdram, sample_seconds) * sway_speed);
        show.turn(car_angle);
        show.real(Preview::shown_seconds, show.real(Preview::shown_seconds) + load_float(rdram, sample_seconds));
        break;
    }
    case Arrive:
        if (!show.travel(true)) break;
        show.real(Preview::distance, car_distance);
        show.real(Preview::height, car_height);
        show.real(Preview::angle, car_angle);
        show.set(Preview::phase, Showing);
        show.real(Preview::sway, first_sway);
        frame.call(chase_camera_set_offset, show.camera(), 0.0f, view_up, 0);
        frame.call(chase_camera_set_distance, show.camera(), car_distance);
        show.turn(car_angle);
        break;
    case Change: show.change(); break;
    case Depart:
        if (!show.travel(false)) break;
        show.set(Preview::phase, Away);
        show.set(Preview::waiting_count, 0);
        show.real(Preview::angle, away_angle);
        show.real(Preview::distance, away_distance);
        show.real(Preview::height, away_height);
        break;
    }
}

// car_preview_place_cars(preview): drives the row on by a quarter of a metre, except
// on the page of a finished event, and puts the camera's target and the three
// cars in place. The front wheels steer by how far each car turned.
extern "C" void car_preview_place_cars(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx);
    const Frame frame(rdram, ctx, 0x38);
    const Showroom show{rdram, frame, preview};
    if (int32_t(MEM_W(0, current_page)) != EventWon) show.advance(preview, 0.25f);
    const gpr second = ADD32(preview, Preview::place_bytes), third = ADD32(second, Preview::place_bytes);
    const gpr target = ADD32(preview, Preview::target);
    for (const gpr place : {second, third, target}) frame.call(memory_copy, place, preview, Preview::place_bytes);

    // From the first place, by the slot the camera is at or goes to. -0 keeps
    // the sign of a zero when it is added.
    struct Row { float second, third, from_behind, from_ahead; };
    static constexpr Row rows[slots] = {
        {spacing, -spacing, -spacing, spacing},
        {spacing, 2 * spacing, -0.0f, 2 * spacing},
        {-2 * spacing, -spacing, -2 * spacing, -0.0f},
    };
    const int32_t slot = show.get(Preview::slot);
    wdc_require_guest_index(slot, slots);
    const Row& row = rows[slot];
    show.advance(second, row.second);
    show.advance(third, row.third);
    const bool forwards = show.get(Preview::forwards) != 0;
    const float gone = show.real(Preview::progress) * (forwards ? spacing : -spacing);
    show.advance(target, gone + (forwards ? row.from_behind : row.from_ahead));

    for (int i = 0; i < slots; ++i) {
        const gpr car = wdc::car::object(i), place = ADD32(preview, i * Preview::place_bytes);
        frame.call(rotation_facing_direction, ADD32(car, body), ADD32(car, body_up), place);
        frame.call(vec3_copy, ADD32(car, body_position), ADD32(place, Preview::place_position));
        const float turned = frame.call_float(vec3_dot, ADD32(car, old_body_left), ADD32(car, body));
        store_float(rdram, car, front_steer, turned * steer_scale);
    }
}

// car_preview_show_another(preview, car, forwards, again): shows another car, after the
// ones already on their way. Nothing happens when the same model is shown,
// unless `again`. Two cars can wait behind the one the camera moves to, and a
// further one replaces the last. Asking for a model that waits already drops
// the cars after it. In a full list that takes the last car itself out too.
extern "C" void car_preview_show_another(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx), car = ctx->r5;
    const int32_t forwards = ctx->r6;
    const int32_t again = ctx->r7 & 0xFF;
    const Frame frame(rdram, ctx, 0x30);
    const Showroom show{rdram, frame, preview};
    const auto count = [&] { return show.get(Preview::waiting_count); };
    if (const gpr shown = show.get(Preview::car); shown != 0) {
        const int32_t model = show.model(shown);
        if (show.model(car) == model && again == 0) return;
    }
    bool waits = false;
    for (int32_t i = 1; i < count(); ++i) {
        wdc_require_guest_index(i, Preview::capacity);
        const int32_t model = show.model(show.get(Preview::waiting + i * 4));
        if (show.model(car) != model) continue;
        show.set(Preview::waiting_count, i + 1);
        waits = true;
    }
    if (count() >= 3) show.set(Preview::waiting_count, count() - 1);
    if (!waits) {
        const int32_t last = count();
        wdc_require_guest_index(last, Preview::capacity);
        show.set(Preview::directions + last * 4, forwards);
        show.set(Preview::waiting + last * 4, int32_t(car));
        show.set(Preview::waiting_count, last + 1);
    }
    if (count() >= Preview::capacity) frame.call(sdk_rmonPrintf_empty, overflow_warning, count());
    if (show.get(Preview::phase) == Change) return;
    frame.call(car_preview_request_car, preview, car, again);
    show.set(Preview::forwards, forwards);
    frame.call(car_preview_start_move, preview);
}

// car_preview_phase(preview): its phase, see `Phase`.
extern "C" void car_preview_phase(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Preview::phase, preview_argument(ctx));
}

// car_preview_camera_is_moving(preview): whether its camera is on the way somewhere.
extern "C" void car_preview_camera_is_moving(uint8_t* rdram, recomp_context* ctx) {
    const int32_t phase = MEM_W(Preview::phase, preview_argument(ctx));
    ctx->r2 = phase != Showing && phase != Away;
}

// car_preview_repaint(preview, paint): repaints the car in the camera's slot.
extern "C" void car_preview_repaint(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx), paint = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_change_paint, wdc::car::object(MEM_W(Preview::slot, preview)), paint);
}

// car_preview_request_car(preview, car, again): asks for a car in the camera's slot. The
// same model is not loaded twice, unless `again`. While another car still has
// to be loaded, the call does nothing.
extern "C" void car_preview_request_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx), car = ctx->r5;
    const bool again = (ctx->r6 & 0xFF) != 0;
    const Frame frame(rdram, ctx, 0x20);
    const Showroom show{rdram, frame, preview};
    if (const gpr shown = show.get(Preview::car); shown != 0) {
        const int32_t model = show.model(shown);
        if (show.model(car) == model && !again) return;
    }
    if (MEM_BU(Preview::load, preview) != 0) return;
    MEM_B(Preview::load, preview) = 1;
    show.set(Preview::car, int32_t(car));
}

// car_preview_move_on_to_car(preview, car): moves forwards to a car, if its model is another.
extern "C" void car_preview_move_on_to_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = ctx->r4, car = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_preview_show_another, preview, car, 1, 0);
}

// car_preview_show_or_leave_for_page(preview, page): sends the camera to the car or away from it,
// as the page needs. Other pages leave it where it is. The career's hub shows
// the driver's own car, if there is one.
extern "C" void car_preview_show_or_leave_for_page(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    bool shows_car = false;
    switch (int32_t(ctx->r5)) {
    case CareerHub: shows_car = frame.call(career_driver_is_employed, career) != 0; break;
    case FirstVersusCar: case SecondVersusCar: case QuickRace: case CarOffer: case TeamCars: case EventWon:
    case QuickCar: case AttackPage: case ArcadePage: case ArcadeCar:
        shows_car = true;
        break;
    case MainPage: case VersusTrack: case TeamList: case EventList: case SaveGame: case AttackTrack:
    case GhostList: case LoadGhost: case SaveGhost: case ArcadeTrack: case SaveReplay: case PracticeTrack: case TeamMessage:
        break;
    default: return;
    }
    const int32_t phase = MEM_W(Preview::phase, preview);
    if (shows_car && phase == Away) MEM_W(Preview::phase, preview) = Arrive;
    if (!shows_car && phase == Showing) MEM_W(Preview::phase, preview) = Depart;
}

// car_preview_start_move(preview): starts the camera's move to the next or previous slot.
extern "C" void car_preview_start_move(uint8_t* rdram, recomp_context* ctx) {
    const gpr preview = preview_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    const Showroom show{rdram, frame, preview};
    const bool forwards = show.get(Preview::forwards) != 0;
    show.set(Preview::phase, Change);
    if (show.get(Preview::slot) == (forwards ? 1 : 2)) show.advance(preview, (forwards ? slots : -slots) * spacing);
    show.set(Preview::slot, int32_t(uint32_t(show.get(Preview::slot)) + (forwards ? 1 : 2)) % slots);
    show.real(Preview::progress, 0.0f);
}
