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
#include "pluginterfaces/vst/ivstcontextmenu.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include "../engine/Factory.h"
#include "../engine/KitSwitch.h"
using namespace Steinberg; using namespace Steinberg::Vst;
void* moduleHandle = nullptr;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
static const int kBuses = 17, kLen = 480;
static float chan[kBuses][2][kLen]; static std::vector<float> heard[kBuses]; // what came out of each output
static float sum(int bus, size_t from) { float s = 0; for (size_t i = from; i < heard[bus].size(); ++i) s += std::fabs(heard[bus][i]); return s; }

// Of the song's tempo, place and state, this host hands over only what the plugin asks for, as VST 3.7 lets it
static tresult process(IAudioProcessor* au, ProcessData& d) {
    using Need = IProcessContextRequirements; FUnknownPtr<Need> asks(au); const uint32 needs = asks ? asks->getProcessContextRequirements() : 0;
    ProcessContext all = *d.processContext, c{}; c.sampleRate = all.sampleRate; c.projectTimeSamples = all.projectTimeSamples; // these two are always there
    if (needs & Need::kNeedTransportState) c.state |= all.state & (ProcessContext::kPlaying | ProcessContext::kCycleActive | ProcessContext::kRecording);
    if (needs & Need::kNeedTempo) { c.state |= all.state & ProcessContext::kTempoValid; c.tempo = all.tempo; }
    if (needs & Need::kNeedProjectTimeMusic) { c.state |= all.state & ProcessContext::kProjectTimeMusicValid; c.projectTimeMusic = all.projectTimeMusic; }
    if (needs & Need::kNeedCycleMusic) { c.state |= all.state & ProcessContext::kCycleValid; c.cycleStartMusic = all.cycleStartMusic; c.cycleEndMusic = all.cycleEndMusic; }
    auto* const was = d.processContext; d.processContext = &c; const tresult r = au->process(d); d.processContext = was; return r;
}

