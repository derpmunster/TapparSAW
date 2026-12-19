// The MIDI controller in use: one choice for every plugin in the process, remembered between sessions.
#pragma once
#include <memory>
#include <mutex>
#include "../engine/Controllers.h"
#include "../engine/Synth.h"
#include "Platform.h"

namespace controls {
enum { TeachPrevious = 1000, TeachNext = 1001 }; // values of `teach` beside a control's index
enum { Automatic = 0, Off = 1, Standard = 2, Any = 3 }; // or the id of a profile. Off is from 1.4: whether knobs act is now up to each project

struct State {
    std::mutex m; int choice = Automatic, profile = -1; bool inFL = false, fromFL = false, ready = false; std::string device;
    std::vector<std::unique_ptr<engine::ControllerLayout>> kept; // never thrown away: the audio thread may still be reading one
    std::atomic<const engine::ControllerLayout*> layout{nullptr};
    std::atomic<int> jump[2] = {{-1}, {-1}}; // the control numbers of the buttons for the previous and the next preset (since 1.8), taught in the window
    std::atomic<int> lastCC{-1}, lastValue{0}, count{0}, teach{-1}, taught{-1}, unheard{-1}; // unheard: a number no control has yet, for the window to hand out
};
inline State& state() { static State s; return s; }

inline int idOf(int profile) { // from its name, so the list can grow without changing anybody's choice
    uint32_t h = 2166136261u; for (const char* s : {engine::kControllers[profile].maker, "/", engine::kControllers[profile].name}) for (; *s; ++s) h = (h ^ (uint8_t)*s) * 16777619u; return (int)(h & 0x7FFFFFFF) | 0x100; }
inline int layoutId(const State& s) { return s.profile >= 0 ? idOf(s.profile) : s.choice == Standard ? Standard : Any; }
inline std::string key(int id, int control) { char t[40]; std::snprintf(t, sizeof t, "CC %x %d", id, control); return t; }

inline void apply(State& s) { // with s.m held
    s.profile = -1; s.device.clear(); s.fromFL = false;
    s.jump[0] = platform::setting("Previous preset CC", -1); s.jump[1] = platform::setting("Next preset CC", -1);
    if (s.choice == Off) s.choice = Automatic;
    if (s.choice == Automatic) {
        const auto now = platform::midiInputs(); const auto fl = s.inFL ? platform::flMidiInputs() : std::vector<std::string>(); auto here = [&](const std::string& d) { for (auto& n : now) if (n == d) return true; return false; };
        auto take = [&](const std::vector<std::string>& from, bool connected, bool isFL) { for (auto& d : from) if (s.profile < 0 && (!connected || here(d)) && (s.profile = engine::controllerFor(d)) >= 0) { s.device = d; s.fromFL = isFL; } };
        take(fl, true, true); take(now, false, false); take(fl, false, true); // what FL Studio uses, else whatever is plugged in
    } else for (int i = 0; i < engine::kNumControllers; ++i) if (idOf(i) == s.choice) s.profile = i;
    const int id = layoutId(s); // a controller nobody knows gets the same controls, filled in as its knobs are turned
    auto l = std::make_unique<engine::ControllerLayout>(s.profile >= 0 ? engine::controllerLayout(s.profile) : id == Standard ? engine::standardLayout() : engine::anyLayout()); int i = 0;
    for (auto* v : {&l->knobs, &l->faders}) for (auto& c : *v) { const int own = platform::setting(key(id, i++).c_str(), -1); if (own >= 0 && own < 128) { c.cc[0] = own; c.cc[1] = -1; } }
    s.layout = l.get(); s.kept.push_back(std::move(l));
}
inline void refresh(bool inFL) { auto& s = state(); std::lock_guard<std::mutex> g(s.m); s.inFL |= inFL; s.choice = platform::setting("Controller", Automatic); apply(s); s.ready = true; }
inline void choose(int choice) { auto& s = state(); std::lock_guard<std::mutex> g(s.m); s.choice = choice; platform::remember("Controller", choice); apply(s); }
inline void number(int control, int cc) { auto& s = state(); std::lock_guard<std::mutex> g(s.m); platform::remember(key(layoutId(s), control).c_str(), cc); apply(s); } // -1: back to the factory number
inline void button(int which, int cc) { auto& s = state(); std::lock_guard<std::mutex> g(s.m); if (cc >= 0 && s.jump[!which] == cc) { s.jump[!which] = -1; platform::remember(which ? "Previous preset CC" : "Next preset CC", -1); } s.jump[which] = cc; platform::remember(which ? "Next preset CC" : "Previous preset CC", cc); } // which: 0 previous, 1 next; -1 takes the button away
// A control change that may come from one of those two buttons: +1 or -1 when it is a press (a button sends a value above zero going down, zero coming up), else 0.
inline int pressed(int cc, float value) { auto& s = state(); if (s.teach >= 0 || value <= 0) return 0; return cc == s.jump[1] ? 1 : cc == s.jump[0] ? -1 : 0; }
// A knob no control listens to was turned while the window shows the controller: on a controller without a profile it takes the next empty control.
inline bool learn(int cc) {
    auto& s = state(); const engine::ControllerLayout* l = s.layout; if (!l || layoutId(s) != Any || !engine::learnable(cc) || l->at(cc) >= 0) return false;
    for (int i = 0; i < (int)l->knobs.size(); ++i) if (l->knobs[i].cc[0] < 0) { number(i, cc); return true; }
    return false;
}
inline bool waiting(const State& s) { const engine::ControllerLayout* l = s.layout; if (!l || layoutId(s) != Any) return false; for (auto& c : l->knobs) if (c.cc[0] < 0) return true; return false; }
inline std::wstring name(State& s, std::wstring (*wide)(const char*)) { return s.profile >= 0 ? wide(engine::kControllers[s.profile].maker) + L" " + wide(engine::kControllers[s.profile].name) : s.choice == Standard ? L"Standard MIDI numbers" : L"Any controller"; }

// A control change, 0..1, on whatever thread it arrives. `mapped`: the project has its knobs mapped. Returns the parameter that moved, or -1.
inline int moved(engine::Synth& synth, engine::KnobPickup& pickup, int cc, float value, bool mapped) {
    auto& s = state(); s.lastCC = cc; s.lastValue = (int)std::lround(value * 127); ++s.count;
    if (s.teach >= 0) { if (s.teach < TeachPrevious || value > 0) s.taught = cc; return -1; }
    if (cc == s.jump[0] || cc == s.jump[1]) return -1; // a preset button, see pressed()
    if (!mapped) return -1; // links made in the host stay the only ones
    const engine::ControllerLayout* l = s.layout; const int p = l ? l->at(cc) : -1; if (p < 0) s.unheard = cc;
    float out; if (p < 0 || !pickup.turn(cc, value, p, synth.get(p), out)) return -1;
    synth.set(p, out); return p;
}
} // namespace controls
