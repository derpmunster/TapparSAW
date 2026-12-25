// The fault hunt in FL Studio's place: the whole plugin for FL (fl/NiilBongo_FL.cpp), its window included, with a pretend FL that plays, stops, drops
// notes, automates, saves, opens and renders whenever it likes, and a player who can't leave the window alone. It looks for what monkey.cpp looks for,
// and for what FL would trip over: a voice that is never given back or given back twice, a note's data read after its end (every note has memory of its
// own, freed with it), sound past the end of a buffer, a value or a note outside its range, other names in its piano roll than the pads have, a call
// while the kit is locked, a project that is not the same after opening and saving.
// The project has one to four NiilBongos, which come and go, each with its window open or not; they play into the same mixer tracks.
// flmonkey <seed> <steps> <folder of its own> [two]: with "two", notes and sound come from a thread of their own, as in FL; such a run can't be repeated.
#include "Desk.h"
#include <atomic>
#include <thread>
#include "niilbongo/fl/NiilBongo_FL.cpp"
#include "fp_plugclass.cpp"

static std::vector<TFruityPlug*> plugs; static thread_local TFruityPlug* plug = nullptr; static bool two = false; static std::atomic<bool> done{false}; // the channels of the project, and the one that is used now
static Drums& drums(TFruityPlug* p) { return static_cast<FLDrums*>(p)->drums(); }
static Paper* windowOf(TFruityPlug* p) { return (Paper*)(intptr_t)p->EditorHandle; }
static void turnTo(TFruityPlug* p) { plug = p; Paper::last = windowOf(p); } // the player goes to another channel
struct Turn { TFruityPlug* const was = plug; Turn() { plug = plugs[pick((int)plugs.size())]; } ~Turn() { plug = was; } }; // the mixer's side does something in any of them
static std::recursive_mutex mix; // FL's own lock: notes begin and end inside it, and so does the sound
using Mix = std::lock_guard<std::recursive_mutex>;

struct Note { TVoiceHandle handle; std::unique_ptr<TVoiceParams> says; TFruityPlug* of; bool let = false; };
static std::map<intptr_t, Note> notes; static intptr_t tags = 0; // the notes FL plays now, by the tag it gave each
struct Roll { TFruityPlug* of = nullptr; std::string name[128]; void read() { for (int k = 0; k < 128; ++k) { char t[256]; of->GetName(FPN_Semitone, k, 0, t); if (!two) name[k] = t; } } }; static std::map<TPluginTag, Roll> rolls; static int channels = 0; // the names that FL's piano roll shows for each channel: read when the channel comes, and whenever FL hears that they have changed
static void unlocked(TPluginTag tag) { // FL may save the project or ask for names whenever it is told something, so the kit can't be locked then
    const auto it = two ? rolls.end() : rolls.find(tag); if (it == rolls.end()) return; std::mutex& m = drums(it->second.of).edit; if (m.try_lock()) m.unlock(); else fault("FL is told something while the kit is locked"); }
static bool bare = false; /* an FL that has no lines of its own for a knob's menu */ static double beats = 0; static std::atomic<bool> playing{false}; static int tracks = 16; static std::map<int, std::vector<float>> track; static void* rendering = nullptr; /* the buffer FL asks to be filled right now */ static std::map<TPluginTag, uint32_t> sides; // the tracks each channel said it plays on

