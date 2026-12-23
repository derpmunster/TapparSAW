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
        const int p = pid(info.id); float real; if (!nb::parseParam(p, t, real)) return false;
        v = nb::toNorm(nb::paramField(p), real); return true;
    }
    OBJ_METHODS(DrumParam, Parameter)
};

class Plugin : public SingleComponentEffect, public DrumHost {
public:
    static FUnknown* make(void*) { return (IAudioProcessor*)new Plugin; }

    tresult PLUGIN_API initialize(FUnknown* ctx) override {
        const tresult r = SingleComponentEffect::initialize(ctx); if (r != kResultOk) return r;
        addEventInput(STR16("Notes"), 16);
        addAudioOutput(STR16("Main"), SpeakerArr::kStereo);
        for (int o = 1; o < nb::kOutputs; ++o) { String128 name; title(name, "Out %d", o); addAudioOutput(name, SpeakerArr::kStereo, kMain, 0); } // off until the host switches them on
        addUnit(new Unit(STR16("Root"), kRootUnitId, kNoParentUnitId, kKitParam));
        { auto* list = new ProgramList(STR16("Kit"), kKitParam, kRootUnitId); for (int p = 0; p < nb::kNumFactoryKits; ++p) { String128 name; UString(name, str16BufferSize(String128)).fromAscii(nb::kFactoryKits[nb::kitAt(p)].name); list->addProgram(name); }
          addProgramList(list); parameters.addParameter(list->getParameter()); } addUnit(new Unit(STR16("Master"), kMasterUnit, kRootUnitId));
        for (int b = 0; b < nb::kBanks; ++b) { String128 name; title(name, "Bank %c", 'A' + b); addUnit(new Unit(name, kBankUnit + b, kRootUnitId)); }
        for (int i = 0; i < nb::kNumParams; ++i) parameters.addParameter(new DrumParam(i));
        for (int i = 0; i < nb::kOutputs * 2; ++i) outs[i] = buf[i];
        { std::lock_guard<std::mutex> g(d.edit); d.kit = nb::factoryKit(0); }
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
    uint32 PLUGIN_API getTailSamples() override { return (uint32)(rate * 12); }
    tresult PLUGIN_API setupProcessing(ProcessSetup& s) override { { Lock l(m); rate = s.sampleRate; d.setSampleRate(s.sampleRate); } if (componentHandler) componentHandler->restartComponent(kLatencyChanged); return SingleComponentEffect::setupProcessing(s); }
    tresult PLUGIN_API setActive(TBool on) override { if (!on) { Lock l(m); d.flush(); } return SingleComponentEffect::setActive(on); }

    tresult PLUGIN_API process(ProcessData& data) override {
        Lock l(m);
        if (data.inputParameterChanges) for (int32 i = 0, n = data.inputParameterChanges->getParameterCount(); i < n; ++i) if (auto* q = data.inputParameterChanges->getParameterData(i)) {
            int32 at; ParamValue v; const int32 c = q->getPointCount(); if (c <= 0 || q->getPoint(c - 1, at, v) != kResultOk) continue;
            if (pid(q->getParameterId()) >= 0) d.set(pid(q->getParameterId()), (float)v);
            else if (q->getParameterId() == kKitParam) { const int k = kitOf(v); if (k != nb::factoryIndexOf(d.kit)) nb::switchKit(d, nb::factoryKit(k)); } // the window redraws by itself
        }
        if (data.processContext && (data.processContext->state & ProcessContext::kTempoValid)) d.setTempo(data.processContext->tempo);
        if (auto* c = data.processContext) d.transport((c->state & ProcessContext::kPlaying) && (c->state & ProcessContext::kProjectTimeMusicValid), c->projectTimeMusic); else d.transport(false, 0); // where the song is, for the groove
        const int total = data.numSamples > 0 ? (int)data.numSamples : 0;
        // the outputs the host listens to: every buffer it hands over starts out silent
        float* out[nb::kOutputs][2] = {}; bool loud[nb::kOutputs] = {};
        for (int o = 0; o < data.numOutputs; ++o) {
            AudioBusBuffers& b = data.outputs[o]; if (!b.channelBuffers32) continue;
            bool whole = b.numChannels >= 2; for (int32 c = 0; c < b.numChannels; ++c) { if (b.channelBuffers32[c]) std::fill(b.channelBuffers32[c], b.channelBuffers32[c] + total, 0.f); else whole = false; }
            if (whole && o < nb::kOutputs && active[o]) { out[o][0] = b.channelBuffers32[0]; out[o][1] = b.channelBuffers32[1]; }
        }
        int pos = 0;
        auto until = [&](int to) {
            to = std::clamp(to, pos, total);
            while (pos < to) {
                const int n = std::min(kChunk, to - pos); d.render(outs, nb::kOutputs, n);
                for (int o = 0; o < nb::kOutputs; ++o) {
                    const float* L = buf[o * 2]; const float* R = buf[o * 2 + 1];
                    bool any = false; for (int i = 0; i < n && !any; ++i) any = L[i] != 0 || R[i] != 0; if (!any) continue;
                    const int to2 = out[o][0] ? o : 0; if (!out[to2][0]) continue; // an output that is not switched on: the main one
                    for (int i = 0; i < n; ++i) { out[to2][0][pos + i] += L[i]; out[to2][1][pos + i] += R[i]; }
                    loud[to2] = true;
                }
                pos += n;
            }
        };
        const int32 count = data.inputEvents ? data.inputEvents->getEventCount() : 0;
        for (int32 i = 0; i < count; ++i) { // render up to each note, so hits start on the exact sample
            Event e; if (data.inputEvents->getEvent(i, e) != kResultOk) continue;
            until(e.sampleOffset);
            if (e.type == Event::kNoteOnEvent && e.noteOn.velocity > 0) d.tapNote(e.noteOn.pitch, e.noteOn.velocity); // played at the start of the next render call
            else if (e.type == Event::kNoteOffEvent || e.type == Event::kNoteOnEvent) d.releaseNote(e.type == Event::kNoteOffEvent ? e.noteOff.pitch : e.noteOn.pitch); // let go: a long sound fades out sooner
        }
        until(total);
        for (int o = 0; o < data.numOutputs; ++o) { const int32 c = data.outputs[o].numChannels; data.outputs[o].silenceFlags = o < nb::kOutputs && loud[o] ? 0 : c >= 64 ? ~0ull : (1ull << c) - 1; }
        return kResultOk;
    }

    tresult PLUGIN_API getState(IBStream* s) override {
        const auto data = nb::saveState(d); IBStreamer w(s, kLittleEndian);
        return w.writeInt32((int32)data.size()) && w.writeRaw(data.data(), (TSize)data.size()) == (TSize)data.size() ? kResultOk : kResultFalse;
    }
    tresult PLUGIN_API setState(IBStream* s) override {
        IBStreamer r(s, kLittleEndian); int32 size = 0; if (!r.readInt32(size) || size <= 0 || size > 1 << 22) return kResultFalse;
        std::vector<uint8_t> data(size); const TSize got = r.readRaw(data.data(), size);
        if (got <= 0 || !nb::loadState(d, data.data(), (size_t)got)) return kResultFalse;
        sync();
        if (componentHandler) componentHandler->restartComponent(kParamValuesChanged);
        return kResultOk;
    }
    tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue v) override { // the host picked a kit (program) on the controller side
        if (id == kKitParam) { const int k = kitOf(v); bool other; { std::lock_guard<std::mutex> g(d.edit); other = k != nb::factoryIndexOf(d.kit); } if (other) { nb::switchKit(d, nb::factoryKit(k)); kitChanged(); } }
        return SingleComponentEffect::setParamNormalized(id, v);
    }
    IPlugView* PLUGIN_API createView(FIDString name) override;

