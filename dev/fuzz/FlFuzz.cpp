// The FL Studio version in the hands of a careless host: blocks of any size, voices let go and killed in any order, handles that never were, levels far outside their range, knobs and questions with numbers that make no sense,
// projects cut short or damaged, and the window opened, clicked and closed meanwhile, all while another thread asks for sound. No screen, as in PanelFuzz.cpp. Every sample must be a number.
//   FlFuzz <sessions> <seed> [seconds in a session]      dev/fuzz/hosts.sh builds and runs it. Files go to $HOME/Documents, so give it a HOME of its own.
#define main windowMain
#include "PanelFuzz.cpp" // a window, menus, files and questions that are not there
#undef main
#include "Hand.h"
#include <cstdlib>
#define private public
#include "fl/TapparSAW_FL.cpp"
#undef private

struct Studio : TFruityPlugHost { // what FL Studio does, as far as TapparSAW asks for it
    static constexpr int kNotes = 160; struct Held { TVoiceParams* p = nullptr; TVoiceHandle h = 0; }; Held held[kNotes]; std::recursive_mutex mix; FLPlugin* plug = nullptr; double beats = 0; long changes = 0, killed = 0; bool entries = true;
    void over(Held& n) { delete n.p; n = {}; } // from here on nobody may look at the note's levels any more: the memory checker sees it
    intptr_t _stdcall Dispatcher(TPluginTag, intptr_t id, intptr_t index, intptr_t value) override {
        static TParamMenuEntry e[5] = {{(char*)"Edit events", 0}, {(char*)"-", 0}, {(char*)"Cr\xC3\xA9" "er un clip d'automation", 0}, {(char*)"Verkn\xFCpfen", FHP_Disabled}, {(char*)"\xE5\x88\x9B\xE5\xBB\xBA\xE8\x87\xAA\xE5\x8A\xA8\xE5\x8C\x96\xE5\x89\xAA\xE8\xBE\x91", FHP_Checked}};
        if (id == FHD_GetParamMenuEntry) return entries && value < 5 ? (intptr_t)&e[value] : 0; if (id == FHD_GetMixingTime && index == 0) ((TFPTime*)value)->t = ((TFPTime*)value)->t2 = beats;
        if (id == FHD_AddNotesToPR) { const auto* np = (const TNotesParams*)value; for (int i = 0; i < np->Count; ++i) { const auto& n = np->NoteParams[i]; if (n.Length < 1 || n.Position < 0 || n.Note < 0 || n.Note > 131) { printf("FAIL  a note %d at %d, %d long, for the piano roll\n", n.Note, n.Position, n.Length); std::abort(); } } }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag, int p, int v) override { ++changes; if (p < 0 || p >= NumParams || v < 0 || v > 65536) { printf("FAIL  knob %d is said to be at %d\n", p, v); std::abort(); } }
    void _stdcall OnHint(TPluginTag, char* t) override { if (!t || std::strlen(t) > 200) { printf("FAIL  a hint without an end\n"); std::abort(); } }
    void _stdcall Voice_Kill(intptr_t s, BOOL k) override { std::lock_guard<std::recursive_mutex> l(mix); if (s < 1 || s > kNotes || !held[s - 1].p) { printf("FAIL  the end of a note that is not there: %ld\n", (long)s); std::abort(); } ++killed; Held& n = held[s - 1]; if (k) plug->Voice_Kill(n.h); over(n); }
    void _stdcall ComputeLRVol(float& l, float& r, float pan, float vol) override { l = vol * std::min(1.f, 1 - pan); r = vol * std::min(1.f, 1 + pan); }
    void _stdcall LockMix_Shared_Old() override {} void _stdcall UnlockMix_Shared_Old() override {}
    // what TapparSAW never asks for
    void _stdcall ComputeLRVol_Old(float&, float&, int, float) override {} void _stdcall Voice_Release(intptr_t) override {} int _stdcall Voice_ProcessEvent(intptr_t, intptr_t, intptr_t, intptr_t) override { return 0; } void _stdcall LockMix() override {} void _stdcall UnlockMix() override {}
    void _stdcall MIDIOut_Delayed(TPluginTag, intptr_t) override {} void _stdcall MIDIOut(TPluginTag, intptr_t) override {} void _stdcall AddWave_32FM_32FS_Ramp(void*, void*, int, float, float, float&, float&) override {} void _stdcall AddWave_32FS_32FS_Ramp(void*, void*, int, float, float, float&, float&) override {}
    bool _stdcall LoadSample(TSampleHandle&, char*, PWaveFormatExtensible, int) override { return false; } void* _stdcall GetSampleData(TSampleHandle, int&) override { return nullptr; } void _stdcall CloseSample(TSampleHandle) override {}
    int _stdcall GetSongMixingTime() override { return 0; } double _stdcall GetSongMixingTime_A() override { return 0; } double _stdcall GetSongPlayingTime() override { return 0; } void _stdcall OnControllerChanged(TPluginTag, intptr_t, intptr_t) override {} void* _stdcall GetSendBuffer(intptr_t) override { return nullptr; }
    void _stdcall PlugMsg_Delayed(TPluginTag, intptr_t) override {} void _stdcall PlugMsg_Kill(TPluginTag, intptr_t) override {} void _stdcall GetSampleInfo(TSampleHandle, PSampleInfo) override {} void _stdcall DistWave_32FM(int, int, void*, int, float, float, float) override {}
    void* _stdcall GetMixBuffer(int) override { return nullptr; } void* _stdcall GetInsBuffer(TPluginTag, int) override { return nullptr; } bool _stdcall PromptEdit(int, int, char*, char*, int&) override { return false; } void _stdcall SuspendOutput() override {} void _stdcall ResumeOutput() override {}
    void _stdcall GetSampleRegion(TSampleHandle, int, PSampleRegion) override {} void _stdcall LockPlugin(TPluginTag) override {} void _stdcall UnlockPlugin(TPluginTag) override {} void _stdcall GetInBuffer(TPluginTag, intptr_t, PIOBuffer) override {} void _stdcall GetOutBuffer(TPluginTag, intptr_t, PIOBuffer) override {}
    TOutVoiceHandle _stdcall TriggerOutputVoice(TVoiceParams*, intptr_t, intptr_t) override { return -1; } void _stdcall OutputVoice_Release(TOutVoiceHandle) override {} void _stdcall OutputVoice_Kill(TOutVoiceHandle) override {} int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, intptr_t, intptr_t, intptr_t) override { return 0; }
};
struct Stream : IStream { // a project's piece that belongs to this channel
    std::vector<uint8_t> d; size_t at = 0; bool full = false; void QueryInterface() override {} ULONG AddRef() override { return 1; } ULONG Release() override { return 1; }
    HRESULT Read(void* to, ULONG n, ULONG* got) override { const size_t k = std::min((size_t)n, d.size() - at); if (k) std::memcpy(to, d.data() + at, k); at += k; if (got) *got = (ULONG)k; return S_OK; }
    HRESULT Write(const void* from, ULONG n, ULONG* done) override { if (full) { if (done) *done = 0; return 1; } d.insert(d.end(), (const uint8_t*)from, (const uint8_t*)from + n); if (done) *done = n; return S_OK; }
    HRESULT Seek(LARGE_INTEGER, DWORD, ULARGE_INTEGER*) override { return S_OK; } HRESULT SetSize(ULARGE_INTEGER) override { return S_OK; } HRESULT CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return S_OK; } HRESULT Commit(DWORD) override { return S_OK; } HRESULT Revert() override { return S_OK; }
    HRESULT LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return S_OK; } HRESULT UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return S_OK; } HRESULT Stat(void*, DWORD) override { return S_OK; } HRESULT Clone(IStream**) override { return S_OK; }
};

