// VST3 version. Component and controller are one object, so the window can reach the synth directly.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstnoteexpression.h"
#include "pluginterfaces/vst/ivstphysicalui.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstcontextmenu.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/main/moduleinit.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "../engine/Fingers.h"
#include "../ui/Controls.h"
#include "../ui/Panel.h"
#include <chrono>
#include <mutex>

using namespace Steinberg;
using namespace Steinberg::Vst;
using engine::Synth;

static const FUID kUID(0x5A1D7C3E, 0x94B24F60, 0xA7E3518C, 0x2F6D09B1); // never change: projects find the plugin by it
enum : ParamID { kBend = 1000, kWheel, kPedal, kProgram, kCC = 2000, kFinger = 2200 }; // kCC + 0 to 127; kFinger + 3 x MIDI channel + bend, slide or pressure, for the channels 2 to 16 (counted from 0)

#if SMTG_OS_WINDOWS
extern void* moduleHandle;
static ModuleInitializer gInit([] { panelModuleInit(moduleHandle); });
static ModuleTerminator gExit([] { panelModuleExit(moduleHandle); });
#endif

class SynthParam : public Parameter {
public:
    SynthParam(int p, const engine::Instrument& i) : ins(i) {
        UString(info.title, str16BufferSize(String128)).fromAscii(engine::kParams[p].id);
        UString(info.shortTitle, str16BufferSize(String128)).fromAscii(engine::kParams[p].label);
        info.id = p; info.flags = ParameterInfo::kCanAutomate; info.unitId = kRootUnitId; listed();
        setNormalized(info.defaultNormalizedValue);
    }
    bool listed() { // as long as the host knows the list: true if that has changed
        const int p = (int)info.id, steps = engine::kParams[p].kind == engine::Kind::Choice ? ins.hostLast[p].load() : 0; const bool other = steps != info.stepCount;
        info.stepCount = steps; info.defaultNormalizedValue = ins.toHost(p, engine::defaultNorm(p)); return other;
    }
    void toString(ParamValue v, String128 s) const override {
        char t[64]; engine::formatValue((int)info.id, ins.fromHost((int)info.id, (float)v), t, sizeof t);
        UString(s, str16BufferSize(String128)).fromAscii(t);
    }
    bool fromString(const TChar* s, ParamValue& v) const override { // "1.2 kHz", "450", "Saw"
        char t[128]; UString(const_cast<TChar*>(s), 128).toAscii(t, 128);
        float n; if (!engine::parseValue((int)info.id, t, n)) return false;
        v = ins.toHost((int)info.id, n); return true;
    }
    const engine::Instrument& ins;
    OBJ_METHODS(SynthParam, Parameter)
};

class Plugin : public SingleComponentEffect, public IMidiMapping, public INoteExpressionController, public INoteExpressionPhysicalUIMapping, public PanelHost {
public:
    static FUnknown* make(void*) { return (IAudioProcessor*)new Plugin; }

