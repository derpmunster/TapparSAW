// Native FL Studio version. Slides, per-note pitch and Mod X/Y arrive in FinalLevels,
// which FL keeps updating while a note sounds.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#endif
#include <cstring>
#include <mutex>
#include "fp_plugclass.h"
#ifndef _WIN32
#define S_OK 0
#endif
#include "../ui/Controls.h"
#include "../ui/Panel.h"

using namespace engine;
static const int kScale = 65536; // a knob as FL Studio sees it goes from 0 to this
static const float kC5 = 6000; // FL counts FinalLevels.Pitch, which the sound follows, from C5 (MIDI note 60)
// The SDK packs this struct to 4 bytes, so its pointers are unaligned and Apple's linker
// refuses to build it as constant data. Filling it in at run time keeps the layout FL expects.
static TFruityPlugInfo gInfo;
static TFruityPlugInfo* plugInfo() {
    gInfo.SDKVersion = CurrentSDKVersion;
    gInfo.LongName = gInfo.ShortName = (char*)"TapparSAW";
    gInfo.Flags = FPF_Type_FullGen | FPF_CantSmartDisable; // FL's Smart disable stops asking a quiet plugin for sound, but a phrase or an arpeggio on Hold must go on after a long rest, and Play and the keyboard in the window start without a note of FL's (1.17). Quiet, this one falls asleep by itself
#ifdef __APPLE__
    gInfo.Flags |= 1 << 27; // FPF_MacNeedsNSView: newer than the public SDK header we build with
#endif
    gInfo.NumParams = NumParams;
    return &gInfo;
}

class FLPlugin;
static std::atomic<FLPlugin*> gActive{nullptr}; // FL may hand a knob's movement to every channel; only the one last opened, focused or played from the keys follows it

class FLPlugin : public TFruityPlug, public PanelHost {
public:
    FLPlugin(TFruityPlugHost* h, TPluginTag tag) : fl(h) {
        HostTag = tag; Info = plugInfo(); setMulticore(true);
        controls::refresh(true); fl->Dispatcher(HostTag, FHD_WantMIDIInput, 0, 1); gActive = this;
        VoiceInput d; d.velocity = .8f; fl->ComputeLRVol(d.gainL, d.gainR, 0, .8f); ins.synth.setDeckInput(d); // Axechops' Play sounds like a key from the window's keyboard
    }
    ~FLPlugin() override { closeEditor(); FLPlugin* me = this; gActive.compare_exchange_strong(me, nullptr); }

