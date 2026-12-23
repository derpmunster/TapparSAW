// Loads NiilBongo's VST3 the way a host does: plays it, sends a pad to its own output, saves and reloads, opens
// the window. Exit code = failed checks.
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/common/memorystream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstunits.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include "../engine/Factory.h"
using namespace Steinberg; using namespace Steinberg::Vst;
void* moduleHandle = nullptr;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
static const int kBuses = 17, kLen = 480;
static float chan[kBuses][2][kLen]; static std::vector<float> heard[kBuses]; // what came out of each output
static float sum(int bus, size_t from) { float s = 0; for (size_t i = from; i < heard[bus].size(); ++i) s += std::fabs(heard[bus][i]); return s; }

int main(int, char** argv) {
    { DWORD s = 100; RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\NiilBongo", "Scale", REG_DWORD, &s, 4); }
    std::string err; auto mod = VST3::Hosting::Module::create(argv[1], err); if (!mod) { printf("load: %s\n", err.c_str()); return 99; }
    HostApplication app; PluginContextFactory::instance().setPluginContext(&app);
    for (auto& ci : mod->getFactory().classInfos()) if (ci.category() == kVstAudioEffectClass) {
        check(ci.name() == "NiilBongo" && ci.subCategoriesString() == "Instrument|Drum", "it is the drum instrument NiilBongo");
        auto prov = owned(new PlugProvider(mod->getFactory(), ci, true)); prov->initialize();
        IPtr<IComponent> comp = owned(prov->getComponent()); IPtr<IEditController> ctl = owned(prov->getController()); FUnknownPtr<IAudioProcessor> au(comp); check(comp && ctl && au, "instance created");
        check(comp->getBusCount(kAudio, kOutput) == kBuses && comp->getBusCount(kEvent, kInput) == 1 && comp->getBusCount(kAudio, kInput) == 0, "one note input, the main output and 16 more");
        { BusInfo a{}, b{}; comp->getBusInfo(kAudio, kOutput, 0, a); comp->getBusInfo(kAudio, kOutput, 5, b); check((a.flags & BusInfo::kDefaultActive) && !(b.flags & BusInfo::kDefaultActive) && a.channelCount == 2 && b.channelCount == 2, "only the main output is on to begin with"); }
        check(ctl->getParameterCount() == nb::kNumParams + 1, "the master section, six values per pad, Aggro and the kit list");
        { FUnknownPtr<IUnitInfo> units(ctl); check(units && units->getUnitCount() == 6, "parameters are grouped: master and four banks"); }
        ProcessSetup ps{kRealtime, kSample32, kLen, 48000}; au->setupProcessing(ps); comp->activateBus(kAudio, kOutput, 0, true); comp->activateBus(kEvent, kInput, 0, true); comp->setActive(true); au->setProcessing(true);
        float* ptr[kBuses][2]; AudioBusBuffers ob[kBuses]; for (int b = 0; b < kBuses; ++b) { ptr[b][0] = chan[b][0]; ptr[b][1] = chan[b][1]; ob[b].numChannels = 2; ob[b].channelBuffers32 = ptr[b]; }
        EventList ev; ParameterChanges pc; ProcessContext cx{}; cx.state = ProcessContext::kTempoValid; cx.tempo = 120;
        ProcessData d; d.symbolicSampleSize = kSample32; d.numSamples = kLen; d.numOutputs = kBuses; d.outputs = ob; d.inputEvents = &ev; d.inputParameterChanges = &pc; d.processContext = &cx;
        auto run = [&](int n) { while (n--) { for (auto& b : chan) for (auto& c : b) for (float& x : c) x = 7; au->process(d); for (int b = 0; b < kBuses; ++b) for (int i = 0; i < kLen; ++i) heard[b].push_back(.5f * (chan[b][0][i] + chan[b][1][i])); ev.clear(); pc.clearQueue(); } }; // buffers start out dirty: the plugin must write all of them
        auto param = [&](ParamID id, double v) { int32 i; if (auto* q = pc.addParameterData(id, i)) q->addPoint(0, v, i); };
        auto find = [&](const char* name) { for (int32 i = 0; i < ctl->getParameterCount(); ++i) { ParameterInfo pi; ctl->getParameterInfo(i, pi); std::string s; for (auto* c = pi.title; *c; ++c) s += (char)*c; if (s == name) return pi.id; } return (ParamID)-1; };
        auto hit = [&](int note, float vel = .8f, int at = 0) { Event e{}; e.type = Event::kNoteOnEvent; e.noteOn.pitch = (int16)note; e.noteOn.velocity = vel; e.noteOn.noteId = -1; e.sampleOffset = at; ev.addEvent(e); };
        auto load = [&](const nb::Kit& k) { const auto data = nb::saveKit(k); MemoryStream st; int32 n = (int32)data.size(), w; st.write(&n, 4, &w); st.write((void*)data.data(), n, &w); st.seek(0, IBStream::kIBSeekSet, nullptr); return comp->setState(&st); };
        auto reactivate = [&](int bus, bool on) { au->setProcessing(false); comp->setActive(false); comp->activateBus(kAudio, kOutput, bus, on); comp->setActive(true); au->setProcessing(true); };

        hit(nb::kFirstNote, .8f, 100); run(50);
        { bool silent = true, clean = true; for (int i = 0; i < 100; ++i) silent &= heard[0][i] == 0; for (int b = 1; b < kBuses; ++b) for (float x : heard[b]) clean &= x == 0; int first = 0; while (first < (int)heard[0].size() && heard[0][first] == 0) ++first; check(silent && first >= 100 && first < 180, "a hit starts on its sample, after the limiter's 1.5 ms look-ahead"); check(clean, "the other outputs are silent and written"); }
        run(400); check(std::fabs(heard[0].back()) < 1e-4f && ob[0].silenceFlags == 3 && ob[4].silenceFlags == 3, "the hit ends and the outputs are flagged silent");
        { size_t at = heard[0].size(); hit(nb::kFirstNote, .2f); run(60); const float soft = sum(0, at); at = heard[0].size(); hit(nb::kFirstNote, 1); run(60); check(sum(0, at) > soft * 2, "a harder hit is louder"); run(300); }
        { const ParamID lvl = find("Pad A1 Level"); check(lvl != (ParamID)-1 && find("Pad D16 Reverb") != (ParamID)-1 && find("Volume") == 0, "parameters are named by bank and pad"); const double was = ctl->getParamNormalized(lvl);
          param(lvl, 0); run(1); size_t at = heard[0].size(); hit(nb::kFirstNote); run(60); check(sum(0, at) < 1e-3f, "Pad A1 Level at zero silences the kick"); param(lvl, was); run(200);
          String128 t; ctl->getParamStringByValue(nb::MDlyTime, nb::toNorm(nb::kMasterFields[nb::MDlyTime], 3), t); std::string s; for (auto* c = t; *c; ++c) s += (char)*c; check(s == "1/8 D", "values read in words");
          const ParamID gh = find("Ghost notes"); ctl->getParamStringByValue(gh, .75, t); s.clear(); for (auto* c = t; *c; ++c) s += (char)*c; check(gh == (ParamID)nb::kTuneParam && find("Brush pressure") == (ParamID)nb::kTouchParam + 1 && s == "75 %", "the Touch knobs come after the FX state, one past their engine numbers");
          static const char* const tunes[nb::kTunes] = {"Kick and bass tune", "Snare tune", "Hats tune", "Toms tune", "Percussion tune"}; bool inOrder = true; for (int i = 0; i < nb::kTunes; ++i) inOrder &= find(tunes[i]) == (ParamID)(nb::kTuneParam + i + 1);
          ctl->getParamStringByValue(find("Toms tune"), .75, t); s.clear(); for (auto* c = t; *c; ++c) s += (char)*c; check(inOrder && find("Percussion tune") == (ParamID)nb::kNumParams && s == "+6 st", "the five tuning knobs (1.0.13) come after them, in the window's order"); }
        // a pad on its own output: the main one until the host switches that output on
        { nb::Kit k = nb::factoryKit(0); k.pad[0].fx.output = 3; check(load(k) == kResultOk, "a kit loads as the state"); run(2);
          size_t at = heard[0].size(); hit(nb::kFirstNote); run(60); check(sum(0, at) > 5 && sum(3, at) == 0, "a pad sent to an output that is off plays on the main one"); run(300);
          reactivate(3, true); at = heard[0].size(); hit(nb::kFirstNote); run(60); check(sum(3, at) > 5 && sum(0, at) < 1e-3f, "once the host switches output 3 on, it plays there alone"); run(300);
          MemoryStream st; comp->getState(&st); st.seek(0, IBStream::kIBSeekSet, nullptr); check(load(nb::factoryKit(12)) == kResultOk && comp->setState(&st) == kResultOk, "state saves and reloads");
          at = heard[0].size(); hit(nb::kFirstNote); run(60); check(sum(3, at) > 5, "with the kit and its routing"); run(300); reactivate(3, false);
          uint8_t junk[64] = {9, 9, 9}; MemoryStream js; int32 n = 60, w; js.write(&n, 4, &w); js.write(junk, 60, &w); js.seek(0, IBStream::kIBSeekSet, nullptr); check(comp->setState(&js) != kResultOk, "a state that is not ours is refused"); load(nb::factoryKit(0)); run(2); }
        // the window
        WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "V"; RegisterClassA(&wc); HWND w = CreateWindowA("V", "", WS_POPUP | WS_VISIBLE, 0, 0, 1040, 708, 0, 0, 0, 0);
        for (int k = 0; k < 5; ++k) {
            IPlugView* v = ctl->createView(ViewType::kEditor); ViewRect r; const bool ok = v && v->getSize(&r) == kResultTrue && r.getWidth() == 1040 && r.getHeight() == 708 && v->attached(w, kPlatformTypeHWND) == kResultTrue && GetWindow(w, GW_CHILD);
            MSG m; for (int i = 0; i < 10; ++i) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(5); }
            if (k == 0) { check(ok, "the window opens at its own size"); HWND c = GetWindow(w, GW_CHILD); size_t at = heard[0].size(); const LPARAM p = MAKELPARAM(20 + 2 * 116 + 54, 76 + 3 * 116 + 30); SendMessageA(c, WM_LBUTTONDOWN, MK_LBUTTON, p); SendMessageA(c, WM_LBUTTONUP, 0, p); run(60); check(sum(0, at) > 5, "clicking a pad in the window plays it");
                { for (int i = 0; i < 3; ++i) PostMessageA(c, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(c, WM_KEYDOWN, VK_RETURN, 0); const LPARAM o = MAKELPARAM(976, 86); SendMessageA(c, WM_LBUTTONDOWN, MK_LBUTTON, o); SendMessageA(c, WM_LBUTTONUP, 0, o); // 1.0.14: the menu's Main, Out 1, Out 2
                  MemoryStream st; comp->getState(&st); int32 n; memcpy(&n, st.getData(), 4); nb::Kit is; nb::loadKit(is, (const uint8_t*)st.getData() + 4, n); check(is.pad[2].fx.output == 2 && is.pad[1].fx.output == 0, "the Out button sends the selected pad to an output"); } }
            if (v) { v->removed(); v->release(); } if (k == 4) check(ok && !GetWindow(w, GW_CHILD), "the window survives reopening");
        }
        au->setProcessing(false); comp->setActive(false);
    }
    printf("%d failed\n", bad); fflush(stdout); return bad;
}
