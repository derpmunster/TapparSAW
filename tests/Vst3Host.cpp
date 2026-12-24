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
        { // the keyboard under the window plays through the same voices as the host's notes, and says its new size
            RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Keyboard"); RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Keyboard octave"); SetWindowPos(w, nullptr, 0, 0, 1120, 780, SWP_NOMOVE | SWP_NOZORDER);
            IPlugView* v = ctl->createView(ViewType::kEditor); v->attached(w, kPlatformTypeHWND); HWND c = GetWindow(w, GW_CHILD); MSG m; auto pump = [&] { for (int i = 0; i < 10; ++i) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(5); } };
            auto click = [&](int x, int y) { SendMessageA(c, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y)); SendMessageA(c, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); pump(); };
            param(bend, .5); run(20); click(1060, 658); ViewRect r; v->getSize(&r); RECT cr; GetClientRect(c, &cr); printf("      with the keyboard: view %dx%d, window %ldx%ld\n", r.getWidth(), r.getHeight(), cr.right, cr.bottom); check(r.getHeight() == 780 && cr.bottom == 780, "the Keyboard button makes the window taller, and the view says so");
            run(100); const size_t o = out.size(); SendMessageA(c, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(637, 742)); run(60); const double c4 = level(261.63, o + 9600, 9600);
            SendMessageA(c, WM_LBUTTONUP, 0, MAKELPARAM(637, 742)); run(200); printf("      C4 from the window %.3f, after letting go %.6f\n", c4, std::fabs(out.back())); check(c4 > .01 && std::fabs(out.back()) < 1e-4, "a click on a key plays it and letting go ends it");
            click(1060, 658); v->getSize(&r); check(r.getHeight() == 672, "and the button hides it again"); v->removed(); v->release(); SetWindowPos(w, nullptr, 0, 0, 1120, 672, SWP_NOMOVE | SWP_NOZORDER);
        }
        { // the keyboard's program change, which a host hands over as a parameter: up is the next preset, down the previous, and the host hears every value
          ParamID prog = 0; check(mm->getMidiControllerAssignment(0, 0, kCtrlProgramChange, prog) == kResultTrue, "program change is mapped"); ParameterChanges told; d.outputParameterChanges = &told;
          auto first = [&](int p) { double v = -1; if (auto* q = told.getParameterData(p)) { int32 o; q->getPoint(0, o, v); } return v; }; // parameters come out in order, so index = number
          param(prog, 5 / 127.); run(1); const int n1 = told.getParameterCount(); const double a = first(5), a2 = first(40); told.clearQueue(); param(prog, 6 / 127.); run(1); const double b = first(5), b2 = first(40); told.clearQueue(); param(prog, 5 / 127.); run(1); const double c = first(5), c2 = first(40); told.clearQueue(); param(prog, 5 / 127.); run(1);
          printf("      program change: the host is told %d values\n", n1); check(n1 > 100 && a == c && a2 == c2 && (a != b || a2 != b2) && told.getParameterCount() == 0, "program change up and down steps through the presets with the window closed"); d.outputParameterChanges = nullptr; }
        { // automation as lines, and the pedal at its own sample (1.17). Until 1.16 the last point of a block counted from the block's start
            au->setProcessing(false); comp->setActive(false); ProcessSetup big{kRealtime, kSample32, 4800, 48000}; au->setupProcessing(big); comp->setActive(true); au->setProcessing(true);
            static float BL[4800], BR[4800]; float* bch[2] = {BL, BR}; ob.channelBuffers32 = bch; d.numSamples = 4800; auto block = [&] { au->process(d); ev.clear(); pc.clearQueue(); };
            auto point = [&](ParamID id, int at, double v) { int32 i; if (auto* q = pc.addParameterData(id, i)) q->addPoint(at, v, i); };
            auto loud = [&](int from) { double s = 0; for (int i = 0; i < 480; ++i) s += BL[from + i] * BL[from + i]; return 10 * std::log10(s / 480 + 1e-20); };
            st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); const ParamID vol = find("Master Volume"); point(find("Amp Sustain"), 0, 1); point(vol, 0, .25); Event a = e; a.sampleOffset = 0; ev.addEvent(a); block(); block(); const double soft = loud(4320);
            point(vol, 4799, .75); block(); const double early = loud(0) - soft, half = loud(2160) - soft; block(); const double full = loud(4320) - soft; printf("      a line of 24 dB over a block of 4,800 samples: %.1f dB at its start, %.1f half-way, %.1f after it\n", early, half, full);
            check(early < 4 && half > 8 && half < 13 && std::fabs(full - 24) < 1, "an automation line rises through the block, not at its start");
            point(vol, 2399, .75); point(vol, 2400, .25); block(); const double before = loud(1760) - soft, after = loud(4320) - soft; printf("      a jump at sample 2,400: %.1f dB before it, %.1f after\n", before, after); check(std::fabs(before - 24) < 1 && std::fabs(after) < 1, "a jump comes where it is drawn");
            block(); point(vol, 0, .5); block(); const double one = loud(960) - soft; point(vol, 0, .75); block(); const double two = loud(2160) - soft; point(vol, 0, .25); block(); block(); printf("      one value for each block: %.1f dB soon after the first, %.1f half-way through the second\n", one, two);
            check(std::fabs(one - 12) < 1 && two > 14 && two < 20, "a single value counts at once, a stream of them glides from block to block");
            ParamID foot = 0; check(mm->getMidiControllerAssignment(0, 0, kCtrlSustainOnOff, foot) == kResultTrue, "the sustain pedal is mapped"); Event off{}; off.type = Event::kNoteOffEvent; off.noteOff.pitch = 69; off.noteOff.noteId = 5;
            point(foot, 0, 1); block(); ev.addEvent(off); block(); block(); const double held = loud(4320) - soft; point(foot, 100, 0); point(foot, 300, 1); block(); for (int i = 0; i < 40; ++i) block(); const double gone = loud(4320) - soft; point(foot, 0, 0); block();
            printf("      a note under the pedal %.1f dB, after the pedal was lifted for 200 samples within a block %.0f dB\n", held, gone); check(std::fabs(held) < 1 && gone < -60, "a pedal lifted and put down within one block ends the notes it held");
            point(vol, 4799, .75); a.sampleOffset = 1234; ev.addEvent(a); block(); bool quiet = true; for (int i = 0; i < 1234; ++i) quiet &= std::fabs(BL[i]) < 1e-6f; check(quiet && std::fabs(BL[1234 + 60]) > 1e-6f, "a note starts on its sample while a line moves");
            off.sampleOffset = 0; ev.addEvent(off); block();
            { // what a host's stop and panic buttons send (1.17; until 1.16 a note without an end rang on for ever): 123 lets every note go, 120 cuts it off, 121 also puts the wheels and the pedal back
                ParamID stop = 0, cut = 0, reset = 0; const bool mapped = mm->getMidiControllerAssignment(0, 0, kCtrlAllNotesOff, stop) == kResultTrue && mm->getMidiControllerAssignment(0, 0, kCtrlAllSoundsOff, cut) == kResultTrue && mm->getMidiControllerAssignment(0, 0, kCtrlResetAllCtrlers, reset) == kResultTrue;
                auto calm = [&] { for (int i = 0; i < 40; ++i) block(); }; Event n = a; n.sampleOffset = 0; point(vol, 0, .5); calm(); ev.addEvent(n); block(); block(); const double on = loud(4320); point(stop, 0, 0); calm(); const double let = loud(4320);
                point(foot, 0, 1); point(find("Amp Release"), 0, 1); ev.addEvent(n); block(); ev.addEvent(off); block(); block(); const double rings = loud(4320); point(cut, 0, 0); block(); const double shut = loud(960); point(find("Amp Release"), 0, 0); point(foot, 0, 0); calm();
                point(bend, 0, 1); point(foot, 0, 1); ev.addEvent(n); block(); ev.addEvent(off); block(); point(reset, 0, 0); calm(); const double end = loud(4320); ev.addEvent(n); const size_t from = out.size(); for (int i = 0; i < 4; ++i) { block(); out.insert(out.end(), BL, BL + 4800); } const double la = level(440, from + 4800, 9600), si = level(493.88, from + 4800, 9600); ev.addEvent(off); calm();
                printf("      a held note %.0f dB, after all notes off %.0f; one on the pedal %.0f, 20 ms after all sound off %.0f; one bent and on the pedal after reset controllers %.0f, the next one at 440 Hz %.3f, bent %.4f\n", on, let, rings, shut, end, la, si);
                check(mapped && on > -60 && let < -90 && rings > -60 && shut < -120 && end < -90 && la > 20 * si, "a host's all notes off, all sound off and reset controllers do what they say");
                // switched off while notes ring on the pedal: when it is on again nothing old comes out, and the pedal is up
                point(foot, 0, 1); ev.addEvent(n); block(); ev.addEvent(off); block(); const double was = loud(4320); au->setProcessing(false); comp->setActive(false); comp->setActive(true); au->setProcessing(true); block(); const double start = loud(0); ev.addEvent(n); block(); const double plays = loud(4320); ev.addEvent(off); calm(); const double ends = loud(4320);
                printf("      ringing on the pedal %.0f dB, switched off and on: its first moment %.0f dB, the next note %.0f and let go %.0f\n", was, start, plays, ends); check(was > -60 && start < -120 && plays > -60 && ends < -90, "switched off and on with the pedal down, it is silent, plays, and the pedal is up"); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); block(); }
            // anything a host might send: blocks of 0 to 4,800 samples, points and notes in any order, some beyond the block's end, every knob, the pedal, the wheels and program changes
            uint32_t dice = 7; auto rnd = [&](int n) { dice = dice * 1664525u + 1013904223u; return (int)((dice >> 8) % (uint32_t)n); }; ParamID wheel = 0, prog = 0; mm->getMidiControllerAssignment(0, 0, kCtrlModWheel, wheel); mm->getMidiControllerAssignment(0, 0, kCtrlProgramChange, prog);
            bool finite = true; float peak = 0; int points = 0; const int knobs = ctl->getParameterCount();
            for (int k = 0; k < 1500; ++k) { const int n = rnd(12) ? 1 + rnd(rnd(5) ? 300 : 4800) : 0; d.numSamples = n;
                for (int j = rnd(4); j--;) { ParameterInfo pi; ctl->getParameterInfo(rnd(knobs), pi); const int which = rnd(12); const ParamID id = which == 0 ? foot : which == 1 ? bend : which == 2 ? wheel : which == 3 && k % 9 == 0 ? prog : pi.id; for (int c = 1 + rnd(4), at = 0; c--; at += rnd(n / 2 + 20)) { point(id, at, rnd(1001) / 1000.); ++points; } }
                for (int j = rnd(3); j--;) { Event x{}; x.sampleOffset = rnd(n + 9); if (rnd(2)) { x.type = Event::kNoteOnEvent; x.noteOn.pitch = (int16)(30 + rnd(60)); x.noteOn.velocity = rnd(100) / 99.f; x.noteOn.noteId = -1; } else { x.type = Event::kNoteOffEvent; x.noteOff.pitch = (int16)(30 + rnd(60)); x.noteOff.noteId = -1; } ev.addEvent(x); }
                block(); for (int i = 0; i < n; ++i) { finite &= std::isfinite(BL[i]) && std::isfinite(BR[i]); peak = std::max(peak, std::max(std::fabs(BL[i]), std::fabs(BR[i]))); } }
            printf("      random playing: 1,500 blocks, %d points of automation, peak %.2f\n", points, peak); check(finite && peak > .01f && peak < 8, "random automation, notes and block sizes do no harm");
            point(foot, 0, 0); d.numSamples = 4800; block(); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); ob.channelBuffers32 = ch; d.numSamples = 480;
        }
        au->setProcessing(false); comp->setActive(false);
    }
    printf("%d failed\n", bad); fflush(stdout); return bad;
}