struct FL : TFruityPlugHost {
    intptr_t _stdcall Dispatcher(TPluginTag tag, intptr_t id, intptr_t index, intptr_t value) override {
        unlocked(tag); static TParamMenuEntry e[4] = {{(char*)"Edit events", 0}, {(char*)"-", 0}, {(char*)"Create automation clip", FHP_Disabled}, {(char*)"Link to controller...", FHP_Checked}};
        if (id == FHD_GetParamMenuEntry) { if (index < 0 || index >= kNumParams) fault("a menu for a parameter that doesn't exist"); return value < 4 && !bare ? (intptr_t)&e[value] : 0; }
        if (id == FHD_NamesChanged && value == FPN_Semitone) if (const auto it = rolls.find(tag); it != rolls.end()) it->second.read();
        if (id == FHD_GetMixingTime && index == 0) { auto* t = (TFPTime*)value; t->t = t->t2 = beats; }
        if (id == 73) { uint32_t& s = sides[tag]; if (index < 1 || index >= kOutputs || value < 0 || value > 1 || (s >> index & 1) == (uint32_t)value) fault("FL is told wrongly which mixer tracks the pads play on"); else s ^= 1u << index; } // FHD_RegisterSideOutput
        if (id == FHD_AddNotesToPR) { const auto* np = (const TNotesParams*)value; note("  %d notes to the piano roll", np->Count);
            for (int i = 0; i < np->Count; ++i) { const TNoteParams& n = np->NoteParams[i]; float vol; std::memcpy(&vol, &n.Vol, 4); if (n.Position < 0 || n.Length <= 0 || n.Note < 0 || n.Note > 131 || !(vol >= 0 && vol <= 1) || n.Pan < -64 || n.Pan > 64) { fault("a note that FL can't take is sent to the piano roll"); break; } } }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag tag, int p, int v) override { unlocked(tag); if (p < 0 || p >= kNumParams || v < 0 || v > 65536) fault("FL is told a parameter or a value that doesn't exist"); }
    void _stdcall OnHint(TPluginTag tag, char* s) override { unlocked(tag); if (!s || std::strlen(s) > 250) fault("a hint FL can't show"); }
    void _stdcall ComputeLRVol_Old(float&, float&, int, float) override {}
    void _stdcall Voice_Release(intptr_t) override {}
    void _stdcall Voice_Kill(intptr_t tag, BOOL handleToo) override { Mix l(mix); const auto it = notes.find(tag); if (it == notes.end()) { fault("a voice is given back that FL doesn't have"); return; } Note n = std::move(it->second); notes.erase(it); if (n.of != plug) fault("a channel gives back a voice of another"); if (handleToo) n.of->Voice_Kill(n.handle); }
    int _stdcall Voice_ProcessEvent(intptr_t, intptr_t, intptr_t, intptr_t) override { return 0; }
    void _stdcall LockMix() override { mix.lock(); } void _stdcall UnlockMix() override { mix.unlock(); }
    void _stdcall MIDIOut_Delayed(TPluginTag, intptr_t) override {} void _stdcall MIDIOut(TPluginTag, intptr_t) override {}
    void _stdcall AddWave_32FM_32FS_Ramp(void*, void*, int, float, float, float&, float&) override {}
    void _stdcall AddWave_32FS_32FS_Ramp(void*, void*, int, float, float, float&, float&) override {}
    bool _stdcall LoadSample(TSampleHandle&, char*, PWaveFormatExtensible, int) override { return false; }
    void* _stdcall GetSampleData(TSampleHandle, int&) override { return nullptr; } void _stdcall CloseSample(TSampleHandle) override {}
    int _stdcall GetSongMixingTime() override { return 0; } double _stdcall GetSongMixingTime_A() override { return 0; } double _stdcall GetSongPlayingTime() override { return 0; }
    void _stdcall OnControllerChanged(TPluginTag, intptr_t, intptr_t) override {} void* _stdcall GetSendBuffer(intptr_t) override { return nullptr; }
    void _stdcall PlugMsg_Delayed(TPluginTag, intptr_t) override {} void _stdcall PlugMsg_Kill(TPluginTag, intptr_t) override {}
    void _stdcall GetSampleInfo(TSampleHandle, PSampleInfo) override {} void _stdcall DistWave_32FM(int, int, void*, int, float, float, float) override {}
    void* _stdcall GetMixBuffer(int) override { return rendering; } // as in FL Studio 2026
    void* _stdcall GetInsBuffer(TPluginTag tag, int n) override { if (!rendering || tag != plug->HostTag) fault("a mixer track is asked for while FL wants no sound, or for another channel"); if (n < 1) fault("a mixer track before the channel's own"); return n <= tracks ? track[n].data() : nullptr; }
    bool _stdcall PromptEdit(int, int, char*, char*, int&) override { return false; } void _stdcall SuspendOutput() override {} void _stdcall ResumeOutput() override {}
    void _stdcall GetSampleRegion(TSampleHandle, int, PSampleRegion) override {}
    void _stdcall ComputeLRVol(float& l, float& r, float pan, float vol) override { l = vol * std::cos((1 + pan) * .7853982f); r = vol * std::sin((1 + pan) * .7853982f); }
    void _stdcall LockPlugin(TPluginTag) override {} void _stdcall UnlockPlugin(TPluginTag) override {}
    void _stdcall LockMix_Shared_Old() override {} void _stdcall UnlockMix_Shared_Old() override {}
    void _stdcall GetInBuffer(TPluginTag, intptr_t, PIOBuffer) override {} void _stdcall GetOutBuffer(TPluginTag, intptr_t, PIOBuffer) override {}
    TOutVoiceHandle _stdcall TriggerOutputVoice(TVoiceParams*, intptr_t, intptr_t) override { return -1; } void _stdcall OutputVoice_Release(TOutVoiceHandle) override {}
    void _stdcall OutputVoice_Kill(TOutVoiceHandle) override {} int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, intptr_t, intptr_t, intptr_t) override { return 0; }
} fl;

