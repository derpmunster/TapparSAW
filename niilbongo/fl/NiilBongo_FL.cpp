// Native FL Studio version of NiilBongo. Notes become hits; a pad's Output is a mixer track counted from the
// channel's own (as in FPC), reached through GetInsBuffer.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#endif
#include <cstring>
#include <mutex>
#include <vector>
#include "fp_plugclass.h"
#ifndef _WIN32
#define S_OK 0
#endif
#include "../engine/Factory.h"
#include "../engine/KitSwitch.h"
#include "../ui/DrumPanel.h"

using namespace nb;
static const int kScale = 65536;
static const int32_t kNotesTag = 0x31544F4E; // "NOT1", see lowNotes
// Two words between FL and the plugin that are newer than the public SDK header we build with (they are in the one of 2021), see tellTracks()
static const int kUsesTrack = 73;   // FHD_RegisterSideOutput: Index is how many tracks after the channel's own, Value 1 in use, 0 no more
static const int kTracksForgot = 2; // RCV_SideIOCleared in the Value of FPD_RoutingChanged: FL has forgotten them and wants to be told again
static TFruityPlugInfo gInfo;  // filled in at run time: the SDK packs it to 4 bytes, which Apple's linker refuses as constant data
static TFruityPlugInfo* plugInfo() {
    gInfo.SDKVersion = CurrentSDKVersion;
    gInfo.LongName = gInfo.ShortName = (char*)"NiilBongo";
    // 1.0.15. FPF_MIDIOut: FL tells the plugin when its channel's volume, panning or pitch turns (FPE_MIDI_Vol and so on); NiilBongo sends no MIDI.
    // FPF_CantSmartDisable: FL's Smart disable stops asking a plugin for sound while it gets no notes, and a groove that NiilBongo plays by
    // itself, or a click on a pad, would stay silent. While it is silent NiilBongo costs next to nothing anyway.
    // FPF_CanSend: a pad may play on another mixer track.
    gInfo.Flags = FPF_Type_FullGen | FPF_MIDIOut | FPF_CantSmartDisable | FPF_CanSend;
#ifdef __APPLE__
    gInfo.Flags |= 1 << 27; // FPF_MacNeedsNSView: newer than the public SDK header we build with
#endif
    gInfo.NumParams = kNumParams;
    return &gInfo;
}

class FLDrums;
static std::atomic<FLDrums*> gActive{nullptr}; // FL hands MIDI to every channel; a program change goes to the one last opened, focused or played

class FLDrums : public TFruityPlug, public DrumHost {
public:
    FLDrums(TFruityPlugHost* h, TPluginTag tag) : fl(h) { HostTag = tag; Info = plugInfo(); { std::lock_guard<std::mutex> g(d.edit); d.kit = factoryKitOrEmpty(); } names.changed(d); /* the names that FL reads first */
        fl->Dispatcher(HostTag, FHD_SetNumPresets, 0, kNumFactoryKits); // the factory kits as FL's presets: its arrows and a controller's Next and Previous buttons step through them
        fl->Dispatcher(HostTag, FHD_WantMIDIInput, 0, 1); fl->Dispatcher(HostTag, FHD_SetLatency, 0, d.latency()); gActive = this; }
    ~FLDrums() override { closeEditor(); FLDrums* me = this; gActive.compare_exchange_strong(me, nullptr); }

