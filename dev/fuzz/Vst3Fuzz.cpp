// The VST3 in the hands of a careless host: blocks of any size or none, outputs that are missing, knobs, notes and places in the song with numbers that make no sense, projects cut short or damaged, and the window opened,
// clicked and closed meanwhile, all while another thread asks for sound. No screen, as in PanelFuzz.cpp. Every sample must be a number and no louder than the engine's own limit.
//   Vst3Fuzz <sessions> <seed> [seconds in a session]      dev/fuzz/hosts.sh builds and runs it. Files go to $HOME/Documents, so give it a HOME of its own.
#define main windowMain
#include "PanelFuzz.cpp" // a window, menus, files and questions that are not there
#undef main
#include "Hand.h"
#define private public
#include "vst3/TapparSAW_VST3.cpp"
#undef private
#include "pluginterfaces/base/ibstream.h"
#include <memory>

template <class I> struct Lent : I { tresult PLUGIN_API queryInterface(const TUID, void** o) override { *o = nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 2; } uint32 PLUGIN_API release() override { return 1; } };
static double part(Dice& d) { return d.one(40) ? odd(d) : d.one(6) ? d.n(2) : d.f(); }

struct Queue : Lent<IParamValueQueue> {
    ParamID id = 0; std::vector<std::pair<int32, ParamValue>> p; bool deaf = false;
    ParamID PLUGIN_API getParameterId() override { return id; } int32 PLUGIN_API getPointCount() override { return (int32)p.size() + (deaf ? 2 : 0); }
    tresult PLUGIN_API getPoint(int32 i, int32& at, ParamValue& v) override { if (i < 0 || i >= (int32)p.size() || (deaf && i % 3 == 1)) return kResultFalse; at = p[i].first; v = p[i].second; return kResultOk; }
    tresult PLUGIN_API addPoint(int32 at, ParamValue v, int32& i) override { if (!std::isfinite(v) || v < 0 || v > 1) { printf("FAIL  the host is told %g for knob %u\n", v, id); std::abort(); } i = (int32)p.size(); p.push_back({at, v}); return kResultOk; }
};
struct Changes : Lent<IParameterChanges> {
    std::vector<std::unique_ptr<Queue>> q; int32 more = 0; bool full = false;
    int32 PLUGIN_API getParameterCount() override { return (int32)q.size() + more; } IParamValueQueue* PLUGIN_API getParameterData(int32 i) override { return i >= 0 && i < (int32)q.size() ? q[i].get() : nullptr; }
    IParamValueQueue* PLUGIN_API addParameterData(const ParamID& id, int32& i) override { if (full) return nullptr; i = (int32)q.size(); q.push_back(std::make_unique<Queue>()); q.back()->id = id; return q.back().get(); }
};
struct Events : Lent<IEventList> {
    std::vector<Event> e; bool deaf = false; int32 PLUGIN_API getEventCount() override { return (int32)e.size(); } tresult PLUGIN_API addEvent(Event& x) override { e.push_back(x); return kResultOk; }
    tresult PLUGIN_API getEvent(int32 i, Event& x) override { if (i < 0 || i >= (int32)e.size() || (deaf && i % 4 == 2)) return kResultFalse; x = e[i]; return kResultOk; }
};
struct Stream : Lent<IBStream> {
    std::vector<uint8_t> d; size_t at = 0; bool full = false;
    tresult PLUGIN_API read(void* to, int32 n, int32* got) override { const size_t k = std::min((size_t)std::max(0, n), d.size() - at); if (k) std::memcpy(to, d.data() + at, k); at += k; if (got) *got = (int32)k; return kResultOk; }
    tresult PLUGIN_API write(void* from, int32 n, int32* done) override { if (full) { if (done) *done = 0; return kResultFalse; } d.insert(d.end(), (uint8_t*)from, (uint8_t*)from + n); at = d.size(); if (done) *done = n; return kResultOk; }
    tresult PLUGIN_API seek(int64 p, int32 how, int64* now) override { const int64 to = p + (how == kIBSeekCur ? (int64)at : how == kIBSeekEnd ? (int64)d.size() : 0); at = (size_t)std::clamp<int64>(to, 0, (int64)d.size()); if (now) *now = (int64)at; return kResultOk; }
    tresult PLUGIN_API tell(int64* p) override { *p = (int64)at; return kResultOk; }
};
struct Handler : IComponentHandler, IComponentHandler2 { // answers from inside a call, as hosts do
    Plugin* plug = nullptr; long begun = 0, ended = 0, turned = 0;
    tresult PLUGIN_API queryInterface(const TUID id, void** o) override { *o = nullptr; if (FUnknownPrivate::iidEqual(id, IComponentHandler2::iid)) *o = static_cast<IComponentHandler2*>(this); else if (FUnknownPrivate::iidEqual(id, IComponentHandler::iid) || FUnknownPrivate::iidEqual(id, FUnknown::iid)) *o = static_cast<IComponentHandler*>(this); return *o ? kResultOk : kNoInterface; }
    uint32 PLUGIN_API addRef() override { return 2; } uint32 PLUGIN_API release() override { return 1; }
    tresult PLUGIN_API beginEdit(ParamID) override { ++begun; return kResultOk; } tresult PLUGIN_API endEdit(ParamID) override { ++ended; return kResultOk; }
    tresult PLUGIN_API performEdit(ParamID id, ParamValue v) override { ++turned; if (!std::isfinite(v) || v < 0 || v > 1) { printf("FAIL  the window turns knob %u to %g\n", id, v); std::abort(); } if (id % 3 == 0) plug->setParamNormalized(id, v); return kResultOk; }
    tresult PLUGIN_API restartComponent(int32) override { for (int32 i = 0, n = plug->getParameterCount(); i < n; ++i) { ParameterInfo x; if (plug->getParameterInfo(i, x) == kResultOk) plug->getParamNormalized(x.id); } return kResultOk; }
    tresult PLUGIN_API setDirty(TBool) override { return kResultOk; } tresult PLUGIN_API requestOpenEditor(FIDString) override { return kResultFalse; } tresult PLUGIN_API startGroupEdit() override { return kResultOk; } tresult PLUGIN_API finishGroupEdit() override { return kResultOk; }
};