    // --- window calls ---
    nb::Drums& drums() override { return d; }
    void beginEdit(int p) override { SingleComponentEffect::beginEdit(vid(p)); }
    void edit(int p, float n) override { d.set(p, n); setParamNormalized(vid(p), n); performEdit(vid(p), n); if (p == nb::kFxParam) kitChanged(); }
    void endEdit(int p) override { SingleComponentEffect::endEdit(vid(p)); }
    void stateChanged() override { if (componentHandler2) componentHandler2->setDirty(true); }
    void kitChanged() override { sync(); if (componentHandler) componentHandler->restartComponent(kParamValuesChanged); }
    void resized(int w, int h) override;
    bool paramMenu(int p, PanelWindow& w, int x, int y) override;
    struct View; View* view = nullptr;

    REFCOUNT_METHODS(SingleComponentEffect)

private:
    using Lock = std::lock_guard<std::recursive_mutex>;
    static constexpr int kChunk = 512;
    static void title(String128 name, const char* format, int n) { char t[32]; std::snprintf(t, sizeof t, format, n); UString(name, str16BufferSize(String128)).fromAscii(t); }
    void sync() { // the host's copy of every value, and which kit is in
        for (int i = 0; i < nb::kNumParams; ++i) SingleComponentEffect::setParamNormalized(vid(i), d.get(i));
        const int f = nb::factoryIndexOf(d.kit); if (f >= 0) SingleComponentEffect::setParamNormalized(kKitParam, nb::placeOfKit(f) / double(nb::kNumFactoryKits - 1));
    }
    static int kitOf(ParamValue v) { return nb::kitAt(std::clamp((int)std::lround(v * (nb::kNumFactoryKits - 1)), 0, nb::kNumFactoryKits - 1)); }

