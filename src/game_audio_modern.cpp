#include "game_audio_modern.h"
#include "audio.h"
#include "audio_mixer_modern.h"
#include "audio_packs.h"
#include "audio_space.h"
#include "car_dynamics.h"
#include "game_audio.h"
#include "game_audio_hooks.h"
#include "game_career_records.h"
#include "game_sound_requests.h"
#include "guest_memory.h"
#include "log.h"
#include "race_timebase.h"
#include "librecomp/game.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <map>
#include <mutex>
#include <unordered_set>

// The hooks run on the game thread and read fixed USA addresses there. The SDL
// thread only renders, under the same lock, and never sees guest memory.
namespace wdc::audio::modern {
namespace {
using guest::address, guest::load_float;
using layout::Camera, layout::Car, layout::Matrix, layout::Scene;
using sound::CarSource, sound::CourseSource, sound::Request;
using Key = Mixer::Key;

constexpr double guest_rate = 22000;
constexpr int voices = 10, music_voices = 6, first_sample_of_effects = 0x3C;
constexpr float full_volume = 1.0f / 0x4000;        // of a request
constexpr float guest_gain = 1.0f / 65536;          // of a mixer voice's s16 volume: BOSS halves it (measured)
constexpr int recorded_pitch = 0x10000;             // of a mixer voice; a request's is twice that
constexpr float crossfade = 0.8f;                   // seconds, between two songs of a pack
constexpr float song_gain = 0.3f;                   // finished records are far louder than the ROM's music
constexpr int gear_up = 0x50, gear_down = 0x51, first_gear = 0x52, first_engine = 0x53;

// What a key stands for, in its highest bits.
enum Kind : uint64_t { Channel = 1, Song, Looping, Once };
constexpr Key key(Kind kind, uint64_t rest) { return uint64_t(kind) << 60 | rest; }
constexpr bool is(Key key, Kind kind) { return key >> 60 == uint64_t(kind); }

// A sound that plays once moves on with its car.
struct OneShot {
    Key key;
    int32_t car = 0;                // 0: everywhere the same
    Point3 place{};                 // of a course sound
    bool course = false;
    int32_t scene = 0;
    float volume = 0, speed = 1, echo = 0;
};
struct State {
    std::mutex mutex;
    Mixer mixer;
    bool on = false;
    std::vector<float> mixed;
    double owed = 0;                // part of a frame
    std::chrono::steady_clock::time_point last_step{};
    bool playing = false;           // steps come in
    std::array<bool, voices> active{};
    std::map<std::tuple<uint32_t, uint32_t, bool, uint64_t>, Sound> sounds; // from the cartridge: address, samples, loops, tables
    bool fresh = false;             // requests that no voice follows yet
    std::vector<OneShot> once;
    uint64_t next = 0;
    std::map<int32_t, float> loads; // engine load by car
    int song = -1;                  // that the pack plays, or -1
    bool song_wanted = false;       // it is to start when it is loaded
    Key song_key = 0;
} state;

Point3 point(uint8_t* rdram, gpr at) { // three big-endian floats, in metres
    constexpr ptrdiff_t x = 0, y = 4, z = 8;
    return {load_float(rdram, at, x), load_float(rdram, at, y), load_float(rdram, at, z)};
}
Point3 minus(const Point3& a, const Point3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }

// The sample of a guest Sample record (u32 cartridge address, s32 samples, 0x80
// bytes of tables), decoded once. Null if it lies outside the cartridge.
Sound cartridge_sound(uint8_t* rdram, gpr sample, bool loops) {
    wdc_require_guest_range(sample, Sample::bytes, 4);
    const uint32_t at = MEM_W(Sample::rom, sample) & 0x0FFFFFFF, length = MEM_W(Sample::length, sample);
    std::array<uint8_t, coding_table_bytes> table;
    uint64_t hash = 0xCBF29CE484222325;
    for (size_t i = 0; i < table.size(); ++i) hash = (hash ^ (table[i] = MEM_BU(ptrdiff_t(i), sample))) * 0x100000001B3;
    const auto [found, added] = state.sounds.try_emplace({at, length, loops, hash});
    if (!added) return found->second;
    const auto rom = recomp::get_rom();
    constexpr uint32_t longest = 1u << 22;
    const size_t coded = (size_t(length) + coded_frame_samples - 1) / coded_frame_samples * coded_frame_bytes;
    if (length == 0 || length > longest || at >= rom.size() || coded > rom.size() - at) return {};
    const auto samples = decode(rom.subspan(at, coded), table, length);
    return found->second = std::make_shared<const Clip>(oversampled(samples, guest_rate, loops));
}
Sound effect(uint8_t* rdram, int number, bool loops) {
    if (number < 0 || number > 0xFF) return {};
    return cartridge_sound(rdram, address(globals::music_samples.address + uint32_t(number) * uint32_t(Sample::bytes)), loops);
}
// A race's voice has this mixer channel now; the requests play it here.
int positional_sound(uint8_t* rdram, int channel) {
    if (globals::positional_sounds_on(rdram) == 0) return -1;
    for (int i = 0; i < std::min<int>(globals::sound_voice_count(rdram), sound::max_voices); ++i) {
        const gpr voice = sound::voice(i);
        if (MEM_BU(sound::Voice::channel, voice) == channel && MEM_BU(sound::Voice::priority, voice) != sound::free_voice)
            return MEM_HU(sound::Voice::sound, voice);
    }
    return -1;
}
bool is_music(uint8_t* rdram, int channel) {
    return channel < music_voices && globals::sound_voice_count(rdram) != sound::max_voices;
}
// Full volume at the game's effects volume, as the ROM scales it for the same mixer.
float effects_level(uint8_t* rdram) { return float(globals::effects_volume(rdram)) * 0x4000 / 32 * guest_gain; }

// The frames for some of the guest's time. A game that runs ahead or behind
// gets a little less or more of them: the tempo gives way, never the pitch.
size_t frames_for(int32_t samples) {
    constexpr double wanted = mixer_rate * 0.08, most_hurry = 0.25, most_delay = 0.05;
    const double ahead = (double(frames_remaining()) - wanted) / wanted;
    const double exact = samples * (mixer_rate / guest_rate) * (1 - std::clamp(ahead * 0.1, -most_delay, most_hurry)) + state.owed;
    const auto whole = size_t(std::max(exact, 0.0));
    state.owed = exact - double(whole);
    return whole;
}
void render(size_t frames) {
    static const bool reports = std::getenv("WDC_AUDIO_STATS") != nullptr;
    static size_t reported = 0, next = 8;
    for (; reports && state.mixer.voices() >= next; next += 8) wdc::log(wdc::LogLevel::Info, "[wdc] modern mix reached %zu voices\n", next);
    if (reports && state.mixer.dropped() > reported) wdc::log(wdc::LogLevel::Info, "[wdc] modern mix dropped %zu sounds\n", reported = state.mixer.dropped());
    state.mixed.resize(frames * 2);
    state.mixer.render(state.mixed.data(), frames);
    queue_mixed(state.mixed.data(), frames);
}

void end_song(float fade) {
    if (state.song_key) state.mixer.stop(state.song_key, fade);
    state.song_key = 0;
    state.song = -1;
    state.song_wanted = false;
}

void follow_song(uint8_t* rdram) {
    if (state.song < 0) return;
    const bool heard = globals::music_enabled(rdram) != 0;
    const float level = heard ? float(globals::music_volume(rdram)) / 64.0f * song_gain : 0.0f;
    if (state.song_wanted) {
        if (!audio_packs::replaces(state.song)) return end_song(0); // its file is broken or the pack is gone: the ROM's music plays
        if (auto sound = audio_packs::music(state.song)) {
            state.song_wanted = false;
            state.song_key = key(Song, ++state.next);
            state.mixer.play(state.song_key, std::move(sound), {Bus::Music, true, 0, 0.05f}, {level, level});
            wdc::log(wdc::LogLevel::Info, "[wdc:audio-pack] playing song %d\n", state.song);
        }
    } else if (state.song_key && !state.mixer.playing(state.song_key)) {
        state.song_wanted = true;
    }
    state.mixer.set(state.song_key, {level, level});
}

// The guest's own mixer voices: its music, and the sounds of menus.
void follow_channels(uint8_t* rdram) {
    for (int i = 0; i < voices; ++i) {
        const gpr voice = address(globals::voice_halves.address + uint32_t(i) * Voice::bytes);
        const Key own = key(Channel, uint64_t(i));
        const uint32_t pitch = MEM_W(Voice::pitch, voice);
        const bool music = is_music(rdram, i);
        if (pitch == 0 || (music && state.song >= 0) || (!music && positional_sound(rdram, i) >= 0)) {
            if (std::exchange(state.active[size_t(i)], false)) state.mixer.stop(own);
            continue;
        }
        const Level level{float(MEM_H(Voice::left, voice)) * guest_gain, float(MEM_H(Voice::right, voice)) * guest_gain, float(pitch) / recorded_pitch};
        if (MEM_H(Voice::restart, voice) != 0 || !state.active[size_t(i)]) {
            state.active[size_t(i)] = true;
            const bool loops = MEM_W(Voice::loops, voice) & 1;
            const double first = double(uint32_t(MEM_W(Voice::position, voice)));
            state.mixer.play(own, cartridge_sound(rdram, MEM_W(Voice::sample, voice), loops),
                {music ? Bus::Music : Bus::Effects, loops, first / guest_rate}, level);
        } else {
            state.mixer.set(own, level);
        }
    }
}

// Game thread, before each of the guest's mixing steps.
void step(uint8_t* rdram, int32_t samples) {
    const auto all = chosen();
    std::lock_guard lock(state.mutex);
    if (!state.on || samples <= 0) return;
    state.mixer.configure(all);
    follow_song(rdram);
    follow_channels(rdram);
    state.last_step = std::chrono::steady_clock::now();
    state.playing = true;
    render(frames_for(samples));
}

Listener listener_of(uint8_t* rdram, gpr scene) {
    wdc_require_guest_range(scene, Scene::car + 4, 4);
    const gpr camera = MEM_W(Scene::active_camera, scene);
    wdc_require_guest_range(camera, Camera::cut + 4, 4);
    Listener listener;
    listener.position = point(rdram, ADD32(camera, Camera::position));
    listener.moved = minus(listener.position, point(rdram, ADD32(camera, Camera::old_position)));
    listener.left = point(rdram, ADD32(camera, Matrix::left));
    listener.cut = MEM_W(Camera::cut, camera) != 0;
    listener.in_car = sound::drivers_view(rdram, scene);
    listener.stereo = globals::sound_stereo(rdram) != 0;
    return listener;
}
Source car_place(uint8_t* rdram, gpr car, gpr scene, const Listener& listener) {
    wdc_require_guest_range(car, Car::bytes, 4);
    Source source;
    source.own = int32_t(car) == int32_t(MEM_W(Scene::car, scene));
    if (source.own && listener.in_car) { // the viewer sits in it
        source.position = listener.position;
        source.moved = listener.moved;
    } else {
        source.position = point(rdram, ADD32(car, Car::position));
        source.moved = minus(source.position, point(rdram, ADD32(car, Car::old_position)));
    }
    return source;
}
Level level_of(const Heard& heard, float speed, float echo, float effects) {
    return {heard.left * effects, heard.right * effects, speed * heard.doppler, echo};
}

// How hard a car's engine pulls, 0 to 1, from the torque at its wheels.
float engine_load(uint8_t* rdram, gpr car) {
    float torque = 0;
    for (int wheel = 0; wheel < 4; ++wheel) torque += load_float(rdram, ADD32(car, Car::physics), dynamics::drive_torque + wheel * 4);
    float& load = state.loads[int32_t(car)];
    load += ((torque > 1.0f ? 1.0f : 0.0f) - load) * 0.35f; // a tenth of a second
    return load;
}
const audio_packs::Engine* pack_engine(uint8_t* rdram, const audio_packs::Engines& engines, gpr car) {
    if (!engines || car == 0) return nullptr;
    using career::CarModel;
    const uint32_t record = MEM_W(Car::record, car), model = (record - CarModel::table) / CarModel::bytes;
    if (record < CarModel::table || model >= CarModel::count) return nullptr;
    constexpr int gt2_teams = 7;
    return audio_packs::engine_for(*engines, int(model), MEM_W(CarModel::team, address(record)) < gt2_teams);
}

struct Followed {
    std::unordered_set<Key> claimed;
    void operator()(Key own, const Sound& sound, Bus bus, const Level& level) {
        if (!claimed.insert(own).second) return;
        if (state.mixer.playing(own)) state.mixer.set(own, level);
        else if (level.left + level.right > 0.0005f) state.mixer.play(own, sound, {bus, true, 0, 0.03f}, level);
    }
};

// A car's engine from a pack: its loops, exhaust and turbo.
void play_engine(Followed& follow, const audio_packs::Engine& engine, Key own, float rpm, float load, bool inside, const Heard& heard, float effects) {
    const auto layer = [&](const std::vector<audio_packs::Band>& bands, int first, float gain) {
        for (const auto& part : audio_packs::blend(bands, rpm, load)) {
            auto level = level_of(heard, part.speed, 0.7f, effects * gain * part.gain * engine.volume);
            follow(own | uint64_t(first + int(part.band)) << 40, bands[part.band].sound, Bus::Engine, level);
        }
    };
    const float idle = std::clamp((rpm - 790.0f) / 400.0f, 0.25f, 1.0f);
    layer(engine.loops, 1, idle);
    layer(engine.exhaust, 33, idle * (inside ? 0.35f : 1.0f));
    if (engine.turbo) {
        const float spin = std::clamp(rpm / engine.turbo->rpm, 0.0f, 2.0f);
        follow(own | uint64_t(65) << 40, engine.turbo->sound, Bus::Engine,
            level_of(heard, std::max(spin, 0.3f), 0.5f, effects * engine.volume * load * std::min(spin * spin, 1.0f)));
    }
}

// Game thread, once a sample after its drawing: every request gets a voice of its own.
void positions_ready(uint8_t* rdram) {
    std::lock_guard lock(state.mutex);
    if (!state.on) return;
    constexpr float let_go = 0.03f;
    if (globals::positional_sounds_on(rdram) == 0 || globals::replay_held(rdram) != 0 || globals::race_held(rdram) != 0) {
        state.mixer.stop_if([](Key own) { return is(own, Looping) || is(own, Once); }, let_go);
        state.mixer.set_room({});
        state.once.clear();
        state.fresh = false;
        return;
    }
    const float effects = effects_level(rdram), seconds = load_float(rdram, address(timebase::sample_seconds));
    const auto engines = audio_packs::engines();

    // The echo of the first view's car's surroundings. The ROM has an echoing
    // engine sound for each of these three instead; nothing names them.
    Room room;
    if (const gpr car = MEM_W(Scene::car, address(globals::scenes.address)); car != 0) {
        wdc_require_guest_range(car, Car::bytes, 4);
        constexpr int echo_kind = 0xB;
        if (const gpr kind = MEM_W(Car::surroundings, car); kind != 0) switch (MEM_BU(echo_kind, kind)) {
            case 13: room = {2.2f, 0.45f}; break;
            case 19: room = {1.5f, 0.4f}; break;
            case 22: room = {0.9f, 0.35f}; break;
        }
    }
    state.mixer.set_room(room);

    if (std::exchange(state.fresh, false)) {
        Followed follow;
        gpr request = globals::sound_active_requests(rdram);
        for (int i = 0; request != 0 && i < sound::max_requests; ++i, request = MEM_W(Request::next, request)) {
            wdc_require_guest_range(request, Request::bytes, 4);
            const int kind = MEM_HU(Request::kind, request);
            const gpr source = MEM_W(Request::source, request), scene = MEM_W(Request::scene, request);
            const uint64_t view = ((uint32_t(scene) - globals::scenes.address) / uint32_t(Scene::bytes)) & 0xF;
            const auto listener = listener_of(rdram, scene);
            // Source, sound and view; the layers of an engine go in between.
            const auto looping = [&](int number) { return key(Looping, view << 48 | uint64_t(uint8_t(number)) << 32 | uint32_t(source)); };
            const auto once = [&](OneShot shot, const Sound& played, Bus bus, const Level& level) {
                shot.key = key(Once, ++state.next);
                shot.scene = int32_t(scene);
                state.mixer.play(shot.key, played, {bus}, level);
                state.once.push_back(shot);
            };
            if (kind == sound::CourseSound) {
                wdc_require_guest_range(source, CourseSource::bytes, 4);
                const int number = MEM_BU(CourseSource::sound, source);
                Source place;
                place.position = point(rdram, ADD32(source, CourseSource::position));
                place.volume = float(MEM_HU(CourseSource::volume, source)) * full_volume;
                place.range = 140;
                constexpr int constant_pitch = 0x10;
                place.shifts = !(MEM_BU(CourseSource::flags, source) & constant_pitch);
                const auto heard = hear(listener, place, seconds);
                if (!heard.audible) continue;
                constexpr float half_speed = 0.5f; // the ROM plays them at half the recorded pitch
                const auto level = level_of(heard, half_speed, 0.3f, effects);
                if (MEM_HU(CourseSource::interval, source) == 0) follow(looping(number), effect(rdram, number, true), Bus::Effects, level);
                else once({.place = place.position, .course = true, .volume = place.volume, .speed = half_speed, .echo = 0.3f}, effect(rdram, number, false), Bus::Effects, level);
                continue;
            }
            wdc_require_guest_range(source, CarSource::bytes, 4);
            const int number = MEM_H(CarSource::sound, source);
            const float volume = float(MEM_HU(CarSource::volume, source)) * full_volume;
            const float speed = float(uint32_t(MEM_W(CarSource::pitch, source))) / (2.0f * recorded_pitch);
            const Bus bus = engine_sound(number) ? Bus::Engine : Bus::Effects;
            if (kind == sound::OneShot) {
                once({.volume = volume, .speed = speed}, effect(rdram, number, false), bus, {volume * effects, volume * effects, speed});
                continue;
            }
            const gpr car = MEM_W(CarSource::car, source);
            if (kind == sound::ExtraSound) { // at the viewer
                constexpr int first_echo = 0x4D, last_echo = 0x4F;
                if (number >= first_echo && number <= last_echo) continue; // the reverb takes its place
                follow(key(Looping, view << 48 | uint64_t(uint8_t(number)) << 32), effect(rdram, number, true), bus, {volume * effects, volume * effects, speed, 0.4f});
                continue;
            }
            if (car == 0) continue;
            auto place = car_place(rdram, car, scene, listener);
            place.volume = volume;
            const auto heard = hear(listener, place, seconds);
            if (!heard.audible) continue;
            const auto* engine = pack_engine(rdram, engines, car);
            if (kind == sound::CarSound || kind == sound::OwnCarSound) {
                if (engine && number >= first_engine) {
                    const float rpm = load_float(rdram, car, Car::sound_revolutions);
                    play_engine(follow, *engine, looping(number), rpm, engine_load(rdram, car), place.own && listener.in_car, heard, effects);
                } else {
                    follow(looping(number), effect(rdram, number, true), bus, level_of(heard, speed, 0.7f, effects));
                }
            } else {
                Sound played;
                float pace = speed;
                if (engine && (number == gear_up || number == first_gear)) played = engine->shift_up_sound;
                if (engine && number == gear_down) played = engine->shift_down_sound;
                if (played) pace = 1;
                else played = effect(rdram, number, false);
                once({.car = int32_t(car), .volume = volume, .speed = pace, .echo = 0.7f}, played, bus, level_of(heard, pace, 0.7f, effects));
            }
        }
        state.mixer.stop_if([&](Key own) { return is(own, Looping) && !follow.claimed.contains(own); }, let_go);
    }
    std::erase_if(state.once, [&](const OneShot& shot) {
        if (!state.mixer.playing(shot.key)) return true;
        if (shot.car == 0 && !shot.course) {
            state.mixer.set(shot.key, {shot.volume * effects, shot.volume * effects, shot.speed, shot.echo});
            return false;
        }
        const auto listener = listener_of(rdram, shot.scene);
        Source place;
        if (shot.course) place.position = shot.place, place.range = 140;
        else place = car_place(rdram, shot.car, shot.scene, listener);
        place.volume = shot.volume;
        state.mixer.set(shot.key, level_of(hear(listener, place, seconds), shot.speed, shot.echo, effects));
        return false;
    });
}
void requests_ready(uint8_t*) {
    std::lock_guard lock(state.mutex);
    state.fresh = true;
}
void stopped(uint8_t*) {
    std::lock_guard lock(state.mutex);
    state.mixer.stop_if([](Key own) { return is(own, Looping) || is(own, Once); }, 0.05f);
    state.mixer.set_room({});
    state.once.clear();
    state.loads.clear();
    state.fresh = false;
    end_song(0.3f);
}
// A new song begins to load. The old one leaves while it does.
void song_requested(uint8_t* rdram) {
    const int song = globals::music_last_song(rdram);
    std::lock_guard lock(state.mutex);
    if (!state.on) return;
    if (song != state.song) end_song(crossfade);
    audio_packs::music(song);
}
void song_started(uint8_t* rdram) {
    const int song = globals::music_last_song(rdram);
    std::lock_guard lock(state.mutex);
    if (std::getenv("WDC_AUDIO_STATS")) wdc::log(wdc::LogLevel::Info, "[wdc] song %d starts\n", song);
    end_song(crossfade);
    if (!state.on || !audio_packs::replaces(song)) return;
    state.song = song;
    state.song_wanted = true;
}
// For the ROM's own mix; all volumes at 100 percent leave it as it was.
int16_t volume(uint8_t* rdram, int32_t voice, int16_t value) {
    const auto all = chosen();
    if (all.music == 100 && all.engines == 100 && all.effects == 100) return value;
    if (is_music(rdram, voice)) return scaled(value, Bus::Music);
    return scaled(value, engine_sound(positional_sound(rdram, voice)) ? Bus::Engine : Bus::Effects);
}
}

void install() {
    hooks::step = step;
    hooks::volume = volume;
    hooks::requests_ready = requests_ready;
    hooks::positions_ready = positions_ready;
    hooks::stopped = stopped;
    hooks::song_requested = song_requested;
    hooks::song_started = song_started;
}
void update() {
    constexpr size_t low = mixer_rate * 40 / 1000, block = mixer_rate / 100;
    const auto all = chosen();
    const bool on = all.engine == Engine::Modern;
    std::lock_guard lock(state.mutex);
    if (on != state.on) {
        state.on = on;
        use_modern_mixer(on);
        state.mixer.stop_if([](Key) { return true; });
        state.active.fill(false);
        state.once.clear();
        end_song(0);
        state.playing = false;
    }
    if (!state.on || !state.playing) return;
    state.mixer.configure(all); // the game may stand while the player moves a volume
    for (int i = 0; i < 4 && frames_remaining() < low; ++i) {
        const auto since = std::chrono::steady_clock::now() - state.last_step;
        if (since > std::chrono::seconds(1)) { // it stands: only a pack's song goes on
            state.mixer.stop_if([](Key own) { return !is(own, Song); }, 0.3f);
            state.active.fill(false);
        }
        render(block);
    }
}
}