// A project file in memory. FL reads and writes it through this
struct Tape : IStream {
    std::vector<uint8_t> v; size_t at = 0;
    HRESULT Read(void* p, ULONG n, ULONG* got) override { const size_t k = std::min((size_t)n, v.size() - std::min(at, v.size())); if (k) std::memcpy(p, v.data() + at, k); at += k; if (got) *got = (ULONG)k; return 0; }
    HRESULT Write(const void* p, ULONG n, ULONG* put) override { v.insert(v.end(), (const uint8_t*)p, (const uint8_t*)p + n); if (put) *put = n; return 0; }
    void QueryInterface() override {} ULONG AddRef() override { return 1; } ULONG Release() override { return 1; } HRESULT Seek(LARGE_INTEGER, DWORD, ULARGE_INTEGER*) override { return 1; } HRESULT SetSize(ULARGE_INTEGER) override { return 1; }
    HRESULT CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return 1; } HRESULT Commit(DWORD) override { return 1; } HRESULT Revert() override { return 1; } HRESULT LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return 1; }
    HRESULT UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return 1; } HRESULT Stat(void*, DWORD) override { return 1; } HRESULT Clone(IStream**) override { return 1; }
};
static std::vector<std::vector<uint8_t>> projects;

// ---- the mixer's side: notes, sound, automation
static intptr_t someNote() { auto it = notes.begin(); std::advance(it, pick((int)notes.size())); return it->first; }
static void strike() {
    Mix l(mix); if (notes.size() > 300) return; auto p = std::make_unique<TVoiceParams>(); std::memset(p.get(), 0, sizeof *p); const float key = chance(.85f) ? kFirstNote + pick(64) : pick(132);
    p->InitLevels.Pitch = 100 * key + (chance(.1f) ? 100 * unit() - 50 : 0); p->InitLevels.Vol = chance(.1f) ? 0 : 2.05f * unit(); p->InitLevels.Pan = chance(.7f) ? 0 : 2 * unit() - 1; p->FinalLevels = p->InitLevels; p->FinalLevels.Pitch += 2400 * unit() - 7200; p->FinalLevels.Vol *= unit();
    const intptr_t tag = ++tags; TVoiceParams* says = p.get(); const TVoiceHandle h = plug->TriggerVoice(says, tag); if (h == FVH_Null) return; notes[tag] = {h, std::move(p), plug}; }
