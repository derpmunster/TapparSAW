// The fault hunt in a VST3 host's place: the whole VST3 plugin (vst3/NiilBongo_VST3.cpp), its window included, with a pretend host that plays, stops,
// automates, switches outputs and sample rates, saves, opens, shows menus of its own and tells values back whenever it likes, and a player who can't
// leave the window alone. It looks for what monkey.cpp looks for, and for what a host would trip over: sound past the end of a buffer or on an output
// that is off, an output called silent that isn't, an edit of a knob that doesn't exist or never ends, a value that the host shows and NiilBongo
// doesn't have, a change that the host doesn't hear of, other names in its piano roll than the pads have, the host's menu for another knob, a call from
// the thread that makes the sound or while the kit is locked, a wish to start over that never ends, and a project that is not the same after saving and
// opening, also when the host puts back every value it knows.
// vstmonkey <seed> <steps> <folder of its own> [two]: with "two", the sound comes from a thread of its own, as in a host; such a run can't be repeated.
#include "Desk.h"
#include <array>
#include <atomic>
#include <set>
#include <thread>
#include "niilbongo/vst3/NiilBongo_VST3.cpp"
#include "public.sdk/source/common/memorystream.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"

void* moduleHandle = nullptr; // the SDK asks for it; here is no module
using Values = std::vector<std::pair<ParamID, ParamValue>>;
static Plugin* plug = nullptr; static IPlugView* view = nullptr; static bool two = false, simple = false; static std::atomic<bool> done{false}; static const auto player = std::this_thread::get_id();
static std::recursive_mutex audio; using Audio = std::lock_guard<std::recursive_mutex>; // a host never plays a plugin that it is setting up
static ProcessSetup plan{kRealtime, kSample32, 1024, 48000}; static bool on = false, heard[kOutputs] = {true}; // how the host has set it up, and which outputs it listens to
static std::mutex post; static Values toSound, toWindow; // knobs turned in the window on their way to the sound, and automation on its way to the window's side
static std::set<ParamID> ids; static std::map<ParamID, int> begun; static ParamID edited = kNoParamId, asked = kNoParamId; // the knob turned last, and the one that the host's menu was wanted for
static bool told = false, again = false, framed = false; static int menus = 0, frameW = 0, frameH = 0; static long blocks = 0, notes = 0;
static void say(Values& v, ParamID id, ParamValue x) { v.erase(std::remove_if(v.begin(), v.end(), [&](auto& o) { return o.first == id; }), v.end()); v.push_back({id, x}); } // one value for a knob, the last one