static std::atomic<long> blocks{0}, notes{0};
static void levels(TLevelParams& l, Dice& d) { l.Pan = d.one(20) ? d.f() * 6 - 3 : d.f() * 2 - 1; l.Vol = d.one(20) ? d.f() * 12 : d.f(); l.Pitch = d.one(20) ? d.f() * 60000 - 30000 : d.f() * 7200 - 3600; l.FCut = d.one(20) ? d.f() * 8 - 4 : d.one(2) ? 0 : d.f() * 2 - 1; l.FRes = d.one(20) ? d.f() * 8 - 4 : d.one(2) ? 0 : d.f() * 2 - 1; }
static void press(Studio& f, Dice& d) { // a note, as FL starts it: its levels stay where they are until FL has heard that it is over
    std::lock_guard<std::recursive_mutex> l(f.mix); for (int k = 0; k < Studio::kNotes; ++k) if (!f.held[k].p) { auto* p = new TVoiceParams; levels(p->InitLevels, d); levels(p->FinalLevels, d); f.held[k].p = p; const TVoiceHandle h = f.plug->TriggerVoice(p, k + 1); f.held[k].h = h; if (h <= 0) f.over(f.held[k]); ++notes; return; }
}
static void letGo(Studio& f, Dice& d) { // released, killed, or a handle that never was
    std::lock_guard<std::recursive_mutex> l(f.mix); if (d.one(20)) { const TVoiceHandle h = (TVoiceHandle)(d.one(2) ? (int)d.u() : -d.n(3)); for (auto& n : f.held) if (n.p && n.h == h) return; if (h < 1 || h > Synth::kVoices) { f.plug->Voice_Release(h); f.plug->Voice_Kill(h); } return; }
    auto& n = f.held[d.n(Studio::kNotes)]; if (!n.p) return; if (d.one(5)) { f.plug->Voice_Kill(n.h); f.over(n); } else f.plug->Voice_Release(n.h);
}
static void sound(Studio& f, Dice& d, std::atomic<int>& bad) {
    for (int k = d.one(30) ? d.n(70) : d.n(3); k > 0; --k) press(f, d); for (int k = d.one(30) ? d.n(200) : d.n(4); k > 0; --k) letGo(f, d); { std::lock_guard<std::recursive_mutex> l(f.mix); for (auto& n : f.held) if (n.p && d.one(8)) levels(n.p->FinalLevels, d); }
    int n = d.one(15) ? 0 : d.one(20) ? d.n(9000) : 1 + d.n(d.one(4) ? 1500 : 256); const int asked = n; std::unique_ptr<float[]> room(new float[n * 2 + 1]); float* out = room.get() + 1; for (int i = 0; i < n * 2; ++i) out[i] = 0; // up to the very end of its memory
    f.beats = d.one(60) ? odd(d) : d.one(80) ? d.n(500) : f.beats + n * 120. / 60 / 48000; f.plug->Gen_Render((PWAV32FS)out, n); ++blocks; if (n < 0 || n > asked) { printf("FAIL  %d samples of %d\n", n, asked); ++bad; }
    if (Synth::rescued.exchange(0)) { printf("FAIL  a sample that is no number inside the engine\n"); ++bad; } for (int i = 0; i < n * 2; ++i) if (!(std::fabs(out[i]) <= 4)) { printf("FAIL  %g at sample %d of %d\n", out[i], i / 2, n); ++bad; return; }
}

