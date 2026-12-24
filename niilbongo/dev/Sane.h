// Is every value of a kit where its knob can put it? For soak.cpp and monkey.cpp
#pragma once
#include "niilbongo/engine/Kit.h"
inline bool sane(const nb::Kit& k) {
    using namespace nb; bool fine = true; auto in = [&](float v, const SoundField& f) { fine &= v >= f.lo && v <= f.hi; };
    for (int m = 0; m < kNumMaster; ++m) in(k.master[m], kMasterFields[m]); for (int i = 0; i < kTouch; ++i) in(k.touch[i], kTouchFields[i]); for (int i = 0; i < kTunes; ++i) in(k.tuning[i], kTuneFields[i]);
    for (const Pad& p : k.pad) { for (int f = 0; f < PadFx::kCount; ++f) in(p.fx.f()[f], kPadFields[f]); for (const Sound& s : p.layer) for (int f = 0; f < Sound::kCount; ++f) if (f != 8) in(s.f()[f], kSoundFields[f]); else fine &= s.pitch >= 0 && s.pitch <= 255; fine &= std::memchr(p.name, 0, sizeof p.name) != nullptr; }
    for (const FxState& s : k.fxs) { fine &= std::isfinite(s.trim) && std::fabs(s.trim) <= 60; for (int m = 0; m < kFxFields; ++m) in(s.master[m], kMasterFields[m + kFxFirst]); for (auto& sd : s.send) fine &= sd[0] >= 0 && sd[0] <= 1 && sd[1] >= 0 && sd[1] <= 1; }
    for (auto& t : k.aggroTrim) for (float v : t) fine &= std::isfinite(v) && std::fabs(v) <= 60;
    return fine && k.aggro >= 0 && k.aggro <= 1 && k.fx >= 0 && k.fx <= kFxStates - 1 && k.room >= 0 && k.room <= 2 && std::memchr(k.name, 0, sizeof k.name);
}
