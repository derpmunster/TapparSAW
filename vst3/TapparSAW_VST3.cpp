// VST3 version. Component and controller are one object, so the window can reach the synth directly.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/main/moduleinit.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "../ui/Panel.h"
#include <mutex>

using namespace Steinberg;
using namespace Steinberg::Vst;
using engine::Synth;

static const FUID kUID(0x5A1D7C3E, 0x94B24F60, 0xA7E3518C, 0x2F6D09B1); // never change: projects find the plugin by it
enum : ParamID { kBend = 1000, kWheel, kPedal };

extern void* moduleHandle;
static ModuleInitializer gInit([] { panelModuleInit((HINSTANCE)moduleHandle); });
static ModuleTerminator gExit([] { panelModuleExit((HINSTANCE)moduleHandle); });

class SynthParam : public Parameter {
public:
    explicit SynthParam(int p) {
        const engine::ParamInfo& i = engine::kParams[p];
        UString(info.title, str16BufferSize(String128)).fromAscii(i.id);
        UString(info.shortTitle, str16BufferSize(String128)).fromAscii(i.label);
        info.id = p; info.flags = ParameterInfo::kCanAutomate; info.unitId = kRootUnitId;
        info.stepCount = i.kind == engine::Kind::Choice ? (int32)i.hi : 0;
        info.defaultNormalizedValue = engine::defaultNorm(p);
        setNormalized(info.defaultNormalizedValue);
    }
    void toString(ParamValue v, String128 s) const override {
        char t[64]; engine::formatValue((int)info.id, (float)v, t, sizeof t);
        UString(s, str16BufferSize(String128)).fromAscii(t);
    }
    bool fromString(const TChar* s, ParamValue& v) const override { // "1.2 kHz", "450", "Saw"
        char t[128]; UString(const_cast<TChar*>(s), 128).toAscii(t, 128);
        const int p = (int)info.id; const engine::ParamInfo& i = engine::kParams[p];
        if (i.kind == engine::Kind::Choice) {
            for (int k = 0; k <= (int)i.hi; ++k) if (!_stricmp(t, i.choices[k])) { v = engine::toNorm(p, (float)k); return true; }
            return false;
        }
        char* end; float x = std::strtof(t, &end); if (end == t) return false;
        while (*end == ' ') ++end;
        if (i.kind == engine::Kind::Percent || i.kind == engine::Kind::Bipolar) x /= 100;
        if (!_strnicmp(end, "khz", 3) || (i.unit[0] == 'm' && !_stricmp(end, "s"))) x *= 1000;
        v = engine::toNorm(p, x);
        return true;
    }
    OBJ_METHODS(SynthParam, Parameter)
};

class Plugin : public SingleComponentEffect, public IMidiMapping, public PanelHost {
public:
    static FUnknown* make(void*) { return (IAudioProcessor*)new Plugin; }