int main(int argc, char** argv) {
    const int sessions = argc > 1 ? atoi(argv[1]) : 6; const uint32_t seed = argc > 2 ? (uint32_t)atoi(argv[2]) : 1u; const double seconds = argc > 3 ? atof(argv[3]) : 6; home = getenv("HOME") ? getenv("HOME") : "/tmp";
    for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); std::atomic<int> bad{0}; long asked = 0, states = 0, windows = 0; canClose = false;
    for (int r = 0; r < sessions && !bad; ++r) {
        dice.s = seed * 7919u + (uint32_t)r * 104729u + 1; Dice& d = dice; kept.clear(); auto fl = std::make_unique<Studio>(); FLPlugin* p = new FLPlugin(fl.get(), 1); fl->plug = p; std::mutex audio; std::atomic<bool> stop{false}; p->Dispatcher(FPD_SetSampleRate, 0, 48000);
        std::thread t([&, s = d.u() | 1] { Dice a{s}; while (!stop && !bad) { { std::lock_guard<std::mutex> l(audio); for (int k = 0; k < 8; ++k) sound(*fl, a, bad); } std::this_thread::sleep_for(std::chrono::microseconds(200)); } });
        bool open = false; const auto until = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds); Stream saved; p->SaveRestoreState(&saved, 1);
        while (std::chrono::steady_clock::now() < until && !bad) {
            ++asked; now += (uint32_t)d.n(60); fl->entries = !d.one(9);
            switch (d.n(12)) {
            case 0: case 1: { const int k = d.one(20) ? (int)d.u() : d.n(NumParams), v = d.one(5) ? (int)d.u() : d.n(65537); const int got = p->ProcessParam(k, v, d.one(4) ? (int)d.u() : REC_UpdateValue | REC_FromMIDI); if (k >= 0 && k < NumParams && d.one(3)) { const int at = p->ProcessParam(k, v, REC_GetValue); if (at < 0 || at > 65536) { printf("FAIL  knob %d at %d\n", k, at); ++bad; } } (void)got; break; }
            case 2: { std::unique_ptr<char[]> s(new char[256]); std::memset(s.get(), 'x', 256); p->GetName(d.one(5) ? (int)d.u() : d.n(10), d.one(5) ? (int)d.u() : d.n(NumParams + 2), d.one(4) ? (int)d.u() : d.n(65537), s.get()); if (!std::memchr(s.get(), 0, 256)) { printf("FAIL  a name without an end\n"); ++bad; } break; }
            case 3: { Stream s; s.full = d.one(20); p->SaveRestoreState(&s, 1); if (!s.full && d.one(3)) saved = s; ++states; break; }
            case 4: { Stream s = saved; s.at = 0; if (d.one(2) && !s.d.empty()) { if (d.one(3)) s.d.resize(d.n((int)s.d.size())); for (int k = d.n(6); k > 0 && !s.d.empty(); --k) s.d[d.n((int)s.d.size())] = (uint8_t)d.u(); } p->SaveRestoreState(&s, 0); ++states; break; }
            case 5: p->Idle_Public(); break;
            case 6: { int m = d.one(4) ? (int)d.u() : (0xB0 | d.n(128) << 8 | d.n(128) << 16); p->MIDIIn(m); break; }
            case 7: { TTimeSigInfo sig{d.n(9), d.n(9), d.one(9) ? (int)d.u() : 96}; const intptr_t id = d.one(4) ? (intptr_t)d.u() : d.n(60); // the ones whose value is a place in memory get one
                if (id == FPD_ShowEditor) break; if (id == FPD_SetTimeSig) p->Dispatcher(id, 0, d.one(9) ? 0 : (intptr_t)&sig); else if (id == FPD_SetSampleRate) { if (d.one(20)) { std::lock_guard<std::mutex> l(audio); p->Dispatcher(id, 0, (const intptr_t[]){44100, 48000, 96000, 192000, 0, -5, 1, 1 << 30}[d.n(8)]); } } else p->Dispatcher(id, d.one(2) ? d.n(NumParams + 3) : (int)d.u(), d.one(2) ? d.n(2) : (int)d.u()); break; }
            case 8: { const float bpm = d.one(9) ? (float)odd(d) : 60 + d.n(140); int v; std::memcpy(&v, &bpm, 4); p->ProcessEvent(d.one(9) ? (int)d.u() : FPE_Tempo, v, 0); break; }
            case 9: if (!open && d.one(4)) { int there = 0; p->Dispatcher(FPD_ShowEditor, 0, (intptr_t)&there); open = true; ++windows; } else if (open && d.one(60)) { p->Dispatcher(FPD_ShowEditor, 0, 0); open = false; } break;
            default: hand(d);
            }
        }
        stop = true; t.join(); { std::lock_guard<std::recursive_mutex> l(fl->mix); for (auto& n : fl->held) if (n.p) { if (d.one(2)) p->Voice_Kill(n.h); fl->over(n); } } if (d.one(2)) p->Dispatcher(FPD_ShowEditor, 0, 0); p->DestroyObject(); // FL takes its notes back, sometimes without a word
        if (bad) printf("      seed %u, session %d\n", seed, r);
    }
    printf("FL   seed %u: %d sessions, %ld blocks, %ld notes, %ld questions, %ld projects, %ld windows, %d failed\n", seed, sessions, blocks.load(), notes.load(), asked, states, windows, bad.load()); return bad ? 1 : 0;
}