    // --- FL calls ---
    intptr_t _stdcall Dispatcher(intptr_t id, intptr_t index, intptr_t value) override {
        switch (id) {
            case FPD_ShowEditor: if (value) { gActive = this; openEditor((void*)value); } else closeEditor(); break;
            case FPD_SetFocus: if (value) gActive = this; break;
            case FPD_MIDIIn: if ((value & 0xF0) == 0x90) gActive = this; return 0; // a key played live; FL goes on with it
            case FPD_SetPreset: if (index >= 0 && index < kNumFactoryKits) usePreset((int)index); break;
            case FPD_SetSampleRate: if (value > 0) { { Lock l(m); d.setSampleRate((double)value); } fl->Dispatcher(HostTag, FHD_SetLatency, 0, d.latency()); } break; /* 1.0.4: FL moves the drums back onto the grid */
            case FPD_RoutingChanged: if (value & kTracksForgot && !telling) { told = 0; tellTracks(); } break;
            case FPD_ProcessMode: d.offline = (value & PM_IsRendering) != 0; break;
            case FPD_Flush: { Lock l(m); d.flush(!d.offline); break; } // FL sends it at Stop too. A rendered file begins with nothing
            case FPD_SetPlaying: playing = value != 0; break; // may come from the mixing thread
            case FPD_SetTimeSig: if (value && ((PTimeSigInfo)value)->PPQ > 0) ppq = ((PTimeSigInfo)value)->PPQ; break;
            case FPD_GetParamInfo: if (index >= 0 && index < kNumParams) { const SoundField& f = paramField((int)index); return f.steps ? PI_CantInterpolate : f.lo < 0 && !f.log ? PI_Centered : 0; } break;
        }
        return 0;
    }
    void _stdcall Idle_Public() override {}
    void _stdcall SaveRestoreState(IStream* s, BOOL save) override {
        ULONG n = 0;
        if (save) { auto data = saveState(d); const int32_t mark[2] = {kNotesTag, (lowNotes ? 1 : 0) | (oldStrengths ? 0 : 2) | (deafToKnobs ? 0 : 4)}; const auto* b = (const uint8_t*)mark; data.insert(data.end(), b, b + sizeof mark);
                    const int32_t size = (int32_t)data.size(); s->Write(&size, 4, &n); s->Write(data.data(), size, &n); return; }
        int32_t size = 0; if (s->Read(&size, 4, &n) != S_OK || n != 4 || size <= 0 || size > 1 << 22) return;
        std::vector<uint8_t> data(size); s->Read(data.data(), size, &n);
        if (!loadState(d, data.data(), n)) return;
        int32_t mark[2] = {}; if (n >= sizeof mark) std::memcpy(mark, data.data() + n - sizeof mark, sizeof mark);
        const int32_t knows = mark[0] == kNotesTag ? mark[1] : 1; lowNotes = knows & 1; oldStrengths = !(knows & 2); deafToKnobs = !(knows & 4); // no mark: saved by 1.0.13 or older
        if (deafToKnobs) { Lock l(m); knobs = {}; d.bend = 0; }
        tellNames(); tellTracks(); // FL's own Undo and its presets come this way too, with the piano roll open
    }
    void _stdcall GetName(int section, int index, int value, char* name) override {
        if (!name) return;
        name[0] = 0;
        if (section == FPN_Preset && index >= 0 && index < kNumFactoryKits) std::snprintf(name, 64, "%s", kFactoryKits[hostKitAt(index)].name);
        else if (section == FPN_Param && index >= 0 && index < kNumParams) std::strcpy(name, paramName(index).c_str());
        else if (section == FPN_ParamValue && index >= 0 && index < kNumParams) formatParam(index, fromNorm(paramField(index), value / (float)kScale), name, 64);
        else if (section == FPN_Semitone && index >= 0 && index < 128) { std::lock_guard<std::mutex> g(d.edit); std::snprintf(name, 24, "%s", keyName(d.kit, index).c_str()); } // pad names in the piano roll
    }
    int _stdcall ProcessEvent(int id, int value, int flags) override {
        if (id == FPE_Tempo) { float bpm; std::memcpy(&bpm, &value, 4); d.setTempo(bpm); }
        // the channel's knobs, see Knobs. Volume comes as 0..127, with a finer float beside it; 100 is where the knob rests
        else if (id == FPE_MIDI_Vol) { float at = value / 128.f, fine; std::memcpy(&fine, &flags, 4); if (std::fabs(fine - at) < 1 / 64.f) at = fine; else if (std::abs(value - 100) < 2) at = 100 / 128.f; Lock l(m); knobs.level((std::pow(11.f, at) - 1) / 10); }
        else if (id == FPE_MIDI_Pan) { Lock l(m); knobs.place(std::clamp(flags, -64, 64) / 64.f); }
        else if (id == FPE_MIDI_Pitch) { Lock l(m); knobs.tune((float)value); d.bend = deafToKnobs ? 0.f : knobs.bend(); }
        return 0;
    }
    int _stdcall ProcessParam(int p, int value, int flags) override {
        if (p < 0 || p >= kNumParams) return 0;
        if (flags & REC_UpdateValue) d.setByHost(p, value / (float)kScale);
        else if (flags & REC_GetValue) value = toInt(p);
        if (flags & REC_ShowHint) hint(p);
        return value;
    }
    void _stdcall Eff_Render(PWAV32FS, PWAV32FS, int) override {}
    void _stdcall Gen_Render(PWAV32FS dest, int& length) override {
        { TFPTime now = {0, 0}; const bool on = playing.load(); if (on) fl->Dispatcher(HostTag, FHD_GetMixingTime, 0, (intptr_t)&now); Lock l(m); d.transport(on, now.t); } // where the song is, in beats, for the groove
        for (int pos = 0; pos < length;) {
            const int n = std::min(kChunk, length - pos);
            { Lock l(m); listen(); d.render(outs, kOutputs, n); turnKnobs(n); }
            fl->LockMix_Shared_Old(); // other channels may be adding to the same buffers
            ringing = false;
            for (int o = 0; o < kOutputs; ++o) {
                const float* L = buf[o * 2]; const float* R = buf[o * 2 + 1];
                bool any = false; for (int i = 0; i < n && !any; ++i) any = L[i] != 0 || R[i] != 0; if (!any) continue;
                ringing = true;
                auto* out = reinterpret_cast<float(*)[2]>(o ? trackAfter(o, dest) : dest);
                for (int i = 0; i < n; ++i) { out[pos + i][0] += L[i]; out[pos + i][1] += R[i]; }
            }
            fl->UnlockMix_Shared_Old();
            pos += n;
        }
        // FL's voices last as long as their notes (1.0.1: a long sound rings while its note is held); once FL lets one go, it ends here
        intptr_t dead[kLive]; int count = 0; { Lock l(m); for (auto& v : live) if (v.handle && v.released) { dead[count++] = v.tag; v = {}; } }
        for (int i = 0; i < count; ++i) fl->Voice_Kill(dead[i], 1); // outside our lock: FL calls Voice_Kill back
    }
    TVoiceHandle _stdcall TriggerVoice(PVoiceParams p, intptr_t tag) override {
        Lock l(m);
        int i = 0; while (i < kLive && live[i].handle) ++i; const bool room = i < kLive; // without room FL gets no handle, so it can't tell when the note ends: it plays like a tap on the pad
        listen(p); const int note = noteOf(*p); const uint32_t hit = d.tapNote(note, strengthOf(p->InitLevels.Vol), d.places ? p->InitLevels.Pan : 0.f, room, fineOf(*p)); // played at the start of the render that follows
        if (!room) return FVH_Null;
        live[i] = {tag, (TVoiceHandle)(++serial * kLive + i + 1), note, false, p, hit}; return live[i].handle; // a handle is never used twice, so a late Voice_Kill cannot hit a newer voice
    }
    void _stdcall Voice_Release(TVoiceHandle h) override { Lock l(m); if (h > 0) { const Live& v = live[(h - 1) % kLive]; if (v.handle == h && !v.released) { d.releaseNote(v.note, v.hit); live[(h - 1) % kLive].released = true; } } } // the note let go: a long sound fades out sooner
    void _stdcall Voice_Kill(TVoiceHandle h) override { Lock l(m); if (h > 0) { Live& v = live[(h - 1) % kLive]; if (v.handle == h) { if (!v.released) d.dropNote(v.note); v = {}; } } } // FL let go of it first: its tag must not be used again
    int _stdcall Voice_ProcessEvent(TVoiceHandle, int, int, int) override { return 0; }
    int _stdcall Voice_Render(TVoiceHandle, PWAV32FS, int&) override { return FVR_NoMoreData; }
    void _stdcall NewTick() override {}
    void _stdcall MIDITick() override {}
    void _stdcall MIDIIn(int& msg) override { // status, number, value, port. A program change (a controller's program buttons) picks a kit in the menu's order
        if ((msg & 0xF0) == 0xB0 && (msg >> 8 & 127) == 120) d.panic(); // 1.0.15: a controller's panic button. FL ends its own notes, but it knows nothing of a groove on Play, a pad struck in the window and what still rings
        if ((msg & 0xF0) != 0xC0) return;
        FLDrums* none = nullptr; gActive.compare_exchange_strong(none, this); if (gActive != this) return;
        usePreset((msg >> 8 & 127) % kNumFactoryKits);
    }
    void usePreset(int place) { const Kit k = factoryKit(hostKitAt(place)); switchKit(d, k); kitChanged(); stateChanged(); char s[64]; std::snprintf(s, sizeof s, "Kit: %s", k.name); fl->OnHint(HostTag, s); } // 1.0.15: FL's hint bar names the kit, also with the window closed
    void _stdcall MsgIn(intptr_t) override {}
    int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, int, int, int) override { return 0; }
    void _stdcall OutputVoice_Kill(TVoiceHandle) override {}

    // --- window calls ---
    Drums& drums() override { return d; }
    bool insideFL() const override { return true; }
    bool toPianoRoll() override { // the groove into this channel's piano roll, at the start of the current pattern, once through
        Pattern p; int notes[kPads]; { std::lock_guard<std::mutex> g(d.edit); if (!d.places) { d.places = true; d.readTouched(d.groove.number); } p = d.groove; for (int i = 0; i < kPads; ++i) notes[i] = (int)d.kit.pad[i].fx.note; }
        if (!p.count) return false;
        wholeBars(p); const std::vector<NoteSpan> spans = noteSpans(p, notes, ppq.load()); // no note crosses the last bar line, so the pattern loops
        std::vector<char> mem(sizeof(TNotesParams) + sizeof(TNoteParams) * (size_t)p.count); auto* np = reinterpret_cast<PNotesParams>(mem.data());
        np->Target = 1; np->Flags = 0; np->PatNum = -1; np->ChanNum = -1; np->Count = 0; // Flags 0: added to what is there, nothing deleted
        for (int i = 0; i < p.count; ++i) { const GrooveHit& h = p.hit[i]; const NoteSpan at = spans[i]; if (!at.length) continue; TNoteParams& n = np->NoteParams[np->Count++];
            const float vel = oldStrengths ? velocityOf(h.vel) : h.vel; // in an old project: the velocity that it plays this hard
            n = {}; n.Position = at.from; n.Length = at.length; n.Pan = (int)std::lround(h.pan * 64); std::memcpy(&n.Vol, &vel, sizeof n.Vol); n.Note = (short)notes[h.pad]; }
        fl->Dispatcher(HostTag, FHD_AddNotesToPR, 0, (intptr_t)np); // 1.0.14: Vol is a float, 0 to 1, whatever the C++ header says (int): FL is written in Delphi, whose header has "Vol: Single; // default=100/128". Read as FL does, 1 to 128 in an int is 0: every note came in silent (Eetu, 2026-12-23)
        return true;
    }
    void edit(int p, float n) override { d.set(p, n); fl->OnParamChanged(HostTag, p, toInt(p)); hint(p); if (p == kFxParam) kitChanged(); } // 1.0.8: a state moves the master's and the pads' knobs too
    void stateChanged() override { fl->Dispatcher(HostTag, FHD_SetDirty, 0, 0); tellNames(); tellTracks(); }
    void kitChanged() override { for (int p = 0; p < kNumParams; ++p) fl->OnParamChanged(HostTag, p, toInt(p)); tellNames(); tellTracks(); }
    bool hasTrack(int out) const override { return !(missing.load() >> out & 1); }
    void tellNames() { if (names.changed(d)) fl->Dispatcher(HostTag, FHD_NamesChanged, 0, FPN_Semitone); } // 1.0.15: until then FL heard of another kit picked here, but not of a pad that was renamed or given another note
    void resized(int, int) override { fl->Dispatcher(HostTag, FHD_EditorResized, 0, 0); }
    bool paramMenu(int p, PanelWindow& w, int x, int y) override { // FL's own entries: automation clip, link to controller, ...
        std::vector<MenuItem> menu;
        for (int n = 0; n < 100; ++n) {
            auto* e = (PParamMenuEntry)fl->Dispatcher(HostTag, FHD_GetParamMenuEntry, p, n);
            if (!e || !e->Name) break;
            MenuItem i{n + 1, std::wstring(e->Name, e->Name + std::strlen(e->Name)), (e->Flags & FHP_Checked) != 0, (e->Flags & FHP_Disabled) != 0}; i.separator = i.text == L"-"; menu.push_back(i);
        }
        if (menu.empty()) return false;
        menu.push_back(MenuItem::line()); menu.push_back({1000, L"Reset to default"});
        const int r = w.popup(menu, x, y);
        if (r == 1000) edit(p, toNorm(paramField(p), paramDefault(p))); else if (r > 0) fl->Dispatcher(HostTag, FHD_ParamMenu, p, r - 1);
        return true;
    }