    tresult PLUGIN_API initialize(FUnknown* ctx) override {
        const tresult r = SingleComponentEffect::initialize(ctx); if (r != kResultOk) return r;
        addEventInput(STR16("Notes"), 16); addAudioOutput(STR16("Out"), SpeakerArr::kStereo);
        for (int i = 0; i < engine::NumParams; ++i) parameters.addParameter(new SynthParam(i, ins));
        parameters.addParameter(STR16("Pitch Bend"), nullptr, 0, .5, ParameterInfo::kIsHidden, kBend);
        parameters.addParameter(STR16("Mod Wheel"), nullptr, 0, 0, ParameterInfo::kIsHidden, kWheel);
        parameters.addParameter(STR16("Sustain Pedal"), nullptr, 0, 0, ParameterInfo::kIsHidden, kPedal);
        parameters.addParameter(STR16("MIDI Program"), nullptr, 127, 0, ParameterInfo::kIsHidden, kProgram); // program change up or down steps through the presets
        for (int i = 0; i < 128; ++i) { char t[16]; std::snprintf(t, sizeof t, "MIDI CC %d", i); String128 name; UString(name, 128).fromAscii(t); parameters.addParameter(name, nullptr, 0, 0, ParameterInfo::kIsHidden, kCC + i); } // knobs and faders of a controller come in through these
        for (int i = 0; i < 45; ++i) { static const char* const k[3] = {"Bend", "Slide", "Pressure"}; char t[24]; std::snprintf(t, sizeof t, "%s channel %d", k[i % 3], i / 3 + 2); String128 name; UString(name, 128).fromAscii(t); parameters.addParameter(name, nullptr, 0, i % 3 == 0 ? .5 : i % 3 == 1 ? 64 / 127. : 0, ParameterInfo::kIsHidden, kFinger + 3 + i); } // an MPE controller's fingers (1.17)
        // A host may hand over only what a plugin asks for, and Steinberg's do. Nobody asked until 1.16: there was no tempo and no place in the song for patterns, echoes, LFOs and phrases there
        processContextRequirements.needTempo().needTransportState().needProjectTimeMusic().needCycleMusic();
        controls::refresh(false);
        setMulticore(true);
        return kResultOk;
    }
    tresult PLUGIN_API terminate() override { ins.synth.setMulticore(false); return SingleComponentEffect::terminate(); }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement*, int32 nIn, SpeakerArrangement* out, int32 nOut) override { return nIn == 0 && nOut == 1 && out[0] == SpeakerArr::kStereo ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API canProcessSampleSize(int32 s) override { return s == kSample32 ? kResultTrue : kResultFalse; }
    uint32 PLUGIN_API getTailSamples() override { return kInfiniteTail; } // some hosts stop asking for sound when this time has passed in silence, until the next note of theirs. But a key in the window, a preset's notes on the Presets page and a phrase on Play start without one (12 s until 1.16). It sleeps by itself
    tresult PLUGIN_API setupProcessing(ProcessSetup& s) override { Lock l(m); ins.synth.setSampleRate(s.sampleRate); clearNotes(); return SingleComponentEffect::setupProcessing(s); }
    tresult PLUGIN_API setActive(TBool on) override {
        Lock l(m);
        if (!on) { ins.synth.drop(); clearNotes(); }
        return SingleComponentEffect::setActive(on);
    }

    // What a host sends for one block: a knob's automation as the points of a line that starts at its last value, and the pedal, the wheels and other controllers as points too. Since 1.17 each counts at its own
    // sample. Until 1.16 only the last one did, from the block's first sample on: in a host with large blocks a fast filter sweep went in steps, and a pedal lifted and put down within one block was never lifted.
    struct Line {
        IParamValueQueue* q; ParamID id; int32 k, count, at, was; float to, from; bool glides;
        bool open() const { return k < count; }
        void next() { was = at; from = to; ParamValue v = to; while (++k < count && q->getPoint(k, at, v) != kResultOk) {} to = (float)v; }
    };
    static constexpr int kLines = engine::NumParams + 200, kPiece = 128; // a moving knob is set anew every 128 samples, and the engine glides between them
    Line lines[kLines]; uint32_t blocks = 1, movedIn[engine::NumParams] = {};

    // What the window turns comes back from the host with a later block, like automation. The synth has had it since, and maybe something newer. Until 1.16 a knob turned quickly went back and forth a little, and of two
    // presets picked one after the other the first one's knobs came once more over the second. So a value that was sent from here less than a second ago is passed over, once, as long as nothing else has moved that knob since.
    struct Told { std::atomic<int> p{-1}; std::atomic<float> v{0}; std::atomic<uint32_t> at{0}; }; static constexpr uint32_t kTold = 1024; Told told[kTold]; std::atomic<uint32_t> tells{0}, passed{0}; uint32_t heard = 0; // up to `heard` everything has come back or is too old; `passed`: samples
    void tell(int p, float v) { const uint32_t k = tells.load(std::memory_order_relaxed); Told& t = told[k % kTold]; t.p.store(p, std::memory_order_relaxed); t.v.store(v, std::memory_order_relaxed); t.at.store(passed.load(std::memory_order_relaxed), std::memory_order_relaxed); tells.store(k + 1, std::memory_order_release); }
    bool ours(int p, float v) {
        const uint32_t to = tells.load(std::memory_order_acquire), now = passed.load(std::memory_order_relaxed); if (to - heard > kTold) heard = to - kTold; bool newest = true, found = false;
        while (heard != to && (told[heard % kTold].p.load(std::memory_order_relaxed) < 0 || now - told[heard % kTold].at.load(std::memory_order_relaxed) > ins.synth.sampleRate())) ++heard;
        for (uint32_t k = to; k != heard;) {
            Told& t = told[--k % kTold]; if (t.p.load(std::memory_order_relaxed) != p) continue; const float was = t.v.load(std::memory_order_relaxed);
            if (newest && was != ins.hostSees(p)) break; // something else moved it since
            newest = false; found |= was == v; if (found) t.p.store(-1, std::memory_order_relaxed); // it, and what was sent before it
        }
        return found;
    }

    // A host at rest (stopped, or its audio is off) asks for no block, and what is turned in its own list of knobs waits for the next one: a project saved before that had the old value (until 1.16). So a knob
    // that the host moves counts at once when no block has come for half a second. The block brings it again, which changes nothing.
    std::atomic<int64_t> lastBlock{-1000}; static int64_t ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue v) override {
        const tresult r = SingleComponentEffect::setParamNormalized(id, v);
        if (r == kResultOk && id < (ParamID)engine::NumParams && std::isfinite(v) && processSetup.processMode != kOffline && ms() - lastBlock.load(std::memory_order_relaxed) > 500) ins.byHost((int)id, (float)v);
        return r;
    }

    void turn(ParamID id, float v, ProcessData& d) {
        if (v != v) return; v = std::clamp(v, 0.f, 1.f); // here, in noteOn(), express() and press(): what no host should send must not get into the sound
        if (id < (ParamID)engine::NumParams) ins.byHost((int)id, v);
        else if (id == kBend) ins.synth.setBend((v - .5f) * 2);
        else if (id == kWheel) { if (!knob(1, v, d)) ins.synth.setWheel(v); } // some small keyboards send the wheel's number from a knob
        else if (id == kPedal) pedal(v >= .5f);
        else if (id == kProgram) ins.steps += programs.turn((int)std::lround(v * 127));
        else if (id == kCC + 120) { ins.synth.silence(); for (auto& n : notes) n = {}; ins.unlight(); } // all sound off, a host's panic button: echoes and a phrase on Play too. This one, all notes off and the rest of reset controllers as in the app since 1.17
        else if (id == kCC + 123) { for (int i = 0; i < Synth::kVoices; ++i) if (notes[i].held || notes[i].sustained) { notes[i].held = notes[i].sustained = false; ins.synth.noteOff(i); } ins.unlight(); } // all notes off
        else if (id == kCC + 121) { ins.synth.setBend(0); ins.synth.setWheel(0); ins.synth.resetControllers(); pedal(false); for (auto& f : fingers.of) f = {}; } // reset controllers
        else if (id >= kCC && id < kCC + 128) { const int cc = (int)(id - kCC); if (speaksMpe(cc, v)) return; if (!knob(cc, v, d) && (cc == 2 || cc == 11)) ins.synth.setExpression(cc, v); } // breath and expression play the real instruments softer and louder
        else if (id >= kFinger + 3 && id < kFinger + 48) { const int ch = (int)(id - kFinger) / 3, what = (int)(id - kFinger) % 3; if (ins.mpe) finger(ch, what, v); else if (what == 0) turn(kBend, v, d); else if (what == 1) turn(kCC + engine::Fingers::kSlide, v, d); }
    }
    void play(const Event& e) {
        if (e.type == Event::kNoteOnEvent && e.noteOn.velocity > 0) noteOn(e.noteOn.channel, e.noteOn.pitch, e.noteOn.noteId, e.noteOn.velocity, e.noteOn.tuning);
        else if (e.type == Event::kNoteOnEvent) noteOff(e.noteOn.channel, e.noteOn.pitch, e.noteOn.noteId);
        else if (e.type == Event::kNoteExpressionValueEvent) express(e.noteExpressionValue);
        else if (e.type == Event::kPolyPressureEvent) press(e.polyPressure.channel, e.polyPressure.pitch, e.polyPressure.noteId, e.polyPressure.pressure);
        else if (e.type == Event::kNoteOffEvent) noteOff(e.noteOff.channel, e.noteOff.pitch, e.noteOff.noteId);
    }
    tresult PLUGIN_API process(ProcessData& d) override {
        Lock l(m); const int total = std::max(0, (int)d.numSamples); int moving = 0; ++blocks;
        if (d.inputParameterChanges) for (int32 i = 0, n = d.inputParameterChanges->getParameterCount(); i < n; ++i) if (auto* q = d.inputParameterChanges->getParameterData(i)) {
            Line x{}; ParamValue v = 0; x.q = q; x.id = q->getParameterId(); x.count = q->getPointCount(); x.was = -1; const int p = x.id < (ParamID)engine::NumParams ? (int)x.id : -1;
            while (x.k < x.count && (q->getPoint(x.k, x.at, v) != kResultOk || (p >= 0 && ours(p, (float)v)))) ++x.k;
            if (!x.open()) continue;
            x.to = (float)v; x.glides = p >= 0 && !engine::jumps(p);
            if (x.glides) { x.from = ins.synth.get(p); if (x.count == 1 && x.at <= 0 && movedIn[p] == blocks - 1) x.at = total - 1; movedIn[p] = blocks; } // a host that sends one value for each block: while they keep coming, the knob arrives at the block's end
            if (moving < kLines) lines[moving++] = x; else { while (x.open()) x.next(); turn(x.id, x.from, d); }
        }
        int loop = INT_MAX; double round = 0; // a host may jump back to the start of its loop in the middle of a block, and says only where the loop is (1.17)
        if (d.processContext) { // Axechops follows the song (since 1.9), LFOs and Fill too (1.17)
            const ProcessContext& c = *d.processContext; const auto has = [&](uint32 bits) { return (c.state & bits) == bits; }; if (has(ProcessContext::kTempoValid)) ins.synth.setTempo(c.tempo);
            ins.synth.setTransport(has(ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid), c.projectTimeMusic);
            if (has(ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid | ProcessContext::kCycleActive | ProcessContext::kCycleValid | ProcessContext::kTempoValid) && c.tempo > 1 && processSetup.processMode != kOffline) {
                const double beat = ins.synth.sampleRate() * 60 / c.tempo, left = (c.cycleEndMusic - c.projectTimeMusic) * beat; round = (c.cycleEndMusic - c.cycleStartMusic) * beat; if (left > 0 && left < total && round >= 64) loop = (int)std::lround(left); }
        }
        const bool out = d.numOutputs > 0 && d.outputs[0].numChannels >= 2 && d.outputs[0].channelBuffers32 && total > 0;
        const int32 count = d.inputEvents ? d.inputEvents->getEventCount() : 0; int32 k = 0; Event e; auto more = [&] { while (k < count && d.inputEvents->getEvent(k, e) != kResultOk) ++k; return k < count; };
        for (int pos = 0;;) { // what is due at this sample, controls first, then notes; then on to the next thing that happens
            const int due = pos < total ? pos : INT32_MAX; int to = total; if (pos >= loop && pos < total) { ins.synth.setTransport(true, d.processContext->cycleEndMusic); ins.synth.setTransport(true, d.processContext->cycleStartMusic); loop = (int)std::min(1e9, loop + round); } if (loop > pos) to = std::min(to, loop);
            for (int i = 0; i < moving; ++i) { Line& x = lines[i]; if (!x.open()) continue;
                if (x.glides) { bool here = false; while (x.open() && x.at <= due) { x.next(); here = true; } if (here) turn(x.id, x.from, d); if (x.open()) to = std::min(to, pos + kPiece); }
                else { while (x.open() && x.at <= due) { x.next(); turn(x.id, x.from, d); } if (x.open()) to = std::min(to, (int)x.at); } }
            if (!ins.window) if (const int s = ins.steps.exchange(0)) { // with the window closed the presets step here, and the host is told every value
                ins.step(s);
                if (d.outputParameterChanges) for (int p = 0; p < engine::NumParams; ++p) { int32 i; if (auto* q = d.outputParameterChanges->addParameterData(p, i)) q->addPoint(0, ins.hostSees(p), i); }
            }
            for (; more() && e.sampleOffset <= due; ++k) play(e);
            if (pos >= total) break;
            if (more()) to = std::min(to, (int)e.sampleOffset);
            for (int i = 0; i < moving; ++i) if (Line& x = lines[i]; x.glides && x.open()) { while (x.open() && x.at < to) x.next(); turn(x.id, x.open() ? x.from + (x.to - x.from) * ((float)(to - 1) - (float)x.was) / ((float)x.at - (float)x.was) : x.from, d); }
            if (out) ins.synth.render(d.outputs[0].channelBuffers32[0] + pos, d.outputs[0].channelBuffers32[1] + pos, to - pos);
            pos = to;
        }
        if (d.processContext && (d.processContext->state & ProcessContext::kPlaying)) for (int i = 0; i < moving; ++i) if (lines[i].id < (ParamID)engine::NumParams) ins.bySong((int)lines[i].id);
        passed.fetch_add((uint32_t)total, std::memory_order_relaxed); lastBlock.store(ms(), std::memory_order_relaxed); if (out) d.outputs[0].silenceFlags = ins.synth.asleep() ? 3 : 0;
        return kResultOk;
    }

    tresult PLUGIN_API getState(IBStream* s) override {
        const auto d = ins.save(); IBStreamer w(s, kLittleEndian);
        return w.writeInt32((int32)d.size()) && w.writeRaw(d.data(), (TSize)d.size()) == (TSize)d.size() ? kResultOk : kResultFalse;
    }
    tresult PLUGIN_API setState(IBStream* s) override {
        IBStreamer r(s, kLittleEndian); int32 size = 0; if (!r.readInt32(size) || size <= 0 || size > 1 << 20) return kResultFalse;
        std::vector<uint8_t> d(size); const TSize got = r.readRaw(d.data(), size); int mc = 1; bool knobs = false;
        if (got <= 0 || !ins.load(d.data(), (size_t)got, &mc, &knobs)) return kResultFalse;
        setMulticore(mc != 0); ins.knobs = knobs;
        bool other = false; for (int i = 0; i < engine::NumParams; ++i) { if (auto* p = static_cast<SynthParam*>(parameters.getParameter(i))) other |= p->listed(); setParamNormalized(i, ins.hostSees(i)); }
        if (componentHandler) componentHandler->restartComponent(kParamValuesChanged | (other ? kParamTitlesChanged : 0));
        return kResultOk;
    }
    tresult PLUGIN_API getMidiControllerAssignment(int32 bus, int16 channel, CtrlNumber c, ParamID& id) override {
        if (bus != 0) return kResultFalse;
        if (engine::Fingers::has(channel)) if (const int what = c == kPitchBend ? 0 : c == engine::Fingers::kSlide ? 1 : c == kAfterTouch ? 2 : -1; what >= 0) { id = kFinger + 3 * channel + what; return kResultTrue; } // (1.17)
        switch (c) {
            case kPitchBend: id = kBend; return kResultTrue;
            case kCtrlModWheel: id = kWheel; return kResultTrue;
            case kCtrlSustainOnOff: id = kPedal; return kResultTrue;
            case kCtrlProgramChange: id = kProgram; return kResultTrue;
            default: if (c < 0 || c > 127) return kResultFalse; id = kCC + c; return kResultTrue;
        }
    }
    // per-note pitch, brightness and pan (Cubase, Bitwig, MPE controllers)
    int32 PLUGIN_API getNoteExpressionCount(int32 bus, int16) override { return bus == 0 ? 3 : 0; }
    tresult PLUGIN_API getNoteExpressionInfo(int32 bus, int16, int32 index, NoteExpressionTypeInfo& i) override {
        if (bus != 0 || index < 0 || index > 2) return kInvalidArgument;
        static const struct { NoteExpressionTypeID id; const char *name, *unit; int32 flags; } k[3] = {{kTuningTypeID, "Tuning", "st", NoteExpressionTypeInfo::kIsBipolar}, {kBrightnessTypeID, "Brightness", "%", NoteExpressionTypeInfo::kIsBipolar}, {kPanTypeID, "Pan", "", NoteExpressionTypeInfo::kIsBipolar}};
        i = {}; i.typeId = k[index].id; i.unitId = -1; i.associatedParameterId = kNoParamId; i.flags = k[index].flags; i.valueDesc.defaultValue = .5; i.valueDesc.maximum = 1;
        UString(i.title, 128).fromAscii(k[index].name); UString(i.shortTitle, 128).fromAscii(k[index].name); UString(i.units, 128).fromAscii(k[index].unit); return kResultTrue;
    }
    tresult PLUGIN_API getNoteExpressionStringByValue(int32 bus, int16, NoteExpressionTypeID id, NoteExpressionValue v, String128 s) override {
        if (bus != 0 || (id != kTuningTypeID && id != kBrightnessTypeID && id != kPanTypeID)) return kInvalidArgument;
        char t[32]; std::snprintf(t, sizeof t, id == kTuningTypeID ? "%+.2f" : "%+.0f", (v - .5) * (id == kTuningTypeID ? 240 : 200)); UString(s, 128).fromAscii(t); return kResultTrue;
    }
    tresult PLUGIN_API getNoteExpressionValueByString(int32 bus, int16, NoteExpressionTypeID id, const TChar* s, NoteExpressionValue& v) override {
        if (bus != 0 || (id != kTuningTypeID && id != kBrightnessTypeID && id != kPanTypeID)) return kInvalidArgument;
        char t[128]; UString(const_cast<TChar*>(s), 128).toAscii(t, 128); double x; if (!engine::readNumber(t, x)) return kResultFalse; v = std::clamp(x / (id == kTuningTypeID ? 240 : 200) + .5, 0., 1.); return kResultTrue;
    }
    tresult PLUGIN_API getPhysicalUIMapping(int32 bus, int16, PhysicalUIMapList& l) override {
        if (bus != 0) return kInvalidArgument;
        for (uint32 i = 0; i < l.count; ++i) { auto& m = l.map[i]; m.noteExpressionTypeID = m.physicalUITypeID == kPUIXMovement ? (NoteExpressionTypeID)kTuningTypeID : m.physicalUITypeID == kPUIYMovement ? (NoteExpressionTypeID)kBrightnessTypeID : (NoteExpressionTypeID)kInvalidTypeID; }
        return kResultTrue;
    }
    IPlugView* PLUGIN_API createView(FIDString name) override;

    // --- window calls ---
    engine::Instrument& instrument() override { return ins; }
    void beginEdit(int p) override { SingleComponentEffect::beginEdit(p); }
    void edit(int p, float n) override { const float v = ins.toHost(p, n); tell(p, v); ins.byHand(p); ins.synth.set(p, n); setParamNormalized(p, v); performEdit(p, v); }
    void endEdit(int p) override { SingleComponentEffect::endEdit(p); }
    void stateChanged() override { if (componentHandler2) componentHandler2->setDirty(true); }
    void setMulticore(bool on) override { Lock l(m); ins.synth.setMulticore(on); ++ins.revision; }
    void resized(int w, int h) override;
    bool usesPitchWheel() const override { return true; }
    bool paramMenu(int p, PanelWindow& w, int x, int y) override;
    void playNote(int note, float vel) override { Lock l(m); if (vel > 0) noteOn(kPanelChannel, note, -1, vel, 0); else noteOff(kPanelChannel, note, -1); } // the window's keyboard
    struct View; View* view = nullptr;

    DEFINE_INTERFACES
        DEF_INTERFACE(IMidiMapping)
        DEF_INTERFACE(INoteExpressionController)
        DEF_INTERFACE(INoteExpressionPhysicalUIMapping)
    END_DEFINE_INTERFACES(SingleComponentEffect)
    REFCOUNT_METHODS(SingleComponentEffect)