static std::atomic<long> blocks{0}, notes{0}, turns{0};
static ParamID someId(Dice& d) { return d.one(30) ? (ParamID)d.u() : d.one(8) ? (ParamID)(1000 + d.n(6)) : d.one(6) ? (ParamID)(2000 + d.n(130)) : d.one(5) ? (ParamID)(kFinger + d.n(50)) : (ParamID)d.n(NumParams + 2); }
static void block(Plugin& p, Dice& d, std::atomic<int>& bad) {
    const int n = d.one(12) ? 0 : d.one(20) ? d.n(9000) : 1 + d.n(d.one(4) ? 1500 : 256); auto place = [&] { return d.one(25) ? (int32)d.u() : d.one(10) ? n + d.n(3) : d.n(n + 1); };
    Changes in, out; Events ev; ProcessContext c{}; ProcessData x{}; x.processMode = d.one(10) ? kOffline : kRealtime; x.symbolicSampleSize = kSample32; x.numSamples = d.one(200) ? -d.n(5) : n; out.full = d.one(9);
    if (d.one(3)) for (int k = d.one(12) ? d.n(500) : d.n(6); k > 0; --k) { auto q = std::make_unique<Queue>(); q->id = someId(d); q->deaf = d.one(30); for (int j = d.one(9) ? d.n(60) : 1 + d.n(3); j > 0; --j) q->p.push_back({place(), part(d)}); if (!d.one(12)) std::sort(q->p.begin(), q->p.end(), [](auto& a, auto& b) { return a.first < b.first; }); in.q.push_back(std::move(q)); ++turns; }
    if (d.one(60)) { std::pair<int, int> rpn[3] = {{100, 6}, {101, 0}, {6, d.n(16)}}; std::swap(rpn[d.n(3)], rpn[d.n(3)]); const int32 at = place(); for (auto [cc, v] : rpn) { auto q = std::make_unique<Queue>(); q->id = kCC + cc; q->p.push_back({at, v / 127.}); in.q.push_back(std::move(q)); } } // an MPE controller says so, or takes it back
    in.more = d.one(40) ? 2 : 0; ev.deaf = d.one(40);
    if (d.one(4)) for (int k = d.one(20) ? d.n(200) : d.n(5); k > 0; --k) {
        Event e; std::memset(&e, 0, sizeof e); e.sampleOffset = place(); e.type = d.one(40) ? (uint16)d.u() : (uint16)(const int[]){Event::kNoteOnEvent, Event::kNoteOnEvent, Event::kNoteOffEvent, Event::kNoteOffEvent, Event::kNoteExpressionValueEvent, Event::kPolyPressureEvent, Event::kDataEvent, Event::kChordEvent}[d.n(8)];
        const int16 key = (int16)(d.one(60) ? d.u() : 24 + d.n(80)), ch = (int16)(d.one(60) ? d.u() : d.n(3)); const int32 id = d.one(2) ? -1 : d.n(40);
        if (e.type == Event::kNoteOnEvent) { e.noteOn.channel = ch; e.noteOn.pitch = key; e.noteOn.velocity = (float)part(d); e.noteOn.tuning = d.one(30) ? (float)odd(d) : d.one(4) ? d.f() * 200 - 100 : 0; e.noteOn.noteId = id; ++notes; }
        else if (e.type == Event::kNoteOffEvent) { e.noteOff.channel = ch; e.noteOff.pitch = key; e.noteOff.noteId = id; }
        else if (e.type == Event::kNoteExpressionValueEvent) { e.noteExpressionValue.typeId = d.one(6) ? d.u() : (const uint32[]){kTuningTypeID, kBrightnessTypeID, kPanTypeID}[d.n(3)]; e.noteExpressionValue.noteId = id; e.noteExpressionValue.value = part(d); }
        else if (e.type == Event::kPolyPressureEvent) { e.polyPressure.channel = ch; e.polyPressure.pitch = key; e.polyPressure.noteId = id; e.polyPressure.pressure = (float)part(d); }
        ev.e.push_back(e);
    }
    if (!d.one(12)) std::stable_sort(ev.e.begin(), ev.e.end(), [](auto& a, auto& b) { return a.sampleOffset < b.sampleOffset; });
    static thread_local double beat = 0; c.state = d.one(30) ? d.u() : ProcessContext::kTempoValid | ProcessContext::kProjectTimeMusicValid | (d.one(5) ? 0 : ProcessContext::kPlaying) | (d.one(3) ? ProcessContext::kCycleActive | ProcessContext::kCycleValid : 0);
    c.tempo = d.one(60) ? odd(d) : 60 + d.n(140); beat = d.one(80) ? (d.one(3) ? odd(d) : d.n(500)) : beat + n * 120. / 60 / 48000; c.projectTimeMusic = beat; c.cycleStartMusic = d.one(60) ? odd(d) : 4; c.cycleEndMusic = d.one(60) ? odd(d) : 4 + d.n(8); c.sampleRate = 48000;
    const int buses = d.one(30) ? d.n(3) : 1, channels = d.one(30) ? (const int[]){0, 1, 6}[d.n(3)] : 2; std::vector<std::vector<float>> room; std::vector<std::unique_ptr<float[]>> exact; std::vector<float*> each; AudioBusBuffers b[2]{};
    for (int k = 0; k < channels * 2; ++k) { exact.emplace_back(new float[n + 1]); each.push_back(exact.back().get() + 1); for (int i = 0; i < n; ++i) each.back()[i] = NAN; } // up to the very end of its memory
    for (int k = 0; k < 2; ++k) { b[k].numChannels = channels; b[k].channelBuffers32 = d.one(50) ? nullptr : each.data() + k * channels; } x.numOutputs = buses; x.outputs = buses ? b : nullptr;
    x.inputParameterChanges = in.q.empty() && d.one(2) ? nullptr : &in; x.outputParameterChanges = d.one(4) ? nullptr : &out; x.inputEvents = ev.e.empty() && d.one(2) ? nullptr : &ev; x.processContext = d.one(9) ? nullptr : &c;
    p.process(x); ++blocks;
    if (Synth::rescued.exchange(0)) { printf("FAIL  a sample that is no number inside the engine\n"); ++bad; }
    if (x.numSamples == n && buses && channels >= 2 && b[0].channelBuffers32) for (int k = 0; k < 2; ++k) for (int i = 0; i < n; ++i) if (!(std::fabs(each[k][i]) <= 4)) { printf("FAIL  %g at sample %d of %d\n", each[k][i], i, n); ++bad; return; }
}