struct Menu : IContextMenu {
    uint32 refs = 1; Menu() { ++menus; } virtual ~Menu() { --menus; } tresult PLUGIN_API queryInterface(const TUID, void** o) override { *o = nullptr; return kNoInterface; }
    uint32 PLUGIN_API addRef() override { return ++refs; } uint32 PLUGIN_API release() override { if (--refs) return refs; delete this; return 0; }
    int32 PLUGIN_API getItemCount() override { return 0; } tresult PLUGIN_API getItem(int32, Item&, IContextMenuTarget**) override { return kResultFalse; }
    tresult PLUGIN_API addItem(const Item&, IContextMenuTarget*) override { return kResultOk; } tresult PLUGIN_API removeItem(const Item&, IContextMenuTarget*) override { return kResultOk; }
    tresult PLUGIN_API popup(UCoord, UCoord) override { meanwhile(); if (gone()) return kResultFalse; return chance(.5f) ? kResultOk : kResultFalse; }
};
static std::string roll[128]; // the names that the host's piano roll shows
static void readNames() { // as hosts do: some ask about the program that is in, and some about the first one, whatever is in
    const int program = chance(.5f) ? 0 : pick(kHostKits); for (int k = 0; k < 128; ++k) { String128 t; for (auto& c : t) c = 'x'; const bool named = plug->hasProgramPitchNames(kKitParam, program) == kResultTrue && plug->getProgramPitchName(kKitParam, program, (int16)k, t) == kResultOk; std::string s;
        if (std::find(std::begin(t), std::end(t), 0) == std::end(t)) { fault("a pad's name has no end"); return; }
        for (int i = 0; named && t[i]; ++i) { uint32 c = t[i]; if (c >= 0xD800 && c < 0xDC00 && t[i + 1] >= 0xDC00 && t[i + 1] < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (t[++i] - 0xDC00); else if (c >= 0xD800 && c < 0xE000) fault("half a letter in a pad's name");
            if (c < 0x80) s += (char)c; else { const int more = c < 0x800 ? 1 : c < 0x10000 ? 2 : 3; s += (char)((0xF0 << (3 - more) & 0xFF) | c >> 6 * more); for (int m = more - 1; m >= 0; --m) s += (char)(0x80 | (c >> 6 * m & 0x3F)); } }
        if (!two) roll[k] = s; } }
static struct Host : IComponentHandler, IComponentHandler2, IComponentHandler3, IUnitHandler, IHostApplication, IPlugFrame {
    tresult PLUGIN_API queryInterface(const TUID iid, void** o) override {
        QUERY_INTERFACE(iid, o, IComponentHandler::iid, IComponentHandler) QUERY_INTERFACE(iid, o, IHostApplication::iid, IHostApplication) QUERY_INTERFACE(iid, o, IPlugFrame::iid, IPlugFrame)
        if (!simple) { QUERY_INTERFACE(iid, o, IComponentHandler2::iid, IComponentHandler2) QUERY_INTERFACE(iid, o, IComponentHandler3::iid, IComponentHandler3) QUERY_INTERFACE(iid, o, IUnitHandler::iid, IUnitHandler) } *o = nullptr; return kNoInterface; }
    uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
    void here() { if (std::this_thread::get_id() != player) fault("the host is called from the thread that makes the sound"); if (two || !plug) return; std::mutex& m = plug->drums().edit; if (m.try_lock()) m.unlock(); else fault("the host is told something while the kit is locked"); } // it may save the project then, or ask for names
    void right(ParamID id) { here(); if (!ids.count(id)) fault("the host is told of a knob that doesn't exist"); }
    tresult PLUGIN_API beginEdit(ParamID id) override { right(id); ++begun[id]; edited = id; return kResultOk; }
    tresult PLUGIN_API performEdit(ParamID id, ParamValue v) override { right(id); told = true; if (!(v >= 0 && v <= 1)) fault("the host is told a value outside 0 to 1"); if (begun[id] < 1) fault("a knob is turned without a beginning");
        if (!(std::fabs(plug->getParamNormalized(id) - v) < 1e-6)) fault("the host is told another value than the one it can read"); std::lock_guard<std::mutex> l(post); say(toSound, id, v); return kResultOk; }
    tresult PLUGIN_API endEdit(ParamID id) override { right(id); if (--begun[id] < 0) { fault("an edit ends that never began"); begun[id] = 0; } return kResultOk; }
    tresult PLUGIN_API restartComponent(int32 flags) override { here(); told = true; if (flags & kLatencyChanged) again = true; return kResultOk; }
    tresult PLUGIN_API setDirty(TBool) override { here(); told = true; return kResultOk; } tresult PLUGIN_API requestOpenEditor(FIDString) override { return kResultOk; } tresult PLUGIN_API startGroupEdit() override { return kResultOk; } tresult PLUGIN_API finishGroupEdit() override { return kResultOk; }
    tresult PLUGIN_API notifyUnitSelection(UnitID) override { here(); return kResultOk; } tresult PLUGIN_API notifyProgramListChange(ProgramListID list, int32) override { here(); if (list != (ProgramListID)kKitParam) fault("the host is told of a list that doesn't exist"); readNames(); return kResultOk; }
    IContextMenu* PLUGIN_API createContextMenu(IPlugView* v, const ParamID* id) override { here(); if (!v || v != view) fault("a menu for a window that isn't there"); if (id) { right(*id); asked = *id; } return chance(.1f) ? nullptr : new Menu; }
    tresult PLUGIN_API getName(String128 name) override { UString(name, 128).fromAscii("Pretend host"); return kResultOk; } tresult PLUGIN_API createInstance(TUID, TUID, void** o) override { *o = nullptr; return kResultFalse; }
    tresult PLUGIN_API resizeView(IPlugView* v, ViewRect* r) override { here(); if (v != view || !r) { fault("a new size for a window that isn't there"); return kResultFalse; } frameW = r->getWidth(); frameH = r->getHeight(); return v->onSize(r); }
} host;

// ---- the host's knowledge of the plugin
static Drums& drums() { return plug->drums(); }
static Kit kitNow() { std::lock_guard<std::mutex> l(drums().edit); return drums().kit; }
static Values values() { Values v; for (int32 i = 0; i < plug->getParameterCount(); ++i) { ParameterInfo info; if (plug->getParameterInfo(i, info) != kResultOk) { fault("a knob the host can't ask about"); break; } v.push_back({info.id, plug->getParamNormalized(info.id)}); } return v; }
static std::vector<uint8_t> save(Plugin* p) { MemoryStream s; if (p->getState(&s) != kResultOk) fault("a project can't be saved"); return std::vector<uint8_t>(s.getData(), s.getData() + s.getSize()); }
static bool open(Plugin* p, const std::vector<uint8_t>& v) { MemoryStream s((void*)v.data(), (TSize)v.size()); const bool in = p->setState(&s) == kResultOk; if (in && chance(.6f)) { p->fresh = 0; p->opened = -100000; } /* more often than not some time goes by before anything else */ return in; }
static bool early(bool inSound) { return plug->justOpened() || (inSound && plug->fresh > 0); } // a kit from the host counts for nothing now, unless the song plays: it has just opened a project
static float step1(int p, double v) { const SoundField& f = paramField(p); return toNorm(f, fromNorm(f, (float)v)); } // a value as its knob can show it
static bool alike(const Kit& a, const Kit& b) { // the same kit, give or take the rounding of a knob on its way through the host
    bool same = !std::strcmp(a.name, b.name) && a.kind == b.kind && a.room == b.room; for (int p = 0; p < kNumParams; ++p) same &= std::fabs(toNorm(paramField(p), *paramPtr(const_cast<Kit&>(a), p)) - toNorm(paramField(p), *paramPtr(const_cast<Kit&>(b), p))) < 1e-4f;
    for (int i = 0; i < kPads; ++i) { same &= !std::strcmp(a.pad[i].name, b.pad[i].name); for (int l = 0; l < kLayers; ++l) for (int f = 0; f < Sound::kCount; ++f) same &= a.pad[i].layer[l].f()[f] == b.pad[i].layer[l].f()[f]; }
    return same; }
static void same(const char* when) { // what the host can read is what NiilBongo has
    if (two) return; const Kit k = kitNow(); char t[200];
    for (int p = 0; p < kNumParams; ++p) { const float has = step1(p, toNorm(paramField(p), *paramPtr(const_cast<Kit&>(k), p))), says = step1(p, plug->getParamNormalized(vid(p))); if (!(std::fabs(has - says) < 1e-4f)) { std::snprintf(t, sizeof t, "%s, the host reads %.4f for %s, and it is %.4f", when, says, paramName(p).c_str(), has); fault(t); return; } }
    const int in = factoryIndexOf(k), list = hostKitAt((int)std::lround(plug->getParamNormalized(kKitParam) * (kHostKits - 1))); if (in >= 0 && in < kHostKits && in != list) { std::snprintf(t, sizeof t, "%s, the host's list shows the kit %s, and %s is in", when, kFactoryKits[list].name, k.name); fault(t); }
    if (!simple) for (int key = 0; key < 128; ++key) if (roll[key] != keyName(k, key)) { std::snprintf(t, sizeof t, "%s, the host's piano roll shows \"%s\" on key %d, and it is \"%s\"", when, roll[key].c_str(), key, keyName(k, key)); fault(t); readNames(); return; } }

// ---- the sound's side: notes, automation, buffers
static ParamID someId() { return chance(.03f) ? (ParamID)(chance(.5f) ? g() : (uint32_t)(kNumParams - 2 + pick(8))) : chance(.06f) ? kKitParam : chance(.08f) ? kFxId : vid(pick(kNumParams)); }
static void block(int n, EventList* events, ParameterChanges* changes, ProcessContext* context) { // one call of process. Every buffer is exactly as long as it says, so that a step past its end is seen
    const int count = n == 0 && chance(.5f) ? 0 : chance(.9f) ? kOutputs : 1 + pick(kOutputs); std::vector<std::vector<float>> mem; std::vector<std::array<float*, 2>> at((size_t)count); std::vector<AudioBusBuffers> bus((size_t)count);
    for (int o = 0; o < count; ++o) { const int kind = heard[o] ? 2 : pick(4); // an output that is off may come with both its buffers, with one, with none, or with pointers to nothing
        bus[o].numChannels = kind == 3 ? 2 : kind; bus[o].silenceFlags = chance(.5f) ? 0 : ~0ull; bus[o].channelBuffers32 = kind ? at[o].data() : nullptr; for (int c = 0; c < 2; ++c) { mem.emplace_back((size_t)n, 7.f); at[o][c] = kind == 3 ? nullptr : mem.back().data(); } }
    ProcessData d; d.processMode = plan.processMode; d.symbolicSampleSize = kSample32; d.numSamples = n; d.numOutputs = count; d.outputs = count ? bus.data() : nullptr; d.inputEvents = events; d.inputParameterChanges = changes; d.processContext = context;
    plug->process(d); ++blocks;
    for (int o = 0; o < count; ++o) for (int c = 0; c < bus[o].numChannels; ++c) if (const float* x = at[o][c]) { bool fine = true, quiet = true; for (int i = 0; i < n; ++i) { fine &= std::isfinite(x[i]) && std::fabs(x[i]) < 1000; quiet &= x[i] == 0; }
        if (!fine) fault("the sound is broken"); if (!quiet && bus[o].silenceFlags >> c & 1) fault("an output is called silent that isn't"); if (!quiet && !heard[o]) fault("sound on an output that is off"); }
}
struct Key { int16 pitch; int32 id; }; static std::vector<Key> keys; static int numbers = 0; static int32 lastId = 0; /* how this host numbers its notes: each its own, none, all 0, or carelessly */ static double beats = 0, tempo = 120, loopFrom = 0, loopTo = 4; static bool playing = false, loops = false;
static void mixer() { // the next block, with whatever the host has for it
    Audio l(audio); if (!on) return; const int n = chance(.04f) ? 0 : chance(.08f) ? 1 + pick(6000) : chance(.5f) ? 512 : 1 + pick(1200);
    EventList events(400); const int many = chance(.03f) ? pick(300) : pick(4); int at = 0;
    for (int i = 0; i < many; ++i) { Event e{}; at = std::min(n, at + pick(2 * n / many + 1)); e.sampleOffset = chance(.03f) ? pick(n + 200) - 100 : at; e.ppqPosition = beats; e.flags = chance(.1f) ? Event::kIsLive : 0; const int kind = pick(20); const bool odd = chance(.02f);
        if (kind < 10) { e.type = Event::kNoteOnEvent; e.noteOn.channel = (int16)pick(16); e.noteOn.pitch = (int16)(odd ? pick(65536) - 32768 : chance(.85f) ? kFirstNote + pick(64) : pick(128)); e.noteOn.velocity = odd ? 40 * unit() - 20 : chance(.05f) ? 0 : unit(); e.noteOn.noteId = numbers == 0 ? ++lastId : numbers == 1 ? -1 : numbers == 2 ? 0 : pick(5) - 1; e.noteOn.length = pick(5000); e.noteOn.tuning = 100 * unit() - 50; if (keys.size() < 200) keys.push_back({e.noteOn.pitch, e.noteOn.noteId}); ++notes; }
        else if (kind < 17) { if (keys.empty()) continue; const size_t k = (size_t)pick((int)keys.size()); e.type = Event::kNoteOffEvent; e.noteOff.pitch = keys[k].pitch; e.noteOff.noteId = chance(.03f) ? pick(100) - 50 : keys[k].id; e.noteOff.velocity = unit(); keys.erase(keys.begin() + (long)k); }
        else if (kind == 17) { e.type = Event::kPolyPressureEvent; e.polyPressure.pitch = (int16)pick(128); e.polyPressure.pressure = unit(); }
        else if (kind == 18) { e.type = Event::kNoteExpressionValueEvent; e.noteExpressionValue.typeId = (uint32)pick(6); e.noteExpressionValue.value = unit(); }
        else { static const uint8 bytes[] = {0xF0, 1, 2, 0xF7}; e.type = Event::kDataEvent; e.data.size = sizeof bytes; e.data.type = DataEvent::kMidiSysEx; e.data.bytes = bytes; }
        events.addEvent(e); }
    Values now; { std::lock_guard<std::mutex> p(post); now.swap(toSound); } if (chance(.12f)) for (int i = 1 + pick(5); i > 0; --i) say(now, someId(), unit());
    for (auto& v : now) note("  the sound hears %s = %.4f", v.first == kKitParam ? "the kit list" : pid(v.first) >= 0 ? paramName(pid(v.first)).c_str() : "a knob that doesn't exist", v.second);
    std::vector<int> ends(now.size(), 0); int kitAtLast = INT32_MIN, fxAtLast = INT32_MIN; // where each line ends, and the last kit or FX state: a knob whose line ended before it has the kit's value
    ParameterChanges changes; for (size_t place = 0; place < now.size(); ++place) { const auto& v = now[place]; int32 i, j; if (auto* q = changes.addParameterData(v.first, i)) { const int end = chance(.02f) ? chance(.5f) ? INT32_MAX : n + pick(100) : pick(n + 1); /* a line of a few points, now and then one that began long ago or ends long after the block */
        if (chance(.02f)) q->addPoint(INT32_MIN, unit(), j); for (int m = chance(.4f) ? 1 + pick(6) : 0; m > 0; --m) q->addPoint(pick(std::max(1, std::min(end, n))), unit(), j); q->addPoint(end, v.second, j); ends[place] = end; if (v.first == kKitParam) kitAtLast = std::max(kitAtLast, end); if (v.first == kFxId) fxAtLast = std::max(fxAtLast, end); } }
    const bool junk = chance(.004f); if (junk) for (int i = 1 + pick(4); i > 0; --i) { static const double odd[] = {-1, 2, NAN, INFINITY, -INFINITY, 1e300}; int32 a, b; if (auto* q = changes.addParameterData(someId(), a)) q->addPoint(n, odd[pick(6)], b); }
    if (!now.empty() || junk) told = true; if (chance(.05f)) { playing = !playing; if (chance(.5f)) beats = chance(.3f) ? 0 : chance(.1f) ? -4 : 64 * unit(); } if (chance(.02f)) tempo = 20 + 300 * unit();
    ProcessContext c{}; c.state = (playing ? ProcessContext::kPlaying : 0) | (chance(.95f) ? ProcessContext::kTempoValid : 0) | (chance(.95f) ? ProcessContext::kProjectTimeMusicValid : 0); c.sampleRate = plan.sampleRate; c.tempo = tempo; c.projectTimeMusic = beats;
    if (chance(.005f)) { static const double odd[] = {0, -120, NAN, INFINITY, 1e9, 1e-9}; c.tempo = odd[pick(6)]; c.projectTimeMusic = odd[pick(6)]; } if (playing) beats += n / plan.sampleRate * tempo / 60;
    if (chance(.02f)) { loops = !loops; loopFrom = pick(40) * .25; loopTo = loopFrom + (chance(.1f) ? .01 * unit() : .25 * (1 + pick(40))); } // a loop, that the host goes round in the middle of its blocks, says nothing of, or says nonsense of
    if (loops) { if (chance(.95f)) c.state |= ProcessContext::kCycleValid | ProcessContext::kCycleActive; c.cycleStartMusic = loopFrom; c.cycleEndMusic = loopTo; if (chance(.01f)) { static const double odd[] = {-1e9, NAN, INFINITY, -INFINITY, 1e300, 0}; (chance(.5f) ? c.cycleStartMusic : c.cycleEndMusic) = odd[pick(6)]; } if (playing && beats >= loopTo && loopTo > loopFrom) beats = loopFrom + std::fmod(beats - loopTo, loopTo - loopFrom); }
    const bool says = !chance(.03f); if (early(true) && !(says && playing)) kitAtLast = INT32_MIN; kitAtLast = std::max(kitAtLast, fxAtLast); const int was = drums().revision;
    block(n, chance(.05f) && !events.getEventCount() ? nullptr : &events, now.empty() && !junk && chance(.3f) ? nullptr : &changes, says ? &c : nullptr); if (!two && drums().revision == was) kitAtLast = INT32_MIN; // the kit or the state that is in already brings no values along
    if (!two && !junk) for (size_t i = 0; i < now.size(); ++i) if (const int p = pid(now[i].first); p >= 0 && now[i].first != kFxId && ends[i] >= kitAtLast && !(std::fabs(drums().get(p) - step1(p, now[i].second)) < 1e-4f)) { char t[160]; std::snprintf(t, sizeof t, "the automation says %.4f for %s, and it is %.4f", now[i].second, paramName(p).c_str(), drums().get(p)); fault(t); }
    if (!junk) { std::lock_guard<std::mutex> p(post); for (size_t i = 0; i < now.size(); ++i) if (ends[i] >= kitAtLast || now[i].first == kKitParam || now[i].first == kFxId) say(toWindow, now[i].first, now[i].second); }
    else if (!two) { { std::lock_guard<std::mutex> p(post); toWindow.clear(); } const Kit k = kitNow(); /* values that are no value: the host reads what became of them */ for (int p = 0; p < kNumParams; ++p) plug->SingleComponentEffect::setParamNormalized(vid(p), toNorm(paramField(p), *paramPtr(const_cast<Kit&>(k), p))); plug->setParamNormalized(kFxId, plug->getParamNormalized(kFxId)); }
}
static void tell() { Values now; { std::lock_guard<std::mutex> p(post); now.swap(toWindow); } for (auto& v : now) plug->setParamNormalized(v.first, v.second); } // what the automation did, told to the window's side
static void deliver() { Audio l(audio); Values now; { std::lock_guard<std::mutex> p(post); now.swap(toSound); } if (!on || now.empty()) return; ParameterChanges changes; int32 i, j; for (auto& v : now) if (auto* q = changes.addParameterData(v.first, i)) q->addPoint(0, v.second, j); block(chance(.5f) ? 0 : 64, nullptr, &changes, nullptr); }
static void outside() { // what the host and the clock do by themselves, a menu open or not
    if (!two) diskNow(); // (a thread of its own may be writing the report)
    const int a = pick(10); if (a < 4) { now += 15 + pick(chance(.1f) ? 5000 : 40); if (Paper::last) Paper::last->to.onTimer(); } else if (a < 5) { if (Paper::last) Paper::last->paint(); } else if (!two) { mixer(); tell(); } else tell();
}

// ---- the main thread's side: setting up, the window, projects, the host's own list and knobs
static void setUp(bool fresh) { // switched off and on again, with what the host wants now, for as long as the plugin wishes to start over
    Audio l(audio); again = false;
    for (int i = 0; ; ++i) { if (on) { plug->setProcessing(false); plug->setActive(false); on = false; } if (fresh && plug->setupProcessing(plan) != kResultOk) fault("a sample rate is refused"); for (int o = 0; o < kOutputs; ++o) if (chance(.3f)) plug->activateBus(kAudio, kOutput, o, heard[o]);
        plug->setActive(true); const uint32 late = plug->getLatencySamples(); if (late > plan.sampleRate) fault("an odd latency"); plug->getTailSamples(); plug->setProcessing(true); on = true; if (!again) break; again = false; if (i > 3) { fault("the plugin wishes to start over each time it starts"); break; } }
}
static void close() { if (!view) return; IPlugView* v = view; if (chance(.8f)) v->removed(); if (chance(.7f)) v->setFrame(nullptr); view = nullptr; framed = false; v->release(); if (Paper::last) fault("the window is still there after it was closed"); }
static void show() { if (view) return; view = plug->createView(ViewType::kEditor); if (!view) { fault("no window"); return; } ViewRect r; int32 x = 0; view->getSize(&r); frameW = r.getWidth(); frameH = r.getHeight(); if (frameW != DrumPanel::width() || frameH != DrumPanel::height()) fault("the window isn't as large as it says");
    framed = chance(.95f); if (framed) view->setFrame(&host); if (view->attached(&x, "Somewhere else") == kResultOk) fault("a window in a place it doesn't know"); if (view->attached((void*)0x1234, kWindowType) != kResultOk || !Paper::last) { fault("the window doesn't open"); return; } Paper::last->paint(); }
static void putIn() { void* o = nullptr; IPluginFactory* f = GetPluginFactory(); PClassInfo c; f->getClassInfo(0, &c); if (f->createInstance(c.cid, IComponent::iid, &o) != kResultOk || !o) { fault("the plugin doesn't start"); std::exit(1); } f->release();
    plug = static_cast<Plugin*>((IComponent*)o); if (plug->initialize((IHostApplication*)&host) != kResultOk) fault("the plugin doesn't start"); plug->setComponentHandler(&host); ids.clear(); for (auto& v : values()) if (!ids.insert(v.first).second) fault("two knobs with one number");
    for (int i = 0; i < kOutputs; ++i) { heard[i] = i == 0 || chance(.3f); plug->activateBus(kAudio, kOutput, i, heard[i]); } plug->activateBus(kEvent, kInput, 0, true); keys.clear(); numbers = pick(4); setUp(true); readNames(); same("when the plugin has just been put in"); }
static void takeOut() { const bool windowFirst = chance(.7f); if (windowFirst) close(); { Audio l(audio); if (on) { plug->setProcessing(false); plug->setActive(false); on = false; } plug->setComponentHandler(nullptr); plug->terminate(); plug->release(); if (!windowFirst) close(); plug = nullptr; } if (Paper::last) fault("the window is still there after the plugin"); { std::lock_guard<std::mutex> p(post); toSound.clear(); toWindow.clear(); } begun.clear(); }

struct Project { std::vector<uint8_t> state; Values values; }; static std::deque<Project> projects;
static void tellBack(const Values& all, const char* when) { // some hosts put every value back that they know, after opening a project or whenever the values changed. It must change nothing
    if (two && chance(.5f)) return; const Kit was = kitNow(); const int how = pick(3); note("  the host puts every value back, %s", how == 0 ? "on the window's side" : how == 1 ? "in the sound" : "on both sides"); if (how != 1) for (auto& v : all) plug->setParamNormalized(v.first, v.second);
    if (how != 0) { Audio l(audio); if (on) { ParameterChanges c; int32 i, j; for (auto& v : all) if (auto* q = c.addParameterData(v.first, i)) q->addPoint(0, v.second, j); block(pick(2) ? 0 : 256, nullptr, &c, nullptr); } } if (how == 2) for (auto& v : all) plug->setParamNormalized(v.first, v.second);
    if (!two && !alike(was, kitNow())) { char t[200]; std::snprintf(t, sizeof t, "%s, the host puts back the values it knows, and the kit \"%s\" becomes \"%s\"", when, was.name, kitNow().name); fault(t); } }
static void pickOfList(ParamID id, int place, int places) { // the host's own list, or the buttons of a keyboard: its window's side and the sound are told, one before the other
    const double v = place / double(places - 1); if (std::lround(plug->getParamNormalized(id) * (places - 1)) == place) return; const bool first = chance(.5f), soon = id == kKitParam && early(!first); const Kit was = kitNow(); note("the host picks %s %d%s", id == kFxId ? "FX state" : "kit", place, soon ? ", right after a project was opened" : ""); if (first) plug->setParamNormalized(id, v);
    if (chance(.8f) || !first) { Audio l(audio); if (on) { ParameterChanges c; int32 i, j; if (auto* q = c.addParameterData(id, i)) q->addPoint(0, v, j); block(pick(2) ? 0 : 256, nullptr, &c, nullptr); } } if (!first) plug->setParamNormalized(id, v); if (two) return;
    const Kit k = kitNow(); if (soon) { if (!alike(was, k)) fault("a program that the host sent right after opening a project replaced its kit"); } else if (id == kFxId ? k.fxIndex() != place : factoryIndexOf(k) != kitAt(place)) fault("what the host picked isn't in"); same("after the host picked from its list"); }
static void menuOfAKnob() { // the host's menu belongs to the knob under the mouse, the one that a drag from there turns
    Paper* w = Paper::last; if (!w || simple) return; float x, y; place(x, y); asked = edited = kNoParamId; w->to.onRight(x, y); if (asked == kNoParamId || Paper::last != w) return; const ParamID menu = asked; edited = kNoParamId; const float way = chance(.5f) ? 40.f : -40.f;
    w->to.onDown(x, y, false, false, false); for (int i = 1; i <= 3 && Paper::last == w; ++i) w->to.onMove(x, y + way * i, false); if (Paper::last == w) w->to.onUp(); if (edited == kNoParamId || edited == menu) return;
    char t[200]; std::snprintf(t, sizeof t, "a right click on %s opens the host's menu for %s", paramName(pid(edited)).c_str(), menu == kKitParam ? "the kit list" : paramName(pid(menu)).c_str()); fault(t); }
static void words() { // what the host writes beside a value, and what is typed into its own box
    const ParamID id = someId(); std::unique_ptr<String128[]> s(new String128[1]); for (auto& c : s[0]) c = 'x'; if (plug->getParamStringByValue(id, chance(.05f) ? NAN : 1.4 * unit() - .2, s[0]) == kResultOk && std::find(std::begin(s[0]), std::end(s[0]), 0) == std::end(s[0])) fault("a value's text has no end");
    std::vector<TChar> t; for (wchar_t c : chance(.1f) ? std::wstring((size_t)pick(400), L'9') : someText()) t.push_back((TChar)c); t.push_back(0); ParamValue v = 0; if (plug->getParamValueByString(id, t.data(), v) == kResultOk && !(v >= 0 && v <= 1)) fault("a typed value outside 0 to 1");
    plug->normalizedParamToPlain(id, unit()); plug->plainParamToNormalized(id, 100 * unit()); String128 name; const int32 i = pick(30) - 3; plug->getProgramName(chance(.8f) ? (ProgramListID)kKitParam : pick(9), i, name); plug->hasProgramPitchNames(chance(.8f) ? (ProgramListID)kKitParam : pick(9), i); plug->getProgramPitchName(chance(.8f) ? (ProgramListID)kKitParam : pick(9), i, (int16)(pick(400) - 150), name); ProgramListInfo pl; plug->getProgramListInfo(pick(4) - 1, pl); UnitInfo u; plug->getUnitInfo(pick(9) - 1, u); UnitID in; plug->getUnitByBus(kEvent, kInput, pick(3) - 1, pick(18) - 1, in); BusInfo b; plug->getBusInfo(kAudio, kOutput, pick(20) - 1 < 0 ? 0 : pick(20), b); ParameterInfo pi; plug->getParameterInfo(pick(500) - 20, pi); }
static void otherViews() { note("the host asks for a second window, and lets it go"); IPlugView* v = plug->createView(ViewType::kEditor); ViewRect r; if (v) { v->getSize(&r); v->getSize(nullptr); v->canResize(); v->checkSizeConstraint(&r); v->isPlatformTypeSupported("X"); v->isPlatformTypeSupported(nullptr); v->release(); } if (plug->createView("generic") || plug->createView(nullptr)) fault("a window it doesn't have"); }

static void shut() { close(); }
static void act() {
    const int a = pick(100);
    if (a < 45) { told = two; const auto was = two ? std::vector<uint8_t>() : save(plug); hands(); after(); if (!told && !simple && save(plug) != was) fault("the project changed, and the host wasn't told"); if (view && framed && (frameW != DrumPanel::width() || frameH != DrumPanel::height())) { fault("the window has another size than the host was told"); frameW = DrumPanel::width(); frameH = DrumPanel::height(); } }
    else if (a < 48) { if (view && chance(.3f)) { note("the window closes"); close(); } else { note("the window opens"); show(); } }
    else if (a < 51) { note("the host saves the project"); projects.push_back({save(plug), values()}); if (projects.size() > 6) projects.pop_front(); }
    else if (a < 54 && !projects.empty()) { note("the host opens a project"); const Project p = projects[(size_t)pick((int)projects.size())]; if (!open(plug, p.state)) fault("a project can't be opened"); same("after a project was opened"); if (chance(.6f)) tellBack(p.values, "after opening a project"); }
    else if (a == 54 && !projects.empty()) { note("the host opens a damaged project"); auto v = projects[(size_t)pick((int)projects.size())].state; const int how = pick(4); if (how == 0) v.resize((size_t)pick((int)v.size())); else if (how == 1) for (int i = 1 + pick(30); i > 0; --i) v[(size_t)pick((int)v.size())] = (uint8_t)g(); else if (how == 2) v.insert(v.begin() + pick((int)v.size()), (size_t)(1 + pick(60)), (uint8_t)g()); else for (int i = 0; i < 4; ++i) v[(size_t)i] = (uint8_t)g(); if (open(plug, v)) same("after a damaged project was opened"); }
    else if (a == 55 && !projects.empty()) { note("a second NiilBongo opens the same project"); const auto& v = projects[(size_t)pick((int)projects.size())].state; auto* other = new Plugin; other->initialize((IHostApplication*)&host); if (!open(other, v)) fault("a project can't be opened"); const auto once = save(other); open(other, once); const auto twice = save(other);
        const size_t kit = v.size() - (two ? 8 : 0); /* the last 8 bytes, the kit that the list shows: in two threads it may change a moment before the kit does, and opening puts that right */ size_t at = 0; while (at < kit && at < once.size() && once[at] == v[at]) ++at;
        if (once.size() != v.size() || at < kit || twice != once) { char t[120]; std::snprintf(t, sizeof t, "a project is not the same after opening and saving, from byte %zu of %zu", at, v.size()); fault(t); } other->terminate(); other->release(); }
    else if (a < 58) pickOfList(kKitParam, pick(kNumFactoryKits), kNumFactoryKits); else if (a == 58) pickOfList(kFxId, pick(kFxStates), kFxStates);
    else if (a == 59) { static const double r[] = {44100, 48000, 88200, 96000, 176400, 192000, 32000, 22050, 8000, 384000}; plan.sampleRate = r[pick(chance(.8f) ? 4 : 10)]; plan.maxSamplesPerBlock = 1 << pick(14); plan.processMode = pick(3); note("the host plays at %.0f Hz", plan.sampleRate); setUp(true); }
    else if (a == 60) { note("the host switches outputs"); { Audio l(audio); if (on) { plug->setProcessing(false); plug->setActive(false); on = false; } for (int o = chance(.9f) ? 1 : 0; o < kOutputs; ++o) if (chance(.3f)) { heard[o] = !heard[o]; plug->activateBus(kAudio, kOutput, o, heard[o]); } plug->activateBus(kAudio, kInput, 0, true); plug->activateBus(kAudio, kOutput, 17 + pick(5), true); } setUp(false); }
    else if (a == 61) { SpeakerArrangement s[kOutputs + 3]; for (auto& x : s) x = chance(.9f) ? SpeakerArr::kStereo : SpeakerArr::kMono; Audio l(audio); const int n = pick(kOutputs + 3); bool fine = n > 0 && n <= kOutputs; for (int i = 0; i < n; ++i) fine &= s[i] == SpeakerArr::kStereo; if ((plug->setBusArrangements(nullptr, 0, s, n) == kResultTrue) != fine) fault("an odd answer about outputs"); }
    else if (a < 65) menuOfAKnob(); else if (a < 67) words(); else if (a == 67) otherViews(); else if (a < 70) { tellBack(values(), "in the middle of the work"); same("after every value was put back"); }
    else if (a == 70 && chance(.3f)) { note("the plugin is taken out and put in again"); takeOut(); putIn(); if (chance(.8f)) show(); if (!projects.empty() && chance(.8f)) { const Project p = projects.back(); if (!open(plug, p.state)) fault("a project can't be opened"); same("after a project was opened anew"); if (chance(.7f)) tellBack(p.values, "after opening a project anew"); } }
    else if (a == 71) { note("the host stops for a while"); Audio l(audio); if (on) { plug->setProcessing(false); plug->setActive(false); on = false; } for (int i = pick(6); i > 0; --i) { hands(); after(); } { std::lock_guard<std::mutex> p(post); toSound.clear(); } setUp(chance(.3f)); }
    else if (a == 72) { note("the host opens a project of an older version"); auto v = older(drums()); if (chance(.3f)) { const int32_t list[2] = {0x3154534C /* LST1 */, pick(kNumFactoryKits + 2) - 1}; v.insert(v.end(), (const uint8_t*)list, (const uint8_t*)(list + 2)); } const int32_t size = (int32_t)v.size(); v.insert(v.begin(), (const uint8_t*)&size, (const uint8_t*)(&size + 1));
        if (!open(plug, v)) fault("an older project can't be opened"); same("after an older project was opened"); projects.push_back({save(plug), values()}); if (projects.size() > 6) projects.pop_front(); }
    else for (int i = 1 + pick(12); i > 0; --i) outside();
    deliver(); tell(); if (two && chance(.3f)) std::this_thread::sleep_for(std::chrono::microseconds(pick(400)));
}

int main(int argc, char** argv) {
    seed = argc > 1 ? (uint32_t)std::strtoul(argv[1], nullptr, 10) : 1; const long steps = argc > 2 ? std::atol(argv[2]) : 3000; home = argc > 3 ? argv[3] : "/tmp/niilbongo-monkey/home"; two = argc > 4 && !std::strcmp(argv[4], "two"); simple = seed % 4 == 3; g.seed(seed);
    filesOnTheDesk(); putIn(); show(); std::thread other; if (two) other = std::thread([] { g.seed(seed + 1000); while (!done) { mixer(); std::this_thread::sleep_for(std::chrono::microseconds(100)); } }); // a sound card leaves room between two blocks
    for (; step < steps && faults < 3; ++step) { act(); Drums& d = drums(); if (two) { std::lock_guard<std::mutex> l(d.edit); if (!sane(d.kit)) { fault("a knob is out of its range"); break; } continue; }
        if (!d.edit.try_lock()) { fault("the lock was not given back"); break; } d.edit.unlock(); if (!sane(d.kit)) { fault("a knob is out of its range"); plug->setParamNormalized(kKitParam, .5); } same("after this step"); grooveKept(d);
        for (auto& o : begun) if (o.second) { char t[120]; std::snprintf(t, sizeof t, "the host was not told that an edit of %s ended", paramName(pid(o.first)).c_str()); fault(t); o.second = 0; } }
    done = true; if (other.joinable()) other.join(); if (full) { full = false; disk(false); } note("the end"); takeOut(); if (menus) fault("a menu of the host was never given back");
    std::printf("seed %u: %ld steps, %ld blocks, %ld notes, %ld drawing calls, %d faults\n", seed, step, blocks, notes, Gdiplus::drawn, faults); return faults != 0;
}
