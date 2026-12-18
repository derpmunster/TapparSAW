// Loads the VST3, plays it, bends it, opens its window. Exit code = failed checks.
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/common/memorystream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstnoteexpression.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
using namespace Steinberg; using namespace Steinberg::Vst;
void* moduleHandle = nullptr;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); if (!c) ++bad; }
static std::vector<float> out;
static double level(double hz, size_t from, size_t n) { double re = 0, im = 0; for (size_t i = 0; i < n; ++i) { double w = .5 - .5 * cos(6.283185307 * i / n), p = 6.283185307 * hz * i / 48000; re += out[from + i] * w * cos(p); im += out[from + i] * w * sin(p); } return 4 * hypot(re, im) / n; }
int main(int, char** argv) {
    std::string err; auto mod = VST3::Hosting::Module::create(argv[1], err); if (!mod) { printf("load: %s\n", err.c_str()); return 99; }
    HostApplication app; PluginContextFactory::instance().setPluginContext(&app);
    for (auto& ci : mod->getFactory().classInfos()) if (ci.category() == kVstAudioEffectClass) {
        auto prov = owned(new PlugProvider(mod->getFactory(), ci, true)); prov->initialize(); IPtr<IComponent> comp = owned(prov->getComponent()); IPtr<IEditController> ctl = owned(prov->getController()); FUnknownPtr<IAudioProcessor> au(comp); check(comp && ctl && au, "instance created");
        ProcessSetup ps{kRealtime, kSample32, 480, 48000}; au->setupProcessing(ps); comp->activateBus(kAudio, kOutput, 0, true); comp->activateBus(kEvent, kInput, 0, true); comp->setActive(true); au->setProcessing(true);
        float L[480], R[480]; float* ch[2] = {L, R}; AudioBusBuffers ob; ob.numChannels = 2; ob.channelBuffers32 = ch; EventList ev; ParameterChanges pc; ProcessContext cx{}; cx.state = ProcessContext::kTempoValid; cx.tempo = 120;
        ProcessData d; d.symbolicSampleSize = kSample32; d.numSamples = 480; d.numOutputs = 1; d.outputs = &ob; d.inputEvents = &ev; d.inputParameterChanges = &pc; d.processContext = &cx;
        auto run = [&](int n) { while (n--) { au->process(d); out.insert(out.end(), L, L + 480); ev.clear(); pc.clearQueue(); } };
        auto param = [&](ParamID id, double v) { int32 i; if (auto* q = pc.addParameterData(id, i)) q->addPoint(0, v, i); };
        auto find = [&](const char* name) { for (int32 i = 0; i < ctl->getParameterCount(); ++i) { ParameterInfo pi; ctl->getParameterInfo(i, pi); std::string s; for (auto* c = pi.title; *c; ++c) s += (char)*c; if (s == name) return pi.id; } return (ParamID)-1; };
        param(find("Osc 1 Detune"), 0); param(find("Osc 1 Mix"), 0); param(find("Drift"), 0);
        Event e{}; e.type = Event::kNoteOnEvent; e.noteOn.pitch = 69; e.noteOn.velocity = .8f; e.noteOn.noteId = 5; e.sampleOffset = 100; ev.addEvent(e); run(50);
        bool silent = true; for (int i = 0; i < 100; ++i) silent &= out[i] == 0; check(silent && out[160] != 0, "note starts on the exact sample"); check(level(440, 12000, 9600) > 20 * level(466.2, 12000, 9600), "A4 plays at 440 Hz");
        FUnknownPtr<IMidiMapping> mm(ctl); ParamID bend = 0; check(mm && mm->getMidiControllerAssignment(0, 0, kPitchBend, bend) == kResultTrue, "pitch bend is mapped"); param(bend, 1); run(50); check(level(493.88, out.size() - 9600, 9600) > 20 * level(440, out.size() - 9600, 9600), "full bend raises the note by two semitones"); param(bend, .5);
        Event f{}; f.type = Event::kNoteOffEvent; f.noteOff.pitch = 69; f.noteOff.noteId = 5; ev.addEvent(f); run(200); check(std::fabs(out.back()) < 1e-4, "released note ends");
        // per-note bend on one note of two, as an MPE controller or Cubase sends it
        FUnknownPtr<INoteExpressionController> ne(ctl); check(ne && ne->getNoteExpressionCount(0, 0) == 3, "per-note expression offered");
        Event n1 = e, n2 = e; n1.sampleOffset = n2.sampleOffset = 0; n1.noteOn.pitch = 57; n1.noteOn.noteId = 11; n2.noteOn.pitch = 69; n2.noteOn.noteId = 12; ev.addEvent(n1); ev.addEvent(n2); run(5); Event x{}; x.type = Event::kNoteExpressionValueEvent; x.noteExpressionValue.typeId = kTuningTypeID; x.noteExpressionValue.noteId = 12; x.noteExpressionValue.value = .5 + 3 / 240.; ev.addEvent(x); run(60);
        check(level(523.25, out.size() - 9600, 9600) > 8 * level(1318.5, out.size() - 9600, 9600) / 8 && level(523.25, out.size() - 9600, 9600) > .004 && level(220, out.size() - 9600, 9600) > .01 && level(261.6, out.size() - 9600, 9600) < .1 * level(220, out.size() - 9600, 9600), "one note bends, the other stays"); for (int id : {11, 12}) { f.noteOff.pitch = id == 11 ? 57 : 69; f.noteOff.noteId = id; ev.addEvent(f); } run(700); check(ob.silenceFlags == 3, "reports silence when idle");
        MemoryStream st; comp->getState(&st); st.seek(0, IBStream::kIBSeekSet, nullptr); param(find("Filter Cutoff"), .1); run(1); check(comp->setState(&st) == kResultOk && std::fabs(ctl->getParamNormalized(find("Filter Cutoff")) - .8257) < .01, "state reloads");
        WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "V"; RegisterClassA(&wc); HWND w = CreateWindowA("V", "", WS_POPUP | WS_VISIBLE, 0, 0, 1120, 672, 0, 0, 0, 0);
        for (int k = 0; k < 5; ++k) { IPlugView* v = ctl->createView(ViewType::kEditor); ViewRect r; bool ok = v && v->getSize(&r) == kResultTrue && r.getWidth() >= 1120 && std::abs(r.getWidth() * 672 - r.getHeight() * 1120) < 2240 && v->attached(w, kPlatformTypeHWND) == kResultTrue && GetWindow(w, GW_CHILD); MSG m; for (int i = 0; i < 20; ++i) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); run(1); Sleep(5); } HWND c = GetWindow(w, GW_CHILD); ok &= IsWindow(c) != 0; if (v) { v->removed(); v->release(); } ok &= !IsWindow(c); if (!k || !ok) check(ok, "window opens and closes"); }
        au->setProcessing(false); comp->setActive(false);
    }
    printf("%d failed\n", bad); fflush(stdout); return bad;
}