    tresult PLUGIN_API initialize(FUnknown* ctx) override {
        const tresult r = SingleComponentEffect::initialize(ctx); if (r != kResultOk) return r;
        addEventInput(STR16("Notes"), 16); addAudioOutput(STR16("Out"), SpeakerArr::kStereo);
        for (int i = 0; i < engine::NumParams; ++i) parameters.addParameter(new SynthParam(i));
        parameters.addParameter(STR16("Pitch Bend"), nullptr, 0, .5, ParameterInfo::kIsHidden, kBend);
        parameters.addParameter(STR16("Mod Wheel"), nullptr, 0, 0, ParameterInfo::kIsHidden, kWheel);
        parameters.addParameter(STR16("Sustain Pedal"), nullptr, 0, 0, ParameterInfo::kIsHidden, kPedal);
        setMulticore(true);
        return kResultOk;
    }
    tresult PLUGIN_API terminate() override { ins.synth.setMulticore(false); return SingleComponentEffect::terminate(); }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement*, int32 nIn, SpeakerArrangement* out, int32 nOut) override { return nIn == 0 && nOut == 1 && out[0] == SpeakerArr::kStereo ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API canProcessSampleSize(int32 s) override { return s == kSample32 ? kResultTrue : kResultFalse; }
    uint32 PLUGIN_API getTailSamples() override { return (uint32)(ins.synth.sampleRate() * 12); }
    tresult PLUGIN_API setupProcessing(ProcessSetup& s) override { Lock l(m); ins.synth.setSampleRate(s.sampleRate); clearNotes(); return SingleComponentEffect::setupProcessing(s); }
    tresult PLUGIN_API setActive(TBool on) override {
        Lock l(m);
        if (!on) { for (int i = 0; i < Synth::kVoices; ++i) ins.synth.kill(i); clearNotes(); ins.synth.flush(); }
        return SingleComponentEffect::setActive(on);
    }

    tresult PLUGIN_API process(ProcessData& d) override {
        Lock l(m);
        if (d.inputParameterChanges) for (int32 i = 0, n = d.inputParameterChanges->getParameterCount(); i < n; ++i) if (auto* q = d.inputParameterChanges->getParameterData(i)) {
            int32 at; ParamValue v; const int32 c = q->getPointCount(); if (c <= 0 || q->getPoint(c - 1, at, v) != kResultOk) continue;
            const ParamID id = q->getParameterId();
            if (id < (ParamID)engine::NumParams) ins.synth.set((int)id, (float)v);
            else if (id == kBend) ins.synth.setBend((float)(v - .5) * 400); // two semitones each way
            else if (id == kWheel) ins.synth.setWheel((float)v);
            else if (id == kPedal) pedal(v >= .5);
        }
        if (d.processContext && (d.processContext->state & ProcessContext::kTempoValid)) ins.synth.setTempo(d.processContext->tempo);
        const bool out = d.numOutputs > 0 && d.outputs[0].numChannels >= 2 && d.outputs[0].channelBuffers32 && d.numSamples > 0;
        int pos = 0; const int32 count = d.inputEvents ? d.inputEvents->getEventCount() : 0;
        auto until = [&](int to) {
            to = std::clamp(to, pos, std::max(pos, (int)d.numSamples));
            if (out && to > pos) ins.synth.render(d.outputs[0].channelBuffers32[0] + pos, d.outputs[0].channelBuffers32[1] + pos, to - pos);
            pos = to;
        };
        for (int32 i = 0; i < count; ++i) { // render up to each event, so notes start on the exact sample
            Event e; if (d.inputEvents->getEvent(i, e) != kResultOk) continue;
            until(e.sampleOffset);
            if (e.type == Event::kNoteOnEvent && e.noteOn.velocity > 0) noteOn(e.noteOn.channel, e.noteOn.pitch, e.noteOn.noteId, e.noteOn.velocity, e.noteOn.tuning);
            else if (e.type == Event::kNoteOnEvent) noteOff(e.noteOn.channel, e.noteOn.pitch, e.noteOn.noteId);
            else if (e.type == Event::kNoteOffEvent) noteOff(e.noteOff.channel, e.noteOff.pitch, e.noteOff.noteId);
        }
        until(d.numSamples);
        if (out) d.outputs[0].silenceFlags = 0;
        return kResultOk;
    }

    tresult PLUGIN_API getState(IBStream* s) override {
        const auto d = ins.save(); IBStreamer w(s, kLittleEndian);
        return w.writeInt32((int32)d.size()) && w.writeRaw(d.data(), (TSize)d.size()) == (TSize)d.size() ? kResultOk : kResultFalse;
    }
    tresult PLUGIN_API setState(IBStream* s) override {
        IBStreamer r(s, kLittleEndian); int32 size = 0; if (!r.readInt32(size) || size <= 0 || size > 1 << 20) return kResultFalse;
        std::vector<uint8_t> d(size); const TSize got = r.readRaw(d.data(), size); int mc = 1;
        if (got <= 0 || !ins.load(d.data(), (size_t)got, &mc)) return kResultFalse;
        setMulticore(mc != 0);
        for (int i = 0; i < engine::NumParams; ++i) setParamNormalized(i, ins.synth.get(i));
        if (componentHandler) componentHandler->restartComponent(kParamValuesChanged);
        return kResultOk;
    }
    tresult PLUGIN_API getMidiControllerAssignment(int32 bus, int16, CtrlNumber c, ParamID& id) override {
        if (bus != 0) return kResultFalse;
        switch (c) {
            case kPitchBend: id = kBend; return kResultTrue;
            case kCtrlModWheel: id = kWheel; return kResultTrue;
            case kCtrlSustainOnOff: id = kPedal; return kResultTrue;
            default: return kResultFalse;
        }
    }
    IPlugView* PLUGIN_API createView(FIDString name) override;

    // --- window calls ---
    engine::Instrument& instrument() override { return ins; }
    void beginEdit(int p) override { SingleComponentEffect::beginEdit(p); }
    void edit(int p, float n) override { ins.synth.set(p, n); setParamNormalized(p, n); performEdit(p, n); }
    void endEdit(int p) override { SingleComponentEffect::endEdit(p); }
    void stateChanged() override { if (componentHandler2) componentHandler2->setDirty(true); }
    void setMulticore(bool on) override { Lock l(m); ins.synth.setMulticore(on); ++ins.revision; }
    void resized(int w, int h) override;
    struct View; View* view = nullptr;

    DEFINE_INTERFACES
        DEF_INTERFACE(IMidiMapping)
    END_DEFINE_INTERFACES(SingleComponentEffect)
    REFCOUNT_METHODS(SingleComponentEffect)

private:
    using Lock = std::lock_guard<std::recursive_mutex>;
    struct Note { int channel = -1, pitch = 0, id = 0; bool held = false, sustained = false; };
    void clearNotes() { for (auto& n : notes) n = {}; pedalDown = false; }
    void noteOn(int ch, int pitch, int id, float vel, float cents) {
        engine::VoiceInput in; in.pitchCents = 100.f * pitch + cents; in.gainL = in.gainR = .15f + .65f * vel * vel;
        int v = ins.synth.noteOn(in);
        if (v < 0) { ins.synth.kill(ins.synth.oldest()); v = ins.synth.noteOn(in); }
        if (v >= 0) notes[v] = {ch, pitch, id, true, false};
    }
    void noteOff(int ch, int pitch, int id) {
        for (int i = 0; i < Synth::kVoices; ++i) {
            Note& n = notes[i]; if (!n.held || n.channel != ch || n.pitch != pitch || !(id == -1 || n.id == -1 || n.id == id)) continue;
            n.held = false; if (pedalDown) n.sustained = true; else ins.synth.noteOff(i);
            return;
        }
    }
    void pedal(bool down) {
        pedalDown = down;
        if (!down) for (int i = 0; i < Synth::kVoices; ++i) if (notes[i].sustained) { notes[i].sustained = false; ins.synth.noteOff(i); }
    }

    std::recursive_mutex m; engine::Instrument ins; Note notes[Synth::kVoices]; bool pedalDown = false;
};