    // --- FL calls ---
    intptr_t _stdcall Dispatcher(intptr_t id, intptr_t index, intptr_t value) override {
        switch (id) {
            case FPD_ShowEditor: if (value) { gActive = this; openEditor((void*)value); } else closeEditor(); break;
            case FPD_SetFocus: if (value) gActive = this; break;
            case FPD_MIDIIn: if ((value & 0xF0) == 0x90) gActive = this; return 0; // a key played live; FL goes on with it
            case FPD_SetSampleRate: if (value > 0) { Lock l(m); ins.synth.setSampleRate((double)value); } break;
            case FPD_Flush: { Lock l(m); ins.synth.flush(); break; }
            case FPD_SetPlaying: playing = value != 0; break; // Axechops follows the song (since 1.9)
            case FPD_SetTimeSig: if (value && ((PTimeSigInfo)value)->PPQ > 0) ppq = ((PTimeSigInfo)value)->PPQ; break;
            case FPD_UseVoiceLevels: return index == 0 || index == 1 ? 1 : 0;
            case FPD_GetParamInfo: if (index >= 0 && index < NumParams) return kParams[index].kind == Kind::Choice ? PI_CantInterpolate : kParams[index].kind == Kind::Bipolar ? PI_Centered : 0; break;
        }
        return 0;
    }
    void _stdcall Idle_Public() override { // tell FL what a controller has moved, from the thread it expects
        const bool preset = stepped.exchange(false); for (int i = 0; i < NumParams; ++i) if (moved[i].exchange(false)) { fl->OnParamChanged(HostTag, i, toInt(i)); if (!preset) hint(i); }
        if (preset) loaded();
    }
    void loaded() override { char s[64]; { Lock l(m); std::snprintf(s, sizeof s, "Preset: %s", ins.name); } fl->OnHint(HostTag, s); } // FL's hint bar says which one, also with the window closed (1.17). Until then it stopped at whichever knob came last
    void _stdcall SaveRestoreState(IStream* s, BOOL save) override {
        ULONG n = 0;
        if (save) { const auto d = ins.save(); const int32_t size = (int32_t)d.size(); s->Write(&size, 4, &n); s->Write(d.data(), size, &n); return; }
        int32_t size = 0; if (s->Read(&size, 4, &n) != S_OK || n != 4 || size <= 0 || size > 1 << 20) return;
        std::vector<uint8_t> d(size); s->Read(d.data(), size, &n);
        int mc = 1; bool knobs = false; if (ins.load(d.data(), n, &mc, &knobs)) { setMulticore(mc != 0); ins.knobs = knobs; }
    }
    void _stdcall GetName(int section, int index, int value, char* name) override {
        if (!name) return;
        name[0] = 0;
        if (section == FPN_Param && index >= 0 && index < NumParams) std::strcpy(name, kParams[index].id);
        else if (section == FPN_ParamValue && index >= 0 && index < NumParams) formatValue(index, value / (float)kScale, name, 64);
        else if (section == FPN_VoiceLevel) std::strcpy(name, index == 0 ? "Mod X (cutoff)" : "Mod Y (resonance)");
    }
    int _stdcall ProcessEvent(int id, int value, int) override {
        if (id == FPE_Tempo) { float bpm; std::memcpy(&bpm, &value, 4); ins.synth.setTempo(bpm); }
        return 0;
    }
    // With REC_FromMIDI an automation clip, one of FL's own LFOs or a linked controller says where it puts a knob, from 0 to FromMIDI_Max. FL also asks that way how far a knob goes, without moving it, so our own number always goes back.
    // FromMIDI_Max was 65,536 until FL Studio 12 and is 2^30 since 20: FL's pages on Python scripts and the source of Dplug, which ships plugins of this kind, say so, our older header doesn't. Until 1.16 it was taken for 65,536, and
    // then all of a clip but its lowest ten-thousandth puts the knob at its top (repaired in 1.17, not tried in FL Studio itself yet). What FL recorded or drew with such a version is still in the long numbers, without the flag.
    int own(int value, bool fromMidi) const { return (fromMidi && (value > kScale || fl->HostVersion >= 20000000)) || value > 1 << 20 ? (int)((std::max(value, 0) + 8192LL) >> 14) : value; }
    int _stdcall ProcessParam(int p, int value, int flags) override {
        if (p < 0 || p >= NumParams) return 0;
        value = own(value, flags & REC_FromMIDI);
        if (flags & REC_UpdateValue) ins.synth.set(p, value / (float)kScale);
        else if (flags & REC_GetValue) value = toInt(p);
        if (flags & REC_ShowHint) hint(p);
        return value;
    }
    void _stdcall Eff_Render(PWAV32FS, PWAV32FS, int) override {}
    void _stdcall Gen_Render(PWAV32FS dest, int& length) override {
        auto* out = reinterpret_cast<float(*)[2]>(dest);
        { TFPTime now = {0, 0}; const bool on = playing.load(); if (on) fl->Dispatcher(HostTag, FHD_GetMixingTime, 0, (intptr_t)&now); Lock l(m); ins.synth.setTransport(on, now.t); } // where the song is, in beats
        for (int pos = 0; pos < length;) {
            const int n = std::min(kChunk, length - pos);
            intptr_t dead[Synth::kVoices]; int deadCount = 0;
            {
                Lock l(m);
                if (!ins.window) if (const int d = ins.steps.exchange(0)) { ins.step(d); for (auto& x : moved) x = true; stepped = true; } // with the window closed the presets step here; FL hears of the new values in Idle
                for (int i = 0; i < Synth::kVoices; ++i) if (v[i].params) ins.synth.setInput(i, input(v[i].params->FinalLevels, v[i].velocity));
                ins.synth.render(L, R, n);
                for (int i = 0; i < Synth::kVoices; ++i) if (v[i].params && !ins.synth.active(i) && !v[i].dying) { v[i].dying = true; dead[deadCount++] = v[i].tag; }
            }
            if (threadSafe) fl->LockMix_Shared_Old(); // other channels may be adding to the same buffer
            for (int i = 0; i < n; ++i) { out[pos + i][0] += L[i]; out[pos + i][1] += R[i]; }
            if (threadSafe) fl->UnlockMix_Shared_Old();
            for (int i = 0; i < deadCount; ++i) fl->Voice_Kill(dead[i], 1); // outside our lock: FL calls Voice_Kill back
            pos += n;
        }
    }
    TVoiceHandle _stdcall TriggerVoice(PVoiceParams p, intptr_t tag) override {
        for (int attempt = 0; attempt < 2; ++attempt) {
            intptr_t steal = 0;
            {
                Lock l(m);
                tidy();
                const int i = freeSlot();
                if (i >= 0) { const float vel = strengthOf(p->InitLevels.Vol); const int note = keyOf(*p); ins.synth.noteOnAt(i, input(p->FinalLevels, vel)); v[i] = {p, tag, false, vel, note}; ins.light(note, true); return i + 1; }
                const int o = ins.synth.quietest(); Slot& s = v[o];
                if (s.panel) { ins.synth.kill(o); s = {}; continue; } // a note from the window's keyboard makes room at once
                if (!s.dying) { s.dying = true; steal = s.tag; }
            }
            if (steal) fl->Voice_Kill(steal, 1);
        }
        return FVH_Null;
    }
    void _stdcall Voice_Release(TVoiceHandle h) override { Lock l(m); if (valid(h)) { ins.synth.noteOff((int)h - 1); ins.light(v[h - 1].note, false); } }
    void _stdcall Voice_Kill(TVoiceHandle h) override { Lock l(m); if (valid(h)) { ins.synth.kill((int)h - 1); ins.light(v[h - 1].note, false); v[h - 1] = {}; } }
    int _stdcall Voice_ProcessEvent(TVoiceHandle, int, int, int) override { return 0; }
    int _stdcall Voice_Render(TVoiceHandle, PWAV32FS, int&) override { return FVR_NoMoreData; }
    void _stdcall NewTick() override {}
    void _stdcall MIDITick() override {}
    void _stdcall MIDIIn(int& msg) override { // status, number, value, port
        if ((msg & 0xF0) != 0xB0 && (msg & 0xF0) != 0xC0) return;
        FLPlugin* none = nullptr; gActive.compare_exchange_strong(none, this); if (gActive != this) return;
        if ((msg & 0xF0) == 0xC0) { ins.steps += programs.turn(msg >> 8 & 127); return; } // program change up or down: the next or the previous preset
        const int cc = msg >> 8 & 127; const float value = (msg >> 16 & 127) / 127.f;
        if (const int d = controls::pressed(cc, value)) { ins.steps += d; return; } // a button taught as Next or Previous preset
        const int p = controls::moved(ins.synth, pickup, cc, value, ins.knobs); if (p >= 0) moved[p] = true;
        const auto* l = controls::state().layout.load(); const bool taken = ins.knobs && l && l->at(cc) >= 0; // the controller's map gives this number to a knob
        if (cc == 1 && !taken) ins.synth.setWheel(value); // the mod wheel
        else if ((cc == 2 || cc == 11) && !taken) ins.synth.setExpression(cc, value); // breath and expression play the real instruments softer and louder
        else if (cc == 64) ins.synth.setPedal(value >= .5f); // FL holds the notes itself; the pianos' strings still hear the pedal
        else if (cc == 120) { Lock l(m); ins.synth.silence(); } // all sound off, a panic button: what FL knows nothing of too, an echo, a phrase on Play, the window's keyboard (1.17)
        else if (cc == 121) { ins.synth.resetControllers(); ins.synth.setWheel(0); ins.synth.setPedal(false); } // the wheel and the pedal too since 1.17
    }
    void _stdcall MsgIn(intptr_t) override {}
    int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, int, int, int) override { return 0; }
    void _stdcall OutputVoice_Kill(TVoiceHandle) override {}

    // --- window calls ---
    Instrument& instrument() override { return ins; }
    void beginEdit(int) override {}
    bool insideFL() const override { return true; }
    void playNote(int note, float vel) override { // the window's keyboard: voices of our own that FL knows nothing about
        Lock l(m);
        if (vel <= 0) { for (int i = 0; i < Synth::kVoices; ++i) if (v[i].panel && v[i].note == note && !v[i].dying) { v[i].dying = true; ins.synth.noteOff(i); } ins.light(note, false); return; }
        tidy(); int i = freeSlot();
        for (int k = 0; k < Synth::kVoices && i < 0; ++k) if (v[k].panel) { ins.synth.kill(k); i = k; } if (i < 0) return; // every voice is playing FL's own notes
        VoiceInput in; in.velocity = vel; in.pitchCents = 100.f * note; fl->ComputeLRVol(in.gainL, in.gainR, 0, vel);
        ins.synth.noteOnAt(i, in); v[i] = {}; v[i].panel = true; v[i].note = note; v[i].velocity = vel; ins.light(note, true);
    }
    bool toPianoRoll(const std::vector<ChopEvent>& ev) override { // an Axechops phrase into this channel's piano roll, at the start of the pattern
        if (ev.empty()) return false; const int q = ppq.load();
        std::vector<char> mem(sizeof(TNotesParams) + sizeof(TNoteParams) * ev.size()); auto* np = reinterpret_cast<PNotesParams>(mem.data());
        np->Target = 1; np->Flags = 0; np->PatNum = -1; np->ChanNum = -1; np->Count = (int)ev.size(); // Flags 0: added to what is there, nothing deleted
        double last = 0; for (const auto& e : ev) last = std::max(last, e.at); const int end = 4 * q * ((int)(last / 4 + 1e-6) + 1); // the bar line after the last note: one that rings a tick past it would make FL's pattern a bar longer
        for (size_t i = 0; i < ev.size(); ++i) {
            TNoteParams& n = np->NoteParams[i]; n = {}; n.Position = std::min((int)std::lround(ev[i].at * q), end - 1); n.Length = std::max(1, std::min((int)std::lround((ev[i].at + ev[i].len) * q), end) - n.Position); n.Note = (short)ev[i].note;
            const float vel = std::clamp(ins.velocities ? ev[i].vel : velocityOf(ev[i].vel), 1 / 128.f, 1.f); std::memcpy(&n.Vol, &vel, sizeof n.Vol); // a number from 0 to 1, whatever the header calls it: whole numbers arrived as velocity 0. Where the old reading holds, the velocity that it plays this hard
        }
        fl->Dispatcher(HostTag, FHD_AddNotesToPR, 0, (intptr_t)np);
        return true;
    }
    void edit(int p, float n) override { gActive = this; ins.synth.set(p, n); fl->OnParamChanged(HostTag, p, toInt(p)); hint(p); }
    void endEdit(int) override {}
    void stateChanged() override { fl->Dispatcher(HostTag, FHD_SetDirty, 0, 0); }
    void setMulticore(bool on) override {
        { Lock l(m); ins.synth.setMulticore(on); threadSafe = on; }
        fl->Dispatcher(HostTag, FHD_SetThreadSafe, 0, on ? 1 : 0); // lets FL render this channel on its own core
        ++ins.revision;
    }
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
        if (r == 1000) edit(p, defaultNorm(p)); else if (r > 0) fl->Dispatcher(HostTag, FHD_ParamMenu, p, r - 1);
        return true;
    }