    std::recursive_mutex m; nb::Drums d; double rate = 44100; bool active[nb::kOutputs] = {true};
    float buf[nb::kOutputs * 2][kChunk]; float* outs[nb::kOutputs * 2];
};

#if SMTG_OS_WINDOWS
static const FIDString kWindowType = kPlatformTypeHWND;
#else
static const FIDString kWindowType = kPlatformTypeNSView;
#endif

struct Plugin::View : CPluginView {
    explicit View(Plugin* o) : owner(o) { owner->addRef(); owner->view = this; rect = ViewRect(0, 0, w(), h()); }
    ~View() override { if (panel) panel->destroy(); if (owner->view == this) owner->view = nullptr; owner->release(); }
    static int w() { return DrumPanel::width(); }
    static int h() { return DrumPanel::height(); }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override { return t && !std::strcmp(t, kWindowType) ? kResultTrue : kResultFalse; }
    tresult PLUGIN_API attached(void* parent, FIDString t) override {
        if (isPlatformTypeSupported(t) != kResultTrue || panel) return kResultFalse;
        panel = DrumPanel::create(parent, *owner); return CPluginView::attached(parent, t);
    }
    tresult PLUGIN_API removed() override { if (panel) panel->destroy(); panel = nullptr; return CPluginView::removed(); }
    tresult PLUGIN_API getSize(ViewRect* s) override { if (!s) return kInvalidArgument; *s = ViewRect(0, 0, w(), h()); return kResultTrue; }
    IPlugFrame* getFrame() { return plugFrame; }
    Plugin* owner; DrumPanel* panel = nullptr;
};
IPlugView* PLUGIN_API Plugin::createView(FIDString name) { return name && !std::strcmp(name, ViewType::kEditor) ? new View(this) : nullptr; }
void Plugin::resized(int w, int h) { if (view && view->getFrame()) { ViewRect r(0, 0, w, h); view->getFrame()->resizeView(view, &r); } }

bool Plugin::paramMenu(int p, PanelWindow&, int x, int y) { // the host's own menu, where it has one
    FUnknownPtr<IComponentHandler3> h(componentHandler); if (!h || !view) return false;
    const ParamID id = p; IContextMenu* menu = h->createContextMenu(view, &id); if (!menu) return false;
    const bool ok = menu->popup(x, y) == kResultOk; menu->release(); return ok;
}

BEGIN_FACTORY_DEF("NiilBongo", "", "")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID), PClassInfo::kManyInstances, kVstAudioEffectClass, "NiilBongo", 0, PlugType::kInstrumentDrum, "1.0.14", kVstVersionString, Plugin::make)
END_FACTORY