// The host's side of the knobs: what it is told, in order, and the knob and the window that its own menu is wanted for
struct HostMenu : IContextMenu {
    tresult PLUGIN_API queryInterface(const TUID, void** o) override { *o = nullptr; return kNoInterface; } uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; }
    int32 PLUGIN_API getItemCount() override { return 0; } tresult PLUGIN_API getItem(int32, Item&, IContextMenuTarget**) override { return kResultFalse; } tresult PLUGIN_API addItem(const Item&, IContextMenuTarget*) override { return kResultOk; }
    tresult PLUGIN_API removeItem(const Item&, IContextMenuTarget*) override { return kResultOk; } tresult PLUGIN_API popup(UCoord, UCoord) override { return kResultOk; }
};
struct Handler : IComponentHandler, IComponentHandler3 {
    std::string log; ParamID turned = kNoParamId, asked = kNoParamId; IPlugView* window = nullptr; int starts = 0; HostMenu menu; // log: b, p and e for the beginning of an edit, a value and the end
    tresult PLUGIN_API queryInterface(const TUID iid, void** o) override { QUERY_INTERFACE(iid, o, IComponentHandler::iid, IComponentHandler) QUERY_INTERFACE(iid, o, IComponentHandler3::iid, IComponentHandler3) *o = nullptr; return kNoInterface; }
    uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; } IContextMenu* PLUGIN_API createContextMenu(IPlugView* v, const ParamID* id) override { window = v; asked = id ? *id : kNoParamId; return &menu; }
    tresult PLUGIN_API beginEdit(ParamID id) override { log += 'b'; turned = id; return kResultOk; } tresult PLUGIN_API performEdit(ParamID id, ParamValue) override { log += id == turned ? 'p' : '?'; return kResultOk; }
    tresult PLUGIN_API endEdit(ParamID id) override { log += id == turned ? 'e' : '?'; return kResultOk; } tresult PLUGIN_API restartComponent(int32 flags) override { starts += (flags & kLatencyChanged) != 0; return kResultOk; }
};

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
        auto run = [&](int n) { while (n--) { for (auto& b : chan) for (auto& c : b) for (float& x : c) x = 7; process(au, d); for (int b = 0; b < kBuses; ++b) for (int i = 0; i < kLen; ++i) heard[b].push_back(.5f * (chan[b][0][i] + chan[b][1][i])); ev.clear(); pc.clearQueue(); } }; // buffers start out dirty: the plugin must write all of them
        auto param = [&](ParamID id, double v) { int32 i; if (auto* q = pc.addParameterData(id, i)) q->addPoint(0, v, i); };
        auto find = [&](const char* name) { for (int32 i = 0; i < ctl->getParameterCount(); ++i) { ParameterInfo pi; ctl->getParameterInfo(i, pi); std::string s; for (auto* c = pi.title; *c; ++c) s += (char)*c; if (s == name) return pi.id; } return (ParamID)-1; };
        auto hit = [&](int note, float vel = .8f, int at = 0) { Event e{}; e.type = Event::kNoteOnEvent; e.noteOn.pitch = (int16)note; e.noteOn.velocity = vel; e.noteOn.noteId = -1; e.sampleOffset = at; ev.addEvent(e); };
        auto load = [&](const nb::Kit& k) { const auto data = nb::saveKit(k); MemoryStream st; int32 n = (int32)data.size(), w; st.write(&n, 4, &w); st.write((void*)data.data(), n, &w); st.seek(0, IBStream::kIBSeekSet, nullptr); return comp->setState(&st); };
        auto reactivate = [&](int bus, bool on) { au->setProcessing(false); comp->setActive(false); comp->activateBus(kAudio, kOutput, bus, on); comp->setActive(true); au->setProcessing(true); };

        hit(nb::kFirstNote, .8f, 100); run(50);
        { bool silent = true, clean = true; for (int i = 0; i < 100; ++i) silent &= heard[0][i] == 0; for (int b = 1; b < kBuses; ++b) for (float x : heard[b]) clean &= x == 0; int first = 0; while (first < (int)heard[0].size() && heard[0][first] == 0) ++first; check(silent && first >= 100 && first < 180, "a hit starts on its sample, after the limiter's 1.5 ms look-ahead"); check(clean, "the other outputs are silent and written"); }
        run(400); check(std::fabs(heard[0].back()) < 1e-4f && ob[0].silenceFlags == 3 && ob[4].silenceFlags == 3, "the hit ends and the outputs are flagged silent"); check(au->getTailSamples() == kInfiniteTail, "and the host is asked to go on asking for sound: a pad clicked in the window plays at any time");
        { size_t at = heard[0].size(); hit(nb::kFirstNote, .2f); run(60); const float soft = sum(0, at); at = heard[0].size(); hit(nb::kFirstNote, 1); run(60); check(sum(0, at) > soft * 2, "a harder hit is louder"); run(300); }
        { const ParamID lvl = find("Pad A1 Level"); check(lvl != (ParamID)-1 && find("Pad D16 Reverb") != (ParamID)-1 && find("Volume") == 0, "parameters are named by bank and pad"); const double was = ctl->getParamNormalized(lvl);
          param(lvl, 0); run(1); size_t at = heard[0].size(); hit(nb::kFirstNote); run(60); check(sum(0, at) < 1e-3f, "Pad A1 Level at zero silences the kick"); param(lvl, was); run(200);
          String128 t; ctl->getParamStringByValue(nb::MDlyTime, nb::toNorm(nb::kMasterFields[nb::MDlyTime], 3), t); std::string s; for (auto* c = t; *c; ++c) s += (char)*c; check(s == "1/8 D", "values read in words");
          { const auto typed = [&](int p, const char16_t* text) { ParamValue v = -1; String128 in{}; for (int i = 0; text[i]; ++i) in[i] = (TChar)text[i]; const auto r = ctl->getParamValueByString((ParamID)p, in, v); return r == kResultOk ? nb::fromNorm(nb::paramField(p), (float)v) : -1e9f; }; const int pad = nb::kNumMaster;
            check(std::fabs(typed(pad + nb::PCutoff, u"1,5") - 1500) < 1 && std::fabs(typed(pad + nb::PCutoff, u"450") - 450) < 1 && std::fabs(typed(pad + nb::PPan, u"L30") + .3f) < 1e-3f && typed(nb::MDlyTime, u"1/8 d") == 3 && typed(pad + nb::PCutoff, u"abc") < -1e8f, "and are read as people write them, with a point or a comma"); }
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
        // 1.0.14: a groove goes with the song and the echo with its tempo, in a host that hands over only what it is asked for
        { auto song = std::make_unique<nb::Drums>(); { std::lock_guard<std::mutex> g(song->edit); song->kit = nb::factoryKit(20); song->setGroove(20 * 16); } song->follow = true; const auto data = nb::saveState(*song);
          MemoryStream st; int32 n = (int32)data.size(), w; st.write(&n, 4, &w); st.write((void*)data.data(), n, &w); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); run(300);
          size_t at = heard[0].size(); run(200); const float stands = sum(0, at); cx.state |= ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid; at = heard[0].size(); for (int i = 0; i < 200; ++i) { run(1); cx.projectTimeMusic += kLen / 48000. * cx.tempo / 60; } const float plays = sum(0, at);
          cx.state = ProcessContext::kTempoValid; cx.projectTimeMusic = 0; check(stands == 0 && plays > 100, "a groove begins with the song");
          nb::Kit k = nb::factoryKit(0); for (nb::Sound& s : k.pad[0].layer) s.on = 0; nb::Sound& s = k.pad[0].layer[0]; s = nb::Sound(); s.tune = 1000; s.decay = .01f; k.pad[0].fx.delay = 1; k.master[nb::MDlyTime] = 2; k.master[nb::MDlyLevel] = 1; load(k); double off = 0; // an eighth note
          for (const double bpm : {90., 150.}) { cx.tempo = bpm; run(300); at = heard[0].size(); hit(nb::kFirstNote, 1); run(50); size_t first = at, echo = at + 7200; for (size_t i = at; i < heard[0].size(); ++i) { size_t& loudest = i < at + 4800 ? first : echo; if ((i < at + 4800 || i >= at + 7200) && std::fabs(heard[0][i]) > std::fabs(heard[0][loudest])) loudest = i; }
            std::printf("      at %.0f BPM the echo comes %.1f ms after its hit\n", bpm, (echo - first) / 48.); off = std::max(off, std::fabs((echo - first) / 48000. - 30 / bpm)); }
          check(off < .002, "and the echo keeps the song's tempo"); cx.tempo = 120; load(nb::factoryKit(0)); run(300); }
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
        // 1.0.14: what the fault hunt found (dev/vstmonkey.cpp)
        { Handler says; ctl->setComponentHandler(&says); const ParamID list = find("Kit"), fx = find("FX"), level = find("Pad A1 Level"); auto now = std::make_unique<nb::Drums>();
          auto kit = [&]() -> const nb::Kit& { MemoryStream st; comp->getState(&st); int32 n; memcpy(&n, st.getData(), 4); nb::loadState(*now, (const uint8_t*)st.getData() + 4, n); return now->kit; };
          auto same = [&] { kit(); int off = 0; for (int p = 0; p < nb::kNumParams; ++p) off += std::fabs(ctl->getParamNormalized(p >= nb::kFxParam ? p + 1 : p) - now->get(p)) > 1e-4; return off == 0; }; // the host reads what is in
          auto values = [&] { std::vector<std::pair<ParamID, double>> v; for (int32 i = 0; i < ctl->getParameterCount(); ++i) { ParameterInfo pi; ctl->getParameterInfo(i, pi); v.push_back({pi.id, ctl->getParamNormalized(pi.id)}); } return v; };
          auto rest = [&] { run(110); Sleep(1100); }; // a second of sound and a second of time after a project was opened: from here on the host's list is the user's
          load(nb::factoryKit(0)); rest(); param(list, 5 / 22.); run(1); ctl->setParamNormalized(list, 5 / 22.); check(nb::factoryIndexOf(kit()) == nb::kitAt(5) && same(), "after a kit was picked by automation, the host reads the new kit's values");
          param(fx, 2 / 3.); run(1); ctl->setParamNormalized(fx, 2 / 3.); check(kit().fxIndex() == 2 && same(), "and after an FX state, the new state's"); ctl->setParamNormalized(fx, 0); check(kit().fxIndex() == 0 && same(), "an FX state picked in the host's own list is in at once");
          { nb::Kit own = nb::factoryKit(7); strcpy(own.name, "My own kit"); own.pad[0].layer[0].tune = 61; load(own); MemoryStream st; comp->getState(&st); const auto all = values(); bool stays = true;
            for (int way = 0; way < 3; ++way) { load(nb::factoryKit(12)); run(1); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); if (way != 1) for (auto& v : all) param(v.first, v.second); run(1); if (way != 0) for (auto& v : all) ctl->setParamNormalized(v.first, v.second);
                stays &= !strcmp(kit().name, "My own kit") && now->kit.pad[0].layer[0].tune == 61 && same(); }
            check(stays, "a host that puts back every value it knows after opening a project leaves a kit of your own in");
            // Cubase sends an instrument a program of its own accord right after it has opened a project: here the first of the list, then two more, in the first block or a moment later, and each one to the window's side too
            stays = true; for (const int wait : {0, 60}) { load(nb::factoryKit(12)); run(1); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); run(wait); for (const int k : {0, 3, 22}) { param(list, k / 22.); run(3); ctl->setParamNormalized(list, k / 22.); stays &= !strcmp(kit().name, "My own kit") && now->kit.pad[0].layer[0].tune == 61 && same(); } }
            check(stays, "a program that the host sends of its own accord right after opening a project doesn't replace the project's kit"); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st);
            cx.state |= ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid; cx.projectTimeMusic = 0; param(list, 6 / 22.); run(1); cx.state = ProcessContext::kTempoValid; ctl->setParamNormalized(list, 6 / 22.); check(nb::factoryIndexOf(kit()) == nb::kitAt(6) && same(), "but one in the song counts as soon as the song plays");
            rest(); ctl->setParamNormalized(list, 9 / 22.); check(nb::factoryIndexOf(kit()) == nb::kitAt(9) && same(), "and picking another kit from its list still brings that one in"); }
          { String128 t; check(ctl->getParamStringByValue(list, -.2, t) == kResultOk && t[0] == 'H' && ctl->getParamStringByValue(list, NAN, t) == kResultOk, "the kit list has a name for a value below its first"); param(level, NAN); param(list, NAN); run(2); check(nb::factoryIndexOf(kit()) == nb::kitAt(9) && same(), "a value that is no number changes nothing"); }
          { au->setProcessing(false); comp->setActive(false); says.starts = 0; au->setupProcessing(ps); check(says.starts == 0, "set up again as it was, it doesn't ask the host to start over"); ps.sampleRate = 96000; au->setupProcessing(ps); check(says.starts == 1, "with another delay it does, once");
            ps.sampleRate = 48000; au->setupProcessing(ps); comp->setActive(true); au->setProcessing(true); }
          IPlugView* v = ctl->createView(ViewType::kEditor); v->attached(w, kPlatformTypeHWND); HWND c = GetWindow(w, GW_CHILD); auto at = [&](UINT m, int x, int y, WPARAM k = 0) { SendMessageA(c, m, k, MAKELPARAM(x, y)); };
          auto right = [&](int x, int y) { says.window = nullptr; says.asked = kNoParamId; PostMessageA(c, WM_KEYDOWN, VK_ESCAPE, 0); at(WM_RBUTTONDOWN, x, y); at(WM_RBUTTONUP, x, y); MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); }; // Escape: should a menu of NiilBongo's own open, it closes
          at(WM_LBUTTONDOWN, 769, 32, MK_LBUTTON); at(WM_LBUTTONUP, 769, 32); const int x = 530, y = 208; // the first knob of the Touch page
          right(x, y); says.log.clear(); at(WM_LBUTTONDOWN, x, y, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 20, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 40, MK_LBUTTON); at(WM_LBUTTONUP, x, y - 40); check(says.log == "bppe" && says.turned == find("Brush pressure"), "a drag on the Touch page is one edit of that knob");
          check(says.asked == says.turned && says.window == v, "and a right click there opens the host's menu for the same one"); says.log.clear(); at(WM_LBUTTONDBLCLK, x, y, MK_LBUTTON); at(WM_LBUTTONUP, x, y); check(says.log == "bpe", "a double click is a whole edit, with its beginning and end");
          { IPlugView* second = ctl->createView(ViewType::kEditor); ViewRect r; second->getSize(&r); second->release(); right(x, y); check(says.window == v, "a second window, made only to ask its size, doesn't cut the first one off"); }
          v->removed(); v->release(); ctl->setComponentHandler(nullptr); }
        au->setProcessing(false); comp->setActive(false);
    }
    printf("%d failed\n", bad); fflush(stdout); return bad;
}