private:
    using Lock = std::lock_guard<std::recursive_mutex>;
    struct Slot { PVoiceParams params = nullptr; intptr_t tag = 0; bool dying = false; float velocity = .78f; int note = -1; bool panel = false; }; // panel: a note from the window's keyboard, `dying` once it is let go
    static constexpr int kChunk = 512;

    int freeSlot() const { for (int i = 0; i < Synth::kVoices; ++i) if (!v[i].params && !(v[i].panel && ins.synth.active(i))) return i; return -1; }
    void tidy() { for (int i = 0; i < Synth::kVoices; ++i) if (!v[i].params && !v[i].panel && ins.synth.active(i)) ins.synth.kill(i); } // a slot is free only when the synth is done with it and FL has let go of it
    bool valid(TVoiceHandle h) const { return h >= 1 && h <= Synth::kVoices && v[h - 1].params; }
    int toInt(int p) const { return (int)std::lround(ins.synth.get(p) * kScale); }
    // The key a note was played on, for the window's keyboard. InitLevels.Pitch is counted from C0 (seen in FL Studio 2026; until 1.15 it was read as counted from C5, so no key lit). Whichever count lies nearer to what sounds is the right one, so it also holds where both start at C5.
    static int keyOf(const TVoiceParams& p) { const float key = p.InitLevels.Pitch, sounds = kC5 + p.FinalLevels.Pitch; return (int)std::lround((std::fabs(key - sounds) <= std::fabs(key + kC5 - sounds) ? key : key + kC5) / 100); }
    // How hard a note is played, 0 to 1. InitLevels.Vol is not that but the level FL Studio makes of it: (11^(velocity / 100) - 1) / 10, which is 1 at the usual velocity of 100 and 2.05 at the hardest, 128.
    // Until 1.15 it was taken for the velocity itself: every note from 100 up was as hard as can be and a soft one far too soft. A sound saved then keeps that.
    static float velocityOf(float level) { return std::clamp(std::log1p(10 * std::max(level, 0.f)) / (1.28f * std::log(11.f)), 0.f, 1.f); }
    float strengthOf(float level) const { return ins.velocities ? velocityOf(level) : std::clamp(level, 0.f, 1.f); }
    VoiceInput input(const TLevelParams& f, float velocity) { VoiceInput i; i.velocity = velocity; i.pitchCents = kC5 + f.Pitch; i.modX = f.FCut; i.modY = f.FRes; fl->ComputeLRVol(i.gainL, i.gainR, f.Pan, f.Vol); return i; }
    void hint(int p) { char val[48], s[128]; formatValue(p, ins.synth.get(p), val, sizeof val); std::snprintf(s, sizeof s, "%s: %s", kParams[p].id, val); fl->OnHint(HostTag, s); }
    void openEditor(void* parent) { if (panel) closeEditor(); panel = Panel::create(parent, *this); EditorHandle = (HWND)panel->window(); }
    void closeEditor() { if (panel) panel->destroy(); panel = nullptr; EditorHandle = 0; }

    TFruityPlugHost* fl; Panel* panel = nullptr;
    std::recursive_mutex m; std::atomic<bool> threadSafe{false}, playing{false}; std::atomic<int> ppq{96};
    Slot v[Synth::kVoices]; float L[kChunk], R[kChunk];
    KnobPickup pickup; ProgramSteps programs; std::atomic<bool> moved[NumParams] = {}, stepped{false};
    Instrument ins;
};

#ifdef _WIN32
extern "C" __declspec(dllexport) TFruityPlug* _stdcall CreatePlugInstance(TFruityPlugHost* host, TPluginTag tag) { return new FLPlugin(host, tag); }
BOOL WINAPI DllMain(HINSTANCE i, DWORD why, LPVOID) { if (why == DLL_PROCESS_ATTACH) panelModuleInit(i); else if (why == DLL_PROCESS_DETACH) panelModuleExit(i); return TRUE; }
#else
extern "C" __attribute__((visibility("default"))) TFruityPlug* CreatePlugInstance(TFruityPlugHost* host, TPluginTag tag) { return new FLPlugin(host, tag); }
#endif