private:
    using Lock = std::lock_guard<std::recursive_mutex>;
    struct Note { int channel = -1, pitch = 0, id = 0; bool held = false, sustained = false; engine::VoiceInput base, now; uint32_t order = 0; };
    static constexpr int kPanelChannel = 16; // past the host's 16 channels, so its notes and the window's never mix
    void clearNotes() { for (auto& n : notes) n = {}; pedalDown = false; ins.synth.setPedal(false); ins.unlight(); }
    void noteOn(int ch, int pitch, int id, float vel, float cents) {
        vel = std::min(vel, 1.f); if (!(std::fabs(cents) < 12000)) cents = 0;
        engine::VoiceInput in; in.pitchCents = 100.f * std::clamp(pitch, 0, 127) + cents; in.gainL = in.gainR = .15f + .65f * vel * vel; in.velocity = vel;
        const engine::VoiceInput key = in; if (ins.mpe && fingers.has(ch)) { fingers.land(ch); in = fingers.hold(key, ch); } // what came before the note belongs to it
        int v = ins.synth.noteOn(in);
        if (v < 0) { ins.synth.kill(ins.synth.quietest()); v = ins.synth.noteOn(in); }
        if (v >= 0) notes[v] = {ch, pitch, id, true, false, key, in, ++struck};
        ins.light(pitch, true); // for the window's keyboard
    }
    void express(const NoteExpressionValueEvent& e) {
        if (e.value != e.value) return; const float x = (float)(std::clamp(e.value, 0., 1.) - .5) * 2;
        for (int i = 0; i < Synth::kVoices; ++i) {
            Note& n = notes[i]; if (n.channel < 0 || n.id != e.noteId || n.id == -1 || !ins.synth.active(i)) continue;
            if (e.typeId == kTuningTypeID) n.now.pitchCents = n.base.pitchCents + x * 12000;
            else if (e.typeId == kBrightnessTypeID) n.now.modX = x;
            else if (e.typeId == kPanTypeID) { n.now.gainL = n.base.gainL * std::min(1.f, 1 - x); n.now.gainR = n.base.gainR * std::min(1.f, 1 + x); }
            ins.synth.setInput(i, n.now);
        }
    }
    void finger(int ch, int what, float v) { // an MPE controller's finger moves its own note, as long as its key is down
        auto& f = fingers.of[ch]; if (what == 0) f.bend = (v - .5f) * 2; else (what == 1 ? f.slide : f.press) = v;
        for (int i = 0; i < Synth::kVoices; ++i) { Note& n = notes[i]; if (n.channel != ch || !n.held || !ins.synth.active(i)) continue; const engine::VoiceInput h = fingers.hold(n.base, ch); n.now.pitchCents = h.pitchCents; n.now.modX = h.modX; ins.synth.setInput(i, n.now); }
    }
    bool speaksMpe(int cc, float v) { // Ableton Live says so when Enable MPE Mode is chosen in the plugin's menu there, some controllers when they are switched on. A project from before 1.17 waits for the menu here
        const int is = fingers.says(cc, (int)std::lround(v * 127), blocks); if (is < 0 || !ins.synth.taps) return false;
        ins.mpe = is > 0; return true;
    }
    void press(int ch, int pitch, int id, float amount) { // key pressure opens the filter. FL Studio can send a note's Mod X this way
        if (amount != amount) return; amount = std::clamp(amount, 0.f, 1.f);
        for (int i = 0; i < Synth::kVoices; ++i) { Note& n = notes[i]; if (n.channel != ch || n.pitch != pitch || !(id == -1 || n.id == -1 || n.id == id) || !ins.synth.active(i)) continue; n.now.modX = amount; ins.synth.setInput(i, n.now); }
    }
    bool knob(int cc, float v, ProcessData& d) { // true if the controller's layout has a use for this number
        if (const int step = controls::pressed(cc, v)) { ins.steps += step; return true; } // a button taught as Next or Previous preset
        const int p = controls::moved(ins.synth, pickup, cc, v, ins.knobs); const auto* l = controls::state().layout.load();
        if (p >= 0 && d.outputParameterChanges) { int32 i; if (auto* q = d.outputParameterChanges->addParameterData(p, i)) q->addPoint(0, ins.hostSees(p), i); } // the host shows and records it
        return ins.knobs && l && l->at(cc) >= 0;
    }
    void noteOff(int ch, int pitch, int id) {
        ins.light(pitch, false); int v = -1; // two notes of one key: the end belongs to the one with its number, and without numbers to the older one (1.17; it was the one in the lower voice)
        for (int i = 0; i < Synth::kVoices; ++i) if (const Note& n = notes[i]; n.held && n.channel == ch && n.pitch == pitch && (id == -1 || n.id == -1 || n.id == id) && (v < 0 || (int32_t)(n.order - notes[v].order) < 0)) v = i;
        if (v < 0) return;
        notes[v].held = false; if (pedalDown) notes[v].sustained = true; else ins.synth.noteOff(v);
    }
    void pedal(bool down) {
        pedalDown = down; ins.synth.setPedal(down);
        if (!down) for (int i = 0; i < Synth::kVoices; ++i) if (notes[i].sustained) { notes[i].sustained = false; ins.synth.noteOff(i); }
    }

    std::recursive_mutex m; engine::Instrument ins; Note notes[Synth::kVoices]; uint32_t struck = 0; bool pedalDown = false; engine::Fingers fingers; engine::KnobPickup pickup; engine::ProgramSteps programs;
};