private:
    using Lock = std::lock_guard<std::recursive_mutex>;
    static constexpr int kChunk = 512, kLive = 256;
    static Kit factoryKitOrEmpty() { return factoryKit(0); }
    int toInt(int p) const { return (int)std::lround(d.get(p) * kScale); }
    // The key a voice was drawn on. InitLevels holds the note itself, 100 a semitone from C0 (MIDI 0); only FinalLevels counts from C5 and moves
    // with the channel's pitch. Up to 1.0.13 InitLevels was read as counted from C5 too: a note on a pad's own key was silent and played five
    // octaves lower (Eetu, 2026-12-23). A project from then may have its notes down there, so in one a key without a pad plays the pad five octaves up.
    static float fineOf(const TVoiceParams& p) { const float at = p.InitLevels.Pitch / 100; return std::isfinite(at) ? at - std::round(at) : 0.f; } // 1.1.0: a note's fine pitch, in semitones, for the melody on the lower keys
    int noteOf(const TVoiceParams& p) const {
        const int note = (int)std::lround(p.InitLevels.Pitch / 100); if (!lowNotes) return note;
        for (const Pad& q : d.kit.pad) if ((int)q.fx.note == note && !q.empty()) return note;
        if (d.kit.lower >= 0 && note >= kLowerFirst && note <= kLowerLast) return note; // 1.1.0: Low keys has been switched on in it
        return note + 60;
    }
    // How hard a note is played, 0 to 1. FL does not hand over a note's velocity but the level it stands for on FL's volume curve,
    // (11 ^ (velocity / 100) - 1) / 10: 1 at 100, the default, 2 at 128, a third at 64. Up to 1.0.13 that was taken for the velocity, so every note
    // from 100 up was a full hit and soft ones were far too soft. A project from then keeps the strengths it was made with.
    static float velocityOf(float level) { return std::clamp(std::log1p(10 * std::max(level, 0.f)) / (1.28f * std::log(11.f)), 0.f, 1.f); }
    float strengthOf(float level) const { return oldStrengths ? std::clamp(level, 0.f, 1.f) : velocityOf(level); }
    // 1.0.15: the volume, panning and pitch of NiilBongo's channel in FL. FL leaves them to the plugin: a voice's FinalLevels are its InitLevels
    // with the channel's knobs in them, kept up to date while the voice lives, and events tell of the knobs when no voice does (NiilBongo's own
    // groove). Volume and panning turn the finished sound, after the limiter, on every mixer track a pad goes to; pitch tunes the hits that follow.
    // Knobs at rest change no sample: FL's volume knob stands at 78 % by default, and that is a gain of 1 here.
    struct Knobs { // a value that is no number counts as a knob at rest
        float gain = 1, pan = 0, cents = 0;
        void level(float v) { gain = std::isfinite(v) ? std::clamp(v / .5510106f, 0.f, 4.f) : 1; if (std::fabs(gain - 1) < .0005f) gain = 1; }
        void place(float p) { pan = std::isfinite(p) ? std::clamp(p, -1.f, 1.f) : 0; if (std::fabs(pan) < .0005f) pan = 0; }
        void tune(float c) { cents = std::fabs(c) >= .5f && std::fabs(c) <= 4800 ? c : 0; } // more than the knob can turn is a channel with a root note of its own
        float bend() const { return std::clamp(cents / 100, -24.f, 24.f); }
    };
    void listen(const TVoiceParams* p = nullptr) { // to a new voice, or to the newest one that lives
        if (deafToKnobs) return;
        if (!p) { TVoiceHandle last = 0; for (const Live& v : live) if (v.levels && v.handle > last) { last = v.handle; p = v.levels; } } if (!p) return;
        const TLevelParams &note = p->InitLevels, &all = p->FinalLevels;
        if (note.Vol > 1e-3f) knobs.level(all.Vol / note.Vol);
        if (note.Pan == 0 || std::fabs(all.Pan) < 1) knobs.place(all.Pan - note.Pan); // past the end of its way the note's own pan hides the channel's
        knobs.tune(all.Pitch - note.Pitch + 6000); d.bend = knobs.bend();
    }
    void turnKnobs(int n) { // the volume and the panning on what was just rendered, within 5 ms so that nothing clicks
        float to[2] = {1, 1};
        if (!deafToKnobs) {
            to[0] = to[1] = knobs.gain;
            if (knobs.pan != 0) { float l = 1, r = 1, midL = 1, midR = 1; fl->ComputeLRVol(l, r, knobs.pan, 1); fl->ComputeLRVol(midL, midR, 0, 1); if (midL > .1f && midR > .1f) { to[0] *= l / midL; to[1] *= r / midR; } } // by the project's own panning law
        }
        const bool was = ringing || hidden; hidden = false; // did it sound until now?
        if (to[0] == 0 || to[1] == 0 || turned[0] == 0 || turned[1] == 0) for (int c = 0; c < kOutputs * 2 && !hidden; ++c) for (int i = 0; i < n && !hidden; ++i) hidden = buf[c][i] != 0; // turned down to nothing, it may still ring
        const float k = 1 - std::exp(-1 / (.005f * d.rate()));
        for (int s = 0; s < 2; ++s) {
            float g = was ? turned[s] : to[s]; // after silence there is nothing to smooth
            if (g != 1 || to[s] != 1) {
                for (int i = 0; i < n; ++i) way[i] = g = std::fabs(to[s] - g) < 1e-4f ? to[s] : g + (to[s] - g) * k;
                for (int o = 0; o < kOutputs; ++o) { float* b = buf[o * 2 + s]; for (int i = 0; i < n; ++i) b[i] *= way[i]; }
            }
            turned[s] = g;
        }
    }
    // The mixer track o places after the channel's own, while FL asks for sound. Versions up to 1.0.14 asked GetMixBuffer, which stands for the send
    // tracks that FL had long ago: in FL Studio 2026.2 every pad stayed on the channel's own track (heard there on 2026-12-25). The insert tracks
    // are GetInsBuffer's. FL has none past its last one: there a pad plays on the channel's own, and the window says so.
    void* trackAfter(int o, void* own) {
        void* const b = fl->GetInsBuffer(HostTag, o);
        const uint32_t bit = 1u << o; if (b && b != own) { missing &= ~bit; return b; } missing |= bit; return own;
    }
    // FL makes up for a plugin's latency on the channel's own track by itself, and on another one if it knows that the plugin plays there
    void tellTracks() {
        uint32_t now = 0; { std::lock_guard<std::mutex> g(d.edit); for (const Pad& p : d.kit.pad) if (!p.empty()) now |= 1u << std::clamp((int)std::lround(p.fx.output), 0, kOutputs - 1); }
        now &= ~1u; const uint32_t was = told; told = now; telling = true;
        for (int o = 1; o < kOutputs; ++o) if ((now ^ was) >> o & 1) fl->Dispatcher(HostTag, kUsesTrack, o, now >> o & 1);
        telling = false;
    }
    void hint(int p) { char val[48], s[128]; formatParam(p, d.real(p), val, sizeof val); std::snprintf(s, sizeof s, "%s: %s", paramName(p).c_str(), val); fl->OnHint(HostTag, s); }
    void openEditor(void* parent) { if (panel) closeEditor(); panel = DrumPanel::create(parent, *this); EditorHandle = (HWND)panel->window(); }
    void closeEditor() { if (panel) panel->destroy(); panel = nullptr; EditorHandle = 0; }

    TFruityPlugHost* fl; DrumPanel* panel = nullptr; std::recursive_mutex m; std::atomic<bool> playing{false}; std::atomic<int> ppq{96};
    float buf[kOutputs * 2][kChunk]; float* outs[kOutputs * 2];
    Knobs knobs; float turned[2] = {1, 1}, way[kChunk]; bool ringing = false, hidden = false; // where the channel's knobs stand, and how far the sound has followed them
    struct Live { intptr_t tag = 0; TVoiceHandle handle = 0; int note = -1; bool released = false; const TVoiceParams* levels = nullptr; /* FL keeps them up to date until the voice is killed */ uint32_t hit = 0; /* what it struck, see Drums::tapNote */ }; Live live[kLive]; intptr_t serial = 0; // FL's voices that wait to be let go; handle 0 = free
    bool lowNotes = false; // a project from 1.0.13 or older: its notes five octaves under the pads still play (noteOf)
    bool oldStrengths = false; // and its velocities are read as they were then (strengthOf)
    bool deafToKnobs = false;  // a project from before 1.0.15, whose channel's knobs did nothing: they still don't (Knobs)
    KeyNames names; // the pads' names as FL was told last
    uint32_t told = 0; bool telling = false; std::atomic<uint32_t> missing{0}; // one bit for each track after the channel's own: FL knows that pads play there; FL has no such track
    Drums d;
    struct Init { Init(FLDrums& f) { for (int i = 0; i < kOutputs * 2; ++i) f.outs[i] = f.buf[i]; } } init{*this};
};

#ifdef _WIN32
extern "C" __declspec(dllexport) TFruityPlug* _stdcall CreatePlugInstance(TFruityPlugHost* host, TPluginTag tag) { return new FLDrums(host, tag); }
BOOL WINAPI DllMain(HINSTANCE i, DWORD why, LPVOID) { if (why == DLL_PROCESS_ATTACH) panelModuleInit(i); else if (why == DLL_PROCESS_DETACH) panelModuleExit(i); return TRUE; }
#else
extern "C" __attribute__((visibility("default"))) TFruityPlug* CreatePlugInstance(TFruityPlugHost* host, TPluginTag tag) { return new FLDrums(host, tag); }
#endif