static void letGo() { Mix l(mix); if (notes.empty()) return; Note& n = notes[someNote()]; if (n.let) return; n.let = true; n.of->Voice_Release(n.handle); }
static void drop() { Mix l(mix); if (notes.empty()) return; const intptr_t tag = someNote(); const Note& n = notes[tag]; n.of->Voice_Kill(n.handle); notes.erase(tag); } // FL forgets a note without letting go of it first
static void sound() {
    Mix l(mix); Turn back; const int n = chance(.03f) ? 0 : chance(.1f) ? 1 + pick(5000) : chance(.5f) ? 512 : 1 + pick(1200); bool fine = true; for (int i = 1; i <= tracks; ++i) track[i].assign((size_t)n * 2, 0.f);
    for (auto& v : notes) { auto& f = v.second.says->FinalLevels; if (chance(.2f)) f.Vol = 2.05f * unit(); if (chance(.1f)) f.Pan = 2 * unit() - 1; if (chance(.1f)) f.Pitch += 100 * unit() - 50; } // the channel's knobs reach into every note
    for (TFruityPlug* p : plugs) { plug = p; std::vector<float> out((size_t)n * 2, 0.f); int length = n; rendering = out.data(); p->Gen_Render((PWAV32FS)out.data(), length); rendering = nullptr; if (length != n) fault("the length of a render is changed"); for (float x : out) fine &= std::isfinite(x) && std::fabs(x) < 1000; }
    if (playing) beats += n / 48000. * 2; for (auto& t : track) for (float x : t.second) fine &= std::isfinite(x) && std::fabs(x) < 1000; if (!fine) fault("the sound is broken");
}
static int bits(float x) { int i; std::memcpy(&i, &x, 4); return i; }
static void mixer() { // one thing the mixer's thread does
    Mix l(mix); Turn now; const int a = pick(40);
    if (a < 9) for (int i = chance(.04f) ? 1 + pick(200) : 1 + pick(4); i > 0; --i) strike();
    else if (a < 17) for (int i = 1 + pick(3); i > 0; --i) letGo();
    else if (a < 19) drop();
    else if (a < 31) sound();
    else if (a == 31) { const int bpm = bits(10 + 512 * unit()); for (TFruityPlug* p : plugs) p->ProcessEvent(FPE_Tempo, bpm, 0); }
    else if (a == 32) { const int e = pick(8); plug->ProcessEvent(e, e == FPE_MIDI_Vol ? pick(128) : e == FPE_MIDI_Pitch ? pick(9600) - 4800 : pick(128), e == FPE_MIDI_Vol ? bits(unit()) : e == FPE_MIDI_Pan ? pick(129) - 64 : 0); }
    else if (a == 33) { playing = chance(.6f); if (chance(.5f)) beats = chance(.3f) ? 0 : 64 * unit(); for (TFruityPlug* p : plugs) { p->Dispatcher(FPD_SetPlaying, 0, playing); p->Dispatcher(FPD_SongPosChanged, 0, 0); } }
    else if (a == 34) { TTimeSigInfo t{1 + pick(64), 1 + pick(16), 24 * (1 + pick(40))}; plug->Dispatcher(FPD_SetTimeSig, 0, (intptr_t)&t); }
    else if (a < 38 && chance(.2f)) { const int p = pick(kNumParams + 4) - 2, v = plug->ProcessParam(p, pick(65537), REC_GetValue | (chance(.2f) ? REC_ShowHint : 0)), kind = (int)plug->Dispatcher(FPD_GetParamInfo, p, 0); // FL asks where a knob stands
        if (p >= 0 && p < kNumParams && ((!two && std::abs(v - drums(plug).get(p) * 65536) > 1) || v < 0 || v > 65536 || !(kind & PI_CantInterpolate) != !paramField(p).steps)) fault("FL is told another value than the knob has"); }
    else if (a < 38) { const int p = pick(kNumParams + 4) - 2; const int v = plug->ProcessParam(p, chance(.05f) ? pick(200000) - 60000 : pick(65537), REC_UpdateValue | (chance(.3f) ? REC_GetValue : 0) | (chance(.2f) ? REC_ShowHint : 0)); (void)v; }
    else if (a == 38) { int m = (chance(.3f) ? 0xC0 : 0x80 + 16 * pick(7)) | pick(16) | pick(128) << 8 | pick(128) << 16; if (chance(.1f)) plug->MIDIIn(m); if (int panic = 0xB0 | 120 << 8; chance(.1f)) plug->MIDIIn(panic); plug->Dispatcher(FPD_MIDIIn, 0, m); }
    else { plug->NewTick(); plug->MIDITick(); if (chance(.1f)) plug->Dispatcher(FPD_Flush, 0, 0); if (chance(.2f)) plug->Dispatcher(FPD_KillAVoice, 0, 0); }
}
static void outside() { // what FL and the clock do by themselves, a menu open or not
    if (!two) diskNow(); // (a thread of its own may be writing the report)
    const int a = pick(10); if (a >= 5) { if (!two) mixer(); return; }
    TFruityPlug* const p = chance(.5f) ? plug : plugs[pick((int)plugs.size())]; Paper* const w = windowOf(p); if (a == 4) { if (w) w->paint(); return; } // also in the windows that nobody uses now
    now += 15 + pick(chance(.1f) ? 5000 : 40); if (w) w->to.onTimer(); p->Idle_Public();
    if (!two && chance(.05f)) { const bool all = chance(.5f); note("FL's mixer is changed%s", all ? ", and FL has forgotten which tracks the pads play on" : ""); if (all) sides[p->HostTag] = 0; p->Dispatcher(FPD_RoutingChanged, 0, all ? 2 : 1); }
}