struct Plugin::View : CPluginView {
    explicit View(Plugin* o) : owner(o) { owner->addRef(); owner->view = this; rect = ViewRect(0, 0, w(), h()); }
    ~View() override { if (panel) panel->destroy(); if (owner->view == this) owner->view = nullptr; owner->release(); }
    static int w() { return (int)std::lround(Panel::W * Panel::scale); }
    static int h() { return (int)std::lround(Panel::H * Panel::scale); }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override { return t && !std::strcmp(t, kPlatformTypeHWND) ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API attached(void* parent, FIDString t) override {
        if (isPlatformTypeSupported(t) != kResultTrue || panel) return kResultFalse;
        panel = Panel::create((HWND)parent, *owner); return CPluginView::attached(parent, t);
    }
    tresult PLUGIN_API removed() override { if (panel) panel->destroy(); panel = nullptr; return CPluginView::removed(); }
    tresult PLUGIN_API getSize(ViewRect* s) override { if (!s) return kInvalidArgument; *s = ViewRect(0, 0, w(), h()); return kResultTrue; }
    IPlugFrame* getFrame() { return plugFrame; }
    Plugin* owner; Panel* panel = nullptr;
};
IPlugView* PLUGIN_API Plugin::createView(FIDString name) { return name && !std::strcmp(name, ViewType::kEditor) ? new View(this) : nullptr; }
void Plugin::resized(int w, int h) { if (view && view->getFrame()) { ViewRect r(0, 0, w, h); view->getFrame()->resizeView(view, &r); } }

BEGIN_FACTORY_DEF("TapparSAW", "", "")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID), PClassInfo::kManyInstances, kVstAudioEffectClass, "TapparSAW", 0, PlugType::kInstrumentSynth, "1.0.0", kVstVersionString, Plugin::make)
END_FACTORY