#if SMTG_OS_WINDOWS
static const FIDString kWindowType = kPlatformTypeHWND;
#else
static const FIDString kWindowType = kPlatformTypeNSView;
#endif

struct Plugin::View : CPluginView {
    explicit View(Plugin* o) : owner(o) { owner->addRef(); owner->view = this; rect = ViewRect(0, 0, w(), h()); }
    ~View() override { if (panel) panel->destroy(); if (owner->view == this) owner->view = nullptr; owner->release(); }
    static int w() { return Panel::width(); }
    static int h() { return Panel::height(); }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override { return t && !std::strcmp(t, kWindowType) ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API attached(void* parent, FIDString t) override {
        if (isPlatformTypeSupported(t) != kResultTrue || panel) return kResultFalse;
        panel = Panel::create(parent, *owner); return CPluginView::attached(parent, t);
    }
    tresult PLUGIN_API removed() override { if (panel) panel->destroy(); panel = nullptr; return CPluginView::removed(); }
    tresult PLUGIN_API getSize(ViewRect* s) override { if (!s) return kInvalidArgument; *s = ViewRect(0, 0, w(), h()); return kResultTrue; }
    IPlugFrame* getFrame() { return plugFrame; }
    Plugin* owner; Panel* panel = nullptr;
};
IPlugView* PLUGIN_API Plugin::createView(FIDString name) { return name && !std::strcmp(name, ViewType::kEditor) ? new View(this) : nullptr; }
void Plugin::resized(int w, int h) { if (view && view->getFrame()) { ViewRect r(0, 0, w, h); view->getFrame()->resizeView(view, &r); } }

bool Plugin::paramMenu(int p, PanelWindow&, int x, int y) { // the host's own menu, where it has one
    FUnknownPtr<IComponentHandler3> h(componentHandler); if (!h || !view) return false;
    const ParamID id = p; IContextMenu* m = h->createContextMenu(view, &id); if (!m) return false;
    const bool ok = m->popup(x, y) == kResultOk; m->release(); return ok;
}

BEGIN_FACTORY_DEF("TapparSAW", "", "")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID), PClassInfo::kManyInstances, kVstAudioEffectClass, "TapparSAW", 0, PlugType::kInstrumentSynth, "1.19.0", kVstVersionString, Plugin::make)
END_FACTORY