int main(int argc, char** argv) {
    const int sessions = argc > 1 ? atoi(argv[1]) : 6; const uint32_t seed = argc > 2 ? (uint32_t)atoi(argv[2]) : 1u; const double seconds = argc > 3 ? atof(argv[3]) : 6; home = getenv("HOME") ? getenv("HOME") : "/tmp";
    for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); std::atomic<int> bad{0}; long asked = 0, states = 0, windows = 0; canClose = false;
    for (int r = 0; r < sessions && !bad; ++r) {
        dice.s = seed * 7919u + (uint32_t)r * 104729u + 1; Dice& d = dice; kept.clear(); Handler h; Plugin* p = new Plugin; h.plug = p; if (p->initialize(nullptr) != kResultOk) { printf("FAIL  no start\n"); return 1; } p->setComponentHandler(&h);
        std::mutex audio; std::atomic<bool> stop{false}; auto setup = [&] { ProcessSetup s{d.one(8) ? kOffline : kRealtime, kSample32, 1024, (const double[]){44100, 48000, 88200, 96000, 192000, 22050}[d.n(6)]}; p->setProcessing(false); p->setActive(false); p->setupProcessing(s); p->setActive(true); p->setProcessing(true); }; setup();
        std::thread t([&, s = d.u() | 1] { Dice a{s}; while (!stop && !bad) { { std::lock_guard<std::mutex> l(audio); for (int k = 0; k < 8; ++k) block(*p, a, bad); } std::this_thread::sleep_for(std::chrono::microseconds(200)); } });
        IPlugView* view = nullptr; const auto until = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds); Stream saved; p->getState(&saved);
        while (std::chrono::steady_clock::now() < until && !bad) {
            ++asked; now += (uint32_t)d.n(60);
            switch (d.n(12)) {
            case 0: case 1: p->setParamNormalized(someId(d), part(d)); break;
            case 2: { String128 s; const ParamID id = someId(d); if (p->getParamStringByValue(id, part(d), s) == kResultOk) { size_t k = 0; while (k < 128 && s[k]) ++k; if (k == 128) { printf("FAIL  a text without an end\n"); ++bad; } ParamValue v = 0; if (p->getParamValueByString(id, s, v) == kResultOk && !(v >= 0 && v <= 1) && id < NumParams) { printf("FAIL  knob %u reads %g\n", id, v); ++bad; } } break; }
            case 3: { std::unique_ptr<TChar[]> s(new TChar[128]); for (int k = 0; k < 128; ++k) s[k] = (TChar)(d.one(3) ? "0123456789.,-+ekHzms%"[d.n(21)] : 1 + d.n(0xD7FF)); if (d.one(2)) s[d.n(128)] = 0; ParamValue v = 0; const ParamID id = someId(d); if (id >= NumParams) s[127] = 0; if (p->getParamValueByString(id, s.get(), v) == kResultOk && !(v >= 0 && v <= 1) && id < NumParams) { printf("FAIL  a typed text reads %g for knob %u\n", v, id); ++bad; } break; } // the hidden ones are read by Steinberg's own class
            case 4: { Stream s; s.full = d.one(20); if (p->getState(&s) == kResultOk && d.one(3)) saved = s; ++states; break; }
            case 5: { Stream s = saved; s.at = 0; if (d.one(2) && !s.d.empty()) { if (d.one(3)) s.d.resize(d.n((int)s.d.size())); for (int k = d.n(6); k > 0 && !s.d.empty(); --k) s.d[d.n((int)s.d.size())] = (uint8_t)d.u(); } p->setState(&s); ++states; break; }
            case 6: { NoteExpressionTypeInfo i; String128 s; NoteExpressionValue v = 0; p->getNoteExpressionCount(d.n(3), 0); p->getNoteExpressionInfo(d.n(2), 0, d.n(6) - 1, i); const auto id = (NoteExpressionTypeID)(d.one(3) ? d.u() : d.n(6)); if (p->getNoteExpressionStringByValue(0, 0, id, part(d), s) == kResultOk) p->getNoteExpressionValueByString(0, 0, id, s, v); break; }
            case 7: { ParamID id = 0; p->getMidiControllerAssignment(d.n(2), (int16)d.n(16), (CtrlNumber)(d.one(5) ? d.u() : d.n(135)), id); PhysicalUIMap m[4]; for (auto& e : m) e.physicalUITypeID = d.one(3) ? d.u() : (uint32)d.n(4); PhysicalUIMapList l{(uint32)d.n(5), m}; p->getPhysicalUIMapping(d.n(2), 0, l); break; }
            case 8: if (d.one(20)) { std::lock_guard<std::mutex> l(audio); setup(); } break;
            case 9: if (!view && d.one(4)) { view = p->createView(ViewType::kEditor); int there = 0; if (view->attached(&there, kWindowType) != kResultOk) { printf("FAIL  no window\n"); ++bad; } ++windows; } else if (view && d.one(60)) { if (d.one(2)) view->removed(); view->release(); view = nullptr; } break;
            default: hand(d);
            }
        }
        stop = true; t.join(); if (view) { view->removed(); view->release(); } p->setProcessing(false); p->setActive(false); if (p->terminate() != kResultOk) { printf("FAIL  no end\n"); ++bad; } if (h.begun != h.ended) { printf("FAIL  %ld turns begun, %ld ended\n", h.begun, h.ended); ++bad; }
        p->setComponentHandler(nullptr); if (p->release()) { printf("FAIL  somebody still holds the plugin\n"); ++bad; }
        if (bad) printf("      seed %u, session %d\n", seed, r);
    }
    printf("VST3 seed %u: %d sessions, %ld blocks, %ld notes, %ld knobs from the host, %ld questions, %ld projects, %ld windows, %d failed\n", seed, sessions, blocks.load(), notes.load(), turns.load(), asked, states, windows, bad.load()); return bad ? 1 : 0;
}