// ---- the main thread's side: the window, projects, presets
static void open(const std::vector<uint8_t>& v) { Tape t; t.v = v; plug->SaveRestoreState(&t, 0); }
static std::vector<uint8_t> save(TFruityPlug* p) { Tape t; p->SaveRestoreState(&t, 1); return t.v; }
static void shut() { plug->Dispatcher(FPD_ShowEditor, 0, 0); if (plug->EditorHandle) fault("FL is not told that the window is closed"); }
static void another() { // a new channel: empty, or a copy of the one in use
    note("FL adds a NiilBongo"); const TPluginTag tag = (TPluginTag)(1000 + ++channels); TFruityPlug* const p = CreatePlugInstance(&fl, tag); p->Dispatcher(FPD_SetSampleRate, 0, 48000); if (plug && chance(.5f)) { Tape t; t.v = save(plug); p->SaveRestoreState(&t, 0); } else p->Dispatcher(FPD_SetPreset, pick(kNumFactoryKits), 0);
    Mix l(mix); rolls[tag].of = p; rolls[tag].read(); plugs.push_back(p); turnTo(p);
}
static void away() { // the channel in use is deleted, its notes first
    note("FL deletes a NiilBongo"); Mix l(mix); for (auto it = notes.begin(); it != notes.end();) if (it->second.of == plug) { plug->Voice_Kill(it->second.handle); it = notes.erase(it); } else ++it;
    plugs.erase(std::find(plugs.begin(), plugs.end(), plug)); rolls.erase(plug->HostTag); sides.erase(plug->HostTag); plug->DestroyObject(); if (Paper::last) fault("the window is still there after the plugin"); if (!plugs.empty()) turnTo(plugs[pick((int)plugs.size())]);
}
static void act() {
    if (plugs.size() > 1 && chance(.1f)) turnTo(plugs[pick((int)plugs.size())]);
    const int a = pick(100);
    if (a < 45) { hands(); after(); }
    else if (a < 48) { const bool on = chance(.8f); note("FL %s the window", on ? "opens" : "closes"); plug->Dispatcher(FPD_ShowEditor, 0, on ? 0x1234 : 0); if (on != (plug->EditorHandle != 0)) fault("FL is not told where the window is"); if (on && Paper::last) Paper::last->paint(); }
    else if (a < 51) { note("FL saves the project"); projects.push_back(save(plug)); if (projects.size() > 6) projects.erase(projects.begin()); }
    else if (a < 53 && !projects.empty()) { note("FL opens a project"); open(projects[pick((int)projects.size())]); }
    else if (a == 53 && !projects.empty()) { note("FL opens a damaged project"); auto v = projects[pick((int)projects.size())]; const int how = pick(3); if (how == 0) v.resize(pick((int)v.size())); else if (how == 1) for (int i = 1 + pick(30); i > 0; --i) v[pick((int)v.size())] = (uint8_t)g(); else v.insert(v.begin() + pick((int)v.size()), 1 + pick(40), (uint8_t)g()); open(v); }
    else if (a == 54 && !projects.empty()) { note("a second NiilBongo opens the same project"); const auto& v = projects[pick((int)projects.size())]; TFruityPlug* other = CreatePlugInstance(&fl, 77); Tape t; t.v = v; other->SaveRestoreState(&t, 0); const auto once = save(other); t = Tape(); t.v = once; other->SaveRestoreState(&t, 0); if (save(other) != once) fault("a project is not the same after opening and saving it"); other->DestroyObject(); sides.erase(77); }
    else if (a == 55) { const int k = pick(kNumFactoryKits + 2) - 1; note("FL picks preset %d", k); plug->Dispatcher(FPD_SetPreset, k, 0); }
    else if (a == 56) { static const int r[] = {44100, 48000, 88200, 96000, 176400, 192000, 0}; const int x = r[pick(7)]; note("FL plays at %d Hz", x); plug->Dispatcher(FPD_SetSampleRate, 0, x); plug->Dispatcher(FPD_SetBlockSize, 0, 512); const bool file = chance(.25f); plug->Dispatcher(FPD_ProcessMode, 0, file ? PM_HQ_NonRealtime | PM_IsRendering : PM_Normal); if (file) note("FL renders a file"); }
    else if (a < 60) { char s[300]; std::memset(s, 'x', sizeof s); const int kind = pick(11), i = pick(chance(.1f) ? 2000 : 500) - 5; plug->GetName(kind, i, chance(.1f) ? pick(200000) - 60000 : pick(65537), s); if (!std::memchr(s, 0, 256)) fault("a name longer than FL has room for"); plug->GetName(kind, i, 0, nullptr); }
    else if (a == 62) { if (plugs.size() < 4 && (plugs.size() < 2 || chance(.6f))) another(); else away(); }
    else if (a == 60) plug->Dispatcher(FPD_SetFocus, 0, pick(2)); else if (a == 61) plug->Dispatcher(pick(2) ? FPD_SetEnabled : FPD_ProjLoaded, 0, pick(2));
    else if (a == 63) { note("FL opens a project of an older version"); auto v = older(drums(plug)); if (chance(.3f)) { const int32_t mark[2] = {0x31544F4E, pick(4)}; v.insert(v.end(), (const uint8_t*)mark, (const uint8_t*)(mark + 2)); } const int32_t size = (int32_t)v.size(); v.insert(v.begin(), (const uint8_t*)&size, (const uint8_t*)(&size + 1));
        open(v); projects.push_back(save(plug)); if (projects.size() > 6) projects.erase(projects.begin()); bare = chance(.3f); }
    else for (int i = 1 + pick(12); i > 0; --i) { if (two || chance(.15f)) outside(); else mixer(); }
    if (two && chance(.3f)) std::this_thread::sleep_for(std::chrono::microseconds(pick(400)));
}

