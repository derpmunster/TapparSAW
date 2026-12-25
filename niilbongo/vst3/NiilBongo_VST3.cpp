// VST3 version of NiilBongo. Component and controller are one object, so the window can reach the drums directly.
// It has the main stereo output and sixteen more. A pad's Output plays on its own output once the host has
// switched that output on, and on the main one until then.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstcontextmenu.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/main/moduleinit.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "../engine/Factory.h"
#include "../engine/KitSwitch.h"
#include "../ui/DrumPanel.h"
#include <chrono>
#include <mutex>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kUID(0xFDD78CC9, 0xD999436C, 0xAACBF327, 0x4BAAEF2D); // NiilBongo's own. Never change: projects find the plugin by it
enum : UnitID { kMasterUnit = 1, kBankUnit = 2 }; // kBankUnit + 0 to 3
constexpr ParamID kKitParam = nb::kAggroParam + 1; // the factory kits as a program list, after the saved parameters: a controller's Next and Previous (program) buttons step through them
constexpr ParamID kFxId = kKitParam + 1; // 1.0.8: the FX state came after the kit list, so its id is one past the engine's number
// 1.0.11: the Touch knobs follow the FX state, so they too are one past the engine's number
static ParamID vid(int p) { return p >= nb::kFxParam ? (ParamID)p + 1 : (ParamID)p; }
static int pid(ParamID id) { return id >= kFxId && id < (ParamID)nb::kNumParams + 1 ? (int)id - 1 : id < (ParamID)nb::kAggroParam + 1 ? (int)id : -1; }

#if SMTG_OS_WINDOWS
extern void* moduleHandle;
static ModuleInitializer gInit([] { panelModuleInit(moduleHandle); });
static ModuleTerminator gExit([] { panelModuleExit(moduleHandle); });
#endif

class DrumParam : public Parameter {
public:
    explicit DrumParam(int p) {
        const nb::SoundField& f = nb::paramField(p);
        UString(info.title, str16BufferSize(String128)).fromAscii(nb::paramName(p).c_str());
        info.id = vid(p); info.flags = ParameterInfo::kCanAutomate; info.stepCount = f.steps;
        info.unitId = p < nb::kNumMaster || p >= nb::kAggroParam ? kMasterUnit : kBankUnit + (p - nb::kNumMaster) / nb::kPadParams / nb::kPadsPerBank; // hosts that show units list the pads bank by bank
        info.defaultNormalizedValue = nb::toNorm(f, nb::paramDefault(p));
        setNormalized(info.defaultNormalizedValue);
    }
    void toString(ParamValue v, String128 s) const override {
        char t[64]; const int p = pid(info.id); nb::formatParam(p, nb::fromNorm(nb::paramField(p), (float)v), t, sizeof t);
        UString(s, str16BufferSize(String128)).fromAscii(t);
    }
    bool fromString(const TChar* s, ParamValue& v) const override { // "1.2 kHz", "-3", "35 %"
        char t[128]; UString(const_cast<TChar*>(s), 128).toAscii(t, 128);
        const int p = pid(info.id); float real; if (!nb::parseParam(p, t, real, nb::fromNorm(nb::paramField(p), (float)getNormalized()))) return false;
        v = nb::toNorm(nb::paramField(p), real); return true;
    }
    OBJ_METHODS(DrumParam, Parameter)
};

class Plugin : public SingleComponentEffect, public DrumHost {
public:
    static FUnknown* make(void*) { return (IAudioProcessor*)new Plugin; }

    tresult PLUGIN_API initialize(FUnknown* ctx) override {
        const tresult r = SingleComponentEffect::initialize(ctx); if (r != kResultOk) return r;
        processContextRequirements.needTempo().needTransportState().needProjectTimeMusic().needCycleMusic(); // 1.0.14: a host may leave out what a plugin doesn't ask for (VST 3.7), and until then NiilBongo asked for nothing: the groove would not go with the song there, nor the echo with its tempo. 1.0.15: and where the song loops
        addEventInput(STR16("Notes"), 16);
        addAudioOutput(STR16("Main"), SpeakerArr::kStereo);
        for (int o = 1; o < nb::kOutputs; ++o) { String128 name; title(name, "Out %d", o); addAudioOutput(name, SpeakerArr::kStereo, kMain, 0); } // off until the host switches them on
        addUnit(new Unit(STR16("Root"), kRootUnitId, kNoParentUnitId, kKitParam));
        { auto* list = new ProgramList(STR16("Kit"), kKitParam, kRootUnitId); for (int p = 0; p < nb::kHostKits; ++p) { String128 name; UString(name, str16BufferSize(String128)).fromAscii(nb::kFactoryKits[nb::hostKitAt(p)].name); list->addProgram(name); }
          addProgramList(list); parameters.addParameter(list->getParameter()); } addUnit(new Unit(STR16("Master"), kMasterUnit, kRootUnitId));
        for (int b = 0; b < nb::kBanks; ++b) { String128 name; title(name, "Bank %c", 'A' + b); addUnit(new Unit(name, kBankUnit + b, kRootUnitId)); }
        for (int i = 0; i < nb::kNumParams; ++i) parameters.addParameter(new DrumParam(i));
        for (int i = 0; i < nb::kOutputs * 2; ++i) outs[i] = buf[i];
        { std::lock_guard<std::mutex> g(d.edit); d.kit = nb::factoryKit(0); } names.changed(d); // the names that the host reads first
        sync();
        return kResultOk;
    }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement*, int32 nIn, SpeakerArrangement* out, int32 nOut) override {
        if (nIn != 0 || nOut < 1 || nOut > nb::kOutputs) return kResultFalse;
        for (int32 i = 0; i < nOut; ++i) if (out[i] != SpeakerArr::kStereo) return kResultFalse;
        return kResultTrue;
    }
    tresult PLUGIN_API activateBus(MediaType type, BusDirection dir, int32 index, TBool state) override {
        if (type == kAudio && dir == kOutput && index >= 0 && index < nb::kOutputs) { Lock l(m); active[index] = state != 0; }
        return SingleComponentEffect::activateBus(type, dir, index, state);
    }
    tresult PLUGIN_API canProcessSampleSize(int32 s) override { return s == kSample32 ? kResultTrue : kResultFalse; }
    uint32 PLUGIN_API getLatencySamples() override { return (uint32)d.latency(); } // 1.0.4: the limiter's 1.5 ms, so the host puts the drums on the grid
    uint32 PLUGIN_API getTailSamples() override { return kInfiniteTail; } // 1.0.14: until then 12 seconds. A host may stop asking a silent plugin for sound once its tail is over, Cubase and Nuendo do unless told otherwise, and nothing from the host announces a click on a pad or a groove started in the window
    tresult PLUGIN_API setupProcessing(ProcessSetup& s) override {
        const uint32 was = getLatencySamples(); { Lock l(m); rate = s.sampleRate; d.setSampleRate(s.sampleRate); d.offline = s.processMode == kOffline; }
        if (componentHandler && getLatencySamples() != was) componentHandler->restartComponent(kLatencyChanged); // 1.0.14: only when it has changed. A host may set everything up anew because of it, and would never come to an end
        return SingleComponentEffect::setupProcessing(s);
    }
    tresult PLUGIN_API setActive(TBool on) override { if (!on) { Lock l(m); d.flush(); } return SingleComponentEffect::setActive(on); }

    // A knob's automation within a block (1.0.15): the points of a line that begins at the value the knob has, one sample before the block; that is how VST3 hands it over.
    // Until then only the last point was read, and it counted from the block's first sample: a drawn sweep went in steps as long as the host's blocks, up to a block too early.
    struct Line {
        IParamValueQueue* q; ParamID id; int32 k, count, at, was; float from, to; bool glides;
        bool open() const { return k < count; }
        void next() { was = at; from = to; ParamValue v = to; while (++k < count && (q->getPoint(k, at, v) != kResultOk || !std::isfinite(v))) {} if (open()) to = (float)v; }
        float value(int pos) const { return open() ? from + (to - from) * ((float)pos - (float)was) / ((float)at - (float)was) : from; }
    };
    static constexpr int kLines = nb::kNumParams + 1, kPiece = 64; // a knob that moves is set anew every 64 samples, and at every note
    Line lines[kLines]; uint32_t blocks = 1, movedIn[nb::kNumParams] = {};
    static bool glides(int p) { return p >= 0 && !nb::paramField(p).steps && p != nb::kTouchParam + nb::THumanize && p != nb::kTouchParam + nb::TGhosts; } // those two write the whole groove anew
    void turn(ParamID id, float v) { if (pid(id) >= 0) d.setByHost(pid(id), v); else if (const int k = kitOf(v); k != listed) pick(k); } // the window redraws by itself. A kit that another thread is bringing in is no work for this one
    // 1.0.15: the notes that are down, for hosts that number them: then a note's end ends its own hit, also when the next note on that pad has begun. Without
    // numbers (-1), or with one that is still in use on the same pad, it lets every hit of the pad go, as a MIDI keyboard does.
    struct Down { int32 id = -1; int pitch = 0; int64_t hit = -1; } down[128]; int nextDown = 0;
    Down* held(int32 id, int pitch) { if (id >= 0) for (Down& x : down) if (x.id == id && x.pitch == pitch) return &x; return nullptr; }
    void play(const Event& e) {
        const bool on = e.type == Event::kNoteOnEvent && e.noteOn.velocity > 0; if (!on && e.type != Event::kNoteOffEvent && e.type != Event::kNoteOnEvent) return;
        const int pitch = e.type == Event::kNoteOffEvent ? e.noteOff.pitch : e.noteOn.pitch; const int32 id = e.type == Event::kNoteOffEvent ? e.noteOff.noteId : e.noteOn.noteId; Down* const was = held(id, pitch);
        if (on) { const uint32_t hit = d.tapNote(pitch, e.noteOn.velocity, 0, true, std::isfinite(e.noteOn.tuning) ? e.noteOn.tuning / 100 : 0.f); /* played at the start of the next render call */ if (was) was->hit = -1; else if (id >= 0) down[nextDown++ % 128] = {id, pitch, (int64_t)hit}; }
        else { if (was && was->hit >= 0) d.releaseNote(pitch, (uint32_t)was->hit); else d.releaseNote(pitch); /* let go: a long sound fades out sooner */ if (was) *was = {}; }
    }
    tresult PLUGIN_API process(ProcessData& data) override {
        Lock l(m); const int total = data.numSamples > 0 ? (int)data.numSamples : 0; int moving = 0; ++blocks; ran = clock();
        if (fresh > 0) { fresh -= std::max(total, 64); opened = clock(); } const bool own = justOpened() && !(data.processContext && (data.processContext->state & ProcessContext::kPlaying)); // a kit that the host sends now is its own idea
        if (data.inputParameterChanges) for (int rank = 0; rank < 3; ++rank) for (int32 i = 0, n = data.inputParameterChanges->getParameterCount(); i < n; ++i) if (auto* q = data.inputParameterChanges->getParameterData(i)) {
            Line x{q, q->getParameterId(), -1, q->getPointCount(), -1}; const int p = pid(x.id); if (p < 0 && (x.id != kKitParam || own)) continue;
            if (rank != (x.id == kKitParam ? 0 : x.id == kFxId ? 1 : 2)) continue; // a kit first, then an FX state, then the knobs: at the same sample a knob goes where it is drawn, not where the kit had it
            x.next(); if (!x.open()) continue; x.was = -1; x.glides = glides(p);
            if (x.glides) { x.from = d.get(p); if (x.count == 1 && x.at <= 0 && movedIn[p] == blocks - 1) x.at = total - 1; movedIn[p] = blocks; } // a host that sends one value for each block: as long as they keep coming, the knob arrives at the block's end
            if (moving < kLines) lines[moving++] = x; else { while (x.open()) x.next(); turn(x.id, x.from); }
        }
        if (data.processContext && (data.processContext->state & ProcessContext::kTempoValid)) d.setTempo(data.processContext->tempo);
        const ProcessContext* const c = data.processContext; const bool playing = c && (c->state & ProcessContext::kPlaying) && (c->state & ProcessContext::kProjectTimeMusicValid); d.transport(playing, playing ? c->projectTimeMusic : 0); // where the song is, for the groove
        // 1.0.15: some hosts loop in the middle of a block and only say where the loop begins and ends. The groove goes back there at that very sample; until then it did with the next block, and the loop's first hits were lost
        double loop = 0, wrap = 1e18; if (playing && (c->state & ProcessContext::kCycleValid) && (c->state & ProcessContext::kCycleActive)) { const double beat = 60 / d.tempo() * rate; loop = (c->cycleEndMusic - c->cycleStartMusic) * beat; const double left = (c->cycleEndMusic - c->projectTimeMusic) * beat; if (loop >= 64 && left > .5) wrap = left; } // in samples from the block's start
        // the outputs the host listens to: every buffer it hands over starts out silent
        const int given = data.numOutputs > nb::kOutputs ? 1 : data.numOutputs; // 1.0.15: Carla 2.5.10's own VST3 part counts channels here, 34 of them, and hands over one bus
        float* out[nb::kOutputs][2] = {}; bool loud[nb::kOutputs] = {};
        for (int o = 0; o < given; ++o) {
            AudioBusBuffers& b = data.outputs[o]; if (!b.channelBuffers32) continue;
            bool whole = b.numChannels >= 2; for (int32 c = 0; c < b.numChannels; ++c) { if (b.channelBuffers32[c]) std::fill(b.channelBuffers32[c], b.channelBuffers32[c] + total, 0.f); else whole = false; }
            if (whole && active[o]) { out[o][0] = b.channelBuffers32[0]; out[o][1] = b.channelBuffers32[1]; }
        }
        const int32 count = data.inputEvents ? data.inputEvents->getEventCount() : 0; int32 k = 0; Event e; auto more = [&] { while (k < count && data.inputEvents->getEvent(k, e) != kResultOk) ++k; return k < count; };
        for (int pos = 0;;) { // what is due at this sample, knobs first and then notes, so that a hit starts on its exact sample with the knobs as they stand there; then on to the next thing that happens
            const int due = pos < total ? pos : INT32_MAX; int to = std::min(total, pos + kChunk);
            if (pos < total && wrap < total - .5) { const int at = (int)std::lround(wrap); if (pos >= at) { d.transport(true, c->cycleStartMusic + (pos - wrap) * d.tempo() / 60 / rate); wrap += loop; } else to = std::min(to, at); }
            for (int i = 0; i < moving; ++i) { Line& x = lines[i]; if (!x.open()) continue;
                if (x.glides) { while (x.open() && x.at <= due) x.next(); turn(x.id, x.value(pos)); if (x.open()) to = std::min(to, pos + kPiece); }
                else { while (x.open() && x.at <= due) { x.next(); turn(x.id, x.from); } if (x.open()) to = std::min(to, (int)x.at); } }
            for (; more() && e.sampleOffset <= due; ++k) play(e);
            if (pos >= total) break;
            if (more()) to = std::min(to, (int)e.sampleOffset);
            const int n = to - pos; d.render(outs, nb::kOutputs, n);
            for (int o = 0; o < nb::kOutputs; ++o) {
                const float* L = buf[o * 2]; const float* R = buf[o * 2 + 1];
                bool any = false; for (int i = 0; i < n && !any; ++i) any = L[i] != 0 || R[i] != 0; if (!any) continue;
                const int to2 = out[o][0] ? o : 0; if (!out[to2][0]) continue; // an output that is not switched on: the main one
                for (int i = 0; i < n; ++i) { out[to2][0][pos + i] += L[i]; out[to2][1][pos + i] += R[i]; }
                loud[to2] = true;
            }
            pos = to;
        }
        for (int o = 0; o < given; ++o) { const int32 c = data.outputs[o].numChannels; data.outputs[o].silenceFlags = loud[o] ? 0 : c >= 64 ? ~0ull : (1ull << c) - 1; }
        played += (uint64_t)total; return kResultOk;
    }

    tresult PLUGIN_API getState(IBStream* s) override {
        auto data = nb::saveState(d); const int32_t list[2] = {kListTag, listed}; const auto* b = (const uint8_t*)list; data.insert(data.end(), b, b + sizeof list); IBStreamer w(s, kLittleEndian); // the last 8 bytes, 1.0.14: what the host's list shows
        return w.writeInt32((int32)data.size()) && w.writeRaw(data.data(), (TSize)data.size()) == (TSize)data.size() ? kResultOk : kResultFalse;
    }
    tresult PLUGIN_API setState(IBStream* s) override {
        IBStreamer r(s, kLittleEndian); int32 size = 0; if (!r.readInt32(size) || size <= 0 || size > 1 << 22) return kResultFalse;
        std::vector<uint8_t> data(size); const TSize got = r.readRaw(data.data(), size);
        if (got <= 0 || !nb::loadState(d, data.data(), (size_t)got)) return kResultFalse;
        int32_t list[2] = {}; if (got >= (TSize)sizeof list) std::memcpy(list, data.data() + got - sizeof list, sizeof list); if (list[0] == kListTag && list[1] >= 0 && list[1] < nb::kHostKits) listed = list[1];
        fresh = (int)rate; opened = clock(); sync();
        if (componentHandler) componentHandler->restartComponent(kParamValuesChanged); tellNames();
        return kResultOk;
    }
    tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue v) override { // the host's own list and knobs, and what its automation did
        if (!std::isfinite(v)) return kInvalidArgument;
        if (id != kKitParam && id != kFxId) { if (pid(id) >= 0 && resting() && std::fabs(v - getParamNormalized(id)) > 1e-6) d.set(pid(id), (float)v); return SingleComponentEffect::setParamNormalized(id, v); }
        // A kit or an FX state brings every other value along, so (1.0.14) the host reads them all again, whoever put it in: its list here, or its automation in process, which may have been first
        if (synced == d.revision) { if (id == kKitParam) { if (justOpened()) return kResultOk; pick(kitOf(v)); } else d.setByHost(nb::kFxParam, (float)v); }
        const tresult r = SingleComponentEffect::setParamNormalized(id, v); bool old = synced != d.revision; for (int i = 0; i < nb::kNumParams && !old; ++i) old = std::fabs(getParamNormalized(vid(i)) - d.get(i)) > 1e-4;
        if (old) readAgain(); return r;
    }
    // 1.0.15: the pads' names, for the piano roll of a host that shows them. They are those of the kit that plays, whichever program the host asks about: some only ever ask about the first
    tresult PLUGIN_API hasProgramPitchNames(ProgramListID list, int32 program) override { return list == (ProgramListID)kKitParam && program >= 0 && program < nb::kHostKits ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API getProgramPitchName(ProgramListID list, int32 program, int16 key, String128 name) override {
        name[0] = 0; if (hasProgramPitchNames(list, program) != kResultTrue) return kResultFalse;
        std::string is; { std::lock_guard<std::mutex> g(d.edit); is = nb::keyName(d.kit, key); } letters(name, is.c_str()); return is.empty() ? kResultFalse : kResultTrue;
    }
    // 1.0.15: whose programs a MIDI program change turns: on every channel the kits. Some hosts send none until they are told
    tresult PLUGIN_API getUnitByBus(MediaType type, BusDirection dir, int32 bus, int32 channel, UnitID& unit) override {
        if (type != kEvent || dir != kInput || bus != 0 || channel < 0 || channel > 15) return kResultFalse; unit = kRootUnitId; return kResultTrue;
    }
    tresult PLUGIN_API getParamStringByValue(ParamID id, ParamValue v, String128 s) override { return SingleComponentEffect::getParamStringByValue(id, v >= 0 ? std::min(v, 1.) : 0, s); } // 1.0.14: the SDK's list of kits throws at a value below 0, or at none
    IPlugView* PLUGIN_API createView(FIDString name) override;

    // --- window calls ---
    nb::Drums& drums() override { return d; }
    void beginEdit(int p) override { SingleComponentEffect::beginEdit(vid(p)); }
    void edit(int p, float n) override { d.set(p, n); SingleComponentEffect::setParamNormalized(vid(p), n); performEdit(vid(p), n); told[p] = {n, played, true}; if (p == nb::kFxParam) kitChanged(); }
    void endEdit(int p) override { SingleComponentEffect::endEdit(vid(p)); }
    void stateChanged() override { if (componentHandler2) componentHandler2->setDirty(true); tellNames(); }
    void kitChanged() override { settle(); readAgain(); }
    void resized(int w, int h) override;
    bool paramMenu(int p, PanelWindow& w, int x, int y) override;
    struct View; View* view = nullptr;

    // 1.0.14: Cubase sends an instrument a program of its own accord once it has opened a project, and others do so too. It needn't be the kit the project was saved with, and it would replace your own. So while the
    // song stands a kit from the host counts for nothing in the first second of sound after a project was opened, and for a second behind it, when the same value comes to setParamNormalized. In a song that plays it counts always
    bool justOpened() const { return clock() - opened < 1000; }
    std::atomic<int64_t> opened{-100000}; std::atomic<int> fresh{0}; // ms, and the samples that are left of that first second

    REFCOUNT_METHODS(SingleComponentEffect)

private:
    using Lock = std::lock_guard<std::recursive_mutex>;
    static constexpr int kChunk = 512;
    static void title(String128 name, const char* format, int n) { char t[32]; std::snprintf(t, sizeof t, format, n); UString(name, str16BufferSize(String128)).fromAscii(t); }
    // 1.0.15: a knob turned in the window goes to the host, and from there to the sound with one of the next blocks. A kit that comes in meanwhile (a value typed, and taken by the click on Undo or
    // on the next kit) would get the old kit's value then. So the host is told the new kit's value too, right behind it: for the knobs turned within the last second of sound, however long ago that is
    void settle() { for (int p = 0; p < nb::kNumParams; ++p) if (Told& t = told[p]; t.any) { t.any = false; if (const float v = d.get(p); played - t.at < (uint64_t)rate && std::fabs(v - t.value) > 1e-6f) { beginEdit(p); SingleComponentEffect::setParamNormalized(vid(p), v); performEdit(vid(p), v); endEdit(p); } } }
    void readAgain() { sync(); if (componentHandler) componentHandler->restartComponent(kParamValuesChanged); tellNames(); }
    void tellNames() { if (componentHandler && names.changed(d)) notifyProgramListChange(kKitParam, kAllProgramInvalid); }
    static void letters(String128 to, const char* s) { // a text (UTF-8) as the host wants it (UTF-16). The SDK's own way takes every byte for a letter
        int n = 0; for (int k; n < 126 && (k = nb::letterAt(s)) > 0; s += k) {
            uint32_t c = (uint8_t)*s; if (k > 1) { c &= 0x7F >> k; for (int i = 1; i < k; ++i) c = c << 6 | ((uint8_t)s[i] & 0x3F); }
            if (c > 0xFFFF) { c -= 0x10000; to[n++] = (TChar)(0xD800 | c >> 10); c = 0xDC00 | (c & 0x3FF); } to[n++] = (TChar)c;
        }
        to[n] = 0;
    }
    void sync() { // the host's copy of every value, and the kit that its list shows
        const std::lock_guard<std::mutex> g(picking); synced = d.revision; for (int i = 0; i < nb::kNumParams; ++i) SingleComponentEffect::setParamNormalized(vid(i), d.get(i));
        if (const int f = nb::factoryIndexOf(d.kit); f >= 0 && f < nb::kHostKits) listed = f; // 1.1.0: a kit that the list doesn't have leaves it as it is, as one of your own does
        SingleComponentEffect::setParamNormalized(kKitParam, nb::hostPlaceOf(listed) / double(nb::kHostKits - 1));
    }
    // 1.0.14: some hosts send every value back that they know, after opening a project for one. The kit that the list shows already is no wish for that kit then, and a kit of your own stays in
    // 1.0.15: one at a time. Hosts send the same kit to process and to setParamNormalized at once, and the second one went on before the first had it in: the host was not told to read the new kit's values then
    std::mutex picking;
    void pick(int k) { const std::lock_guard<std::mutex> one(picking); if (listed.exchange(k) == k) return; bool other; { std::lock_guard<std::mutex> g(d.edit); other = k != nb::factoryIndexOf(d.kit); } if (other) nb::switchKit(d, nb::factoryKit(k)); }
    static int kitOf(ParamValue v) { return nb::hostKitAt(std::clamp((int)std::lround(v * (nb::kHostKits - 1)), 0, nb::kHostKits - 1)); }

    // 1.0.15: a host that asks for no sound just now keeps a knob that it turned for the next block. A project saved before that would miss it, so it goes in at once
    bool resting() const { return clock() - ran > 500; } // ms
    static int64_t clock() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    std::atomic<int64_t> ran{-1000};
    static constexpr int32_t kListTag = 0x3154534C; // "LST1"
    std::atomic<int> listed{0}; int synced = -1; // the kit that the host's list shows: the one that is in, or the last factory kit before your own. And the drums' revision when the host last read every value
    nb::KeyNames names; // the pads' names as the host was told last
    struct Told { float value; uint64_t at; bool any; }; Told told[nb::kNumParams] = {}; std::atomic<uint64_t> played{0}; // what the window told the host last, for each knob, and when: in samples of sound since the start
    std::recursive_mutex m; nb::Drums d; double rate = 44100; bool active[nb::kOutputs] = {true};
    float buf[nb::kOutputs * 2][kChunk]; float* outs[nb::kOutputs * 2];
};