int main(int argc, char** argv) {
    seed = argc > 1 ? (uint32_t)std::strtoul(argv[1], nullptr, 10) : 1; const long steps = argc > 2 ? std::atol(argv[2]) : 3000; home = argc > 3 ? argv[3] : "/tmp/niilbongo-monkey/home"; two = argc > 4 && !std::strcmp(argv[4], "two"); g.seed(seed);
    filesOnTheDesk(); tracks = pick(2) ? 16 : pick(17); fl.Flags = 0; another(); if (!plug || !plug->Info || plug->Info->NumParams != kNumParams) { fault("the plugin doesn't start"); return 1; }
    plug->Dispatcher(FPD_ShowEditor, 0, 0x1234);
    std::thread other; if (two) other = std::thread([] { g.seed(seed + 1000); while (!done) mixer(); });
    for (; step < steps && faults < 3; ++step) { act();
        for (TFruityPlug* p : plugs) { Drums& d = drums(p); if (two) { std::lock_guard<std::mutex> l(d.edit); if (!sane(d.kit)) fault("a knob is out of its range"); continue; }
            if (!d.edit.try_lock()) { fault("the lock was not given back"); faults = 3; break; } d.edit.unlock(); if (!sane(d.kit)) { fault("a knob is out of its range"); switchKit(d, factoryKit(0)); } grooveKept(d);
            uint32_t uses = 0; for (const Pad& q : d.kit.pad) if (!q.empty()) uses |= 1u << (int)std::lround(q.fx.output); if (sides[p->HostTag] != (uses & ~1u)) { char t[160]; std::snprintf(t, sizeof t, "FL thinks the pads play on tracks %x, and it is %x", sides[p->HostTag], uses & ~1u); fault(t); sides[p->HostTag] = 0; p->Dispatcher(FPD_RoutingChanged, 0, 2); }
            Roll& r = rolls[p->HostTag]; for (int k = 0; k < 128; ++k) if (r.name[k] != keyName(d.kit, k)) { char t[160]; std::snprintf(t, sizeof t, "FL's piano roll shows \"%s\" on key %d, and it is \"%s\"", r.name[k].c_str(), k, keyName(d.kit, k)); fault(t); r.read(); break; } } }
    done = true; if (other.joinable()) other.join(); if (full) { full = false; disk(false); }
    note("the end: every note is let go"); { Mix l(mix); for (auto& n : notes) if (!n.second.let) { n.second.let = true; n.second.of->Voice_Release(n.second.handle); } } sound(); sound(); if (!notes.empty()) { char t[80]; std::snprintf(t, sizeof t, "%d voices were never given back to FL", (int)notes.size()); fault(t); }
    while (!plugs.empty()) away(); if (Paper::here) fault("a window is still there after the plugins"); std::printf("seed %u: %ld steps, %d notes, %ld drawing calls, %d faults\n", seed, step, (int)tags, Gdiplus::drawn, faults); return faults != 0;
}