#if SMTG_OS_WINDOWS
static const FIDString kWindowType = kPlatformTypeHWND;
#else
static const FIDString kWindowType = kPlatformTypeNSView;
#endif

struct Plugin::View : CPluginView {
    explicit View(Plugin* o) : owner(o) { owner->addRef(); rect = ViewRect(0, 0, w(), h()); }
    ~View() override { close(); owner->release(); }
    void close() { if (panel) panel->destroy(); panel = nullptr; if (owner->view == this) owner->view = nullptr; }
    static int w() { return DrumPanel::width(); }
    static int h() { return DrumPanel::height(); }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override { return t && !std::strcmp(t, kWindowType) ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API attached(void* parent, FIDString t) override {
        if (isPlatformTypeSupported(t) != kResultTrue || panel) return kResultFalse;
        owner->view = this; panel = DrumPanel::create(parent, *owner); return CPluginView::attached(parent, t); // 1.0.14: from here on, not from its making. A host may make a second one only to ask its size
    }
    tresult PLUGIN_API removed() override { close(); return CPluginView::removed(); }
    tresult PLUGIN_API getSize(ViewRect* s) override { if (!s) return kInvalidArgument; *s = ViewRect(0, 0, w(), h()); return kResultTrue; }
    IPlugFrame* getFrame() { return plugFrame; }
    Plugin* owner; DrumPanel* panel = nullptr;
};
IPlugView* PLUGIN_API Plugin::createView(FIDString name) { return name && !std::strcmp(name, ViewType::kEditor) ? new View(this) : nullptr; }
void Plugin::resized(int w, int h) { if (view && view->getFrame()) { ViewRect r(0, 0, w, h); view->getFrame()->resizeView(view, &r); } }

bool Plugin::paramMenu(int p, PanelWindow&, int x, int y) { // the host's own menu, where it has one
    FUnknownPtr<IComponentHandler3> h(componentHandler); if (!h || !view) return false;
    const ParamID id = vid(p); IContextMenu* menu = h->createContextMenu(view, &id); if (!menu) return false;
    const bool ok = menu->popup(x, y) == kResultOk; menu->release(); return ok;
}

BEGIN_FACTORY_DEF("NiilBongo", "", "")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID), PClassInfo::kManyInstances, kVstAudioEffectClass, "NiilBongo", 0, PlugType::kInstrumentDrum, "1.0.15", kVstVersionString, Plugin::make)
END_FACTORY
