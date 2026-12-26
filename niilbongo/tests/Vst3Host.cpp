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
#include <atomic>
#include <cmath>
#include <cstdio>
#include <thread>
#include "../engine/Factory.h"
#include "../engine/KitSwitch.h"
#include "Stuck.h"
using namespace Steinberg; using namespace Steinberg::Vst;
void* moduleHandle = nullptr;
static Stuck stuck(120); static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); stuck.alive(); if (!c) ++bad; }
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
struct Handler : IComponentHandler, IComponentHandler3, IUnitHandler {
    std::string log; std::vector<std::pair<ParamID, double>> edits; ParamID turned = kNoParamId, asked = kNoParamId; IPlugView* window = nullptr; int starts = 0; HostMenu menu; // log: b, p and e for the beginning of an edit, a value and the end. edits: the values, on their way to the sound
    tresult PLUGIN_API queryInterface(const TUID iid, void** o) override { QUERY_INTERFACE(iid, o, IComponentHandler::iid, IComponentHandler) QUERY_INTERFACE(iid, o, IComponentHandler3::iid, IComponentHandler3) QUERY_INTERFACE(iid, o, IUnitHandler::iid, IUnitHandler) *o = nullptr; return kNoInterface; }
    IUnitInfo* units = nullptr; int namesTold = 0; std::u16string keys[128]; // 1.0.15: the names of the piano roll's keys, read anew whenever the plugin says that they have changed, and of the first program, whichever kit is in: JUCE's hosts do so
    void readNames() { ProgramListInfo list{}; units->getProgramListInfo(0, list); for (int k = 0; k < 128; ++k) { String128 t{}; const bool named = units->hasProgramPitchNames(list.id, 0) == kResultTrue && units->getProgramPitchName(list.id, 0, (int16)k, t) == kResultOk; keys[k] = named ? (const char16_t*)t : u""; } }
    tresult PLUGIN_API notifyUnitSelection(UnitID) override { return kResultOk; } tresult PLUGIN_API notifyProgramListChange(ProgramListID, int32) override { ++namesTold; if (units) readNames(); return kResultOk; }
    uint32 PLUGIN_API addRef() override { return 1; } uint32 PLUGIN_API release() override { return 1; } IContextMenu* PLUGIN_API createContextMenu(IPlugView* v, const ParamID* id) override { window = v; asked = id ? *id : kNoParamId; return &menu; }
    tresult PLUGIN_API beginEdit(ParamID id) override { log += 'b'; turned = id; return kResultOk; } tresult PLUGIN_API performEdit(ParamID id, ParamValue v) override { log += id == turned ? 'p' : '?'; edits.push_back({id, v}); return kResultOk; }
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
          static const char* const tunes[nb::kTunes] = {"Kick and bass tune", "Snare tune", "Hats tune", "Toms tune", "Percussion tune", "Key"}; bool inOrder = true; for (int i = 0; i < nb::kTunes; ++i) inOrder &= find(tunes[i]) == (ParamID)(nb::kTuneParam + i + 1);
          ctl->getParamStringByValue(find("Toms tune"), .75, t); s.clear(); for (auto* c = t; *c; ++c) s += (char)*c; check(inOrder && find("Key") == (ParamID)nb::kNumParams && s == "+6 st", "the five tuning knobs (1.0.13) come after them, in the window's order"); }
        { // 1.1.0: a pad on the lower keys is played as a melody, and a host's fine tuning of a note bends it (a semitone here)
          auto own = std::make_unique<nb::Drums>(); own->kit = nb::factoryKit(24); own->kit.applyFx(0); own->kit.lower = 16; /* the timpani, whose note stands clear of its neighbors */ const auto data = nb::saveState(*own); MemoryStream st; int32 n = (int32)data.size(), w; st.write(&n, 4, &w); st.write((void*)data.data(), n, &w); st.seek(0, IBStream::kIBSeekSet, nullptr); const bool in = comp->setState(&st) == kResultOk; run(8);
          const auto power = [&](size_t from, int note) { double all = 0; for (int part = 1; part <= 16; part *= 2) { const double step = 6.283185307 * part * 440 * std::exp2((note - 69) / 12.) / 48000; double re = 0, im = 0; for (size_t i = from + 4800; i < heard[0].size(); ++i) re += heard[0][i] * std::cos(step * i), im += heard[0][i] * std::sin(step * i); all += re * re + im * im; } return all; };
          const auto plays = [&](int note, float cents) { const size_t at = heard[0].size(); hit(note); if (cents) { Event e{}; ev.getEvent(0, e); e.noteOn.tuning = cents; ev.clear(); ev.addEvent(e); } run(48000 / kLen); const double a = power(at, 38), b = power(at, 39); run(4 * 48000 / kLen); return a > 20 * b ? 38 : b > 20 * a ? 39 : 0; };
          const int plain = plays(38, 0), next = plays(39, 0), bent = plays(38, 100); if (plain != 38 || next != 39 || bent != 39) printf("      key 38 plays %d, key 39 %d, key 38 a semitone up %d\n", plain, next, bent); check(in && plain == 38 && next == 39 && bent == 39, "a pad on the lower keys plays the note of the key, with the host's fine tuning"); load(nb::factoryKit(0)); run(8); }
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
        // 1.0.15: a host that counts channels where the number of outputs belongs (Carla 2.5.10's own VST3 part: 34) and hands over one. What lies behind it in memory is none of ours
        { static float big[2][512]; float* two[2] = {big[0], big[1]}; AudioBusBuffers row[34]; std::memset((void*)row, 0xCC, sizeof row); row[0] = AudioBusBuffers(); row[0].numChannels = 2; row[0].channelBuffers32 = two; ProcessData x = d; x.numSamples = 512; x.numOutputs = 34; x.outputs = row;
          run(300); hit(nb::kFirstNote, .9f); float loud = 0; for (int i = 0; i < 20; ++i) { process(au, x); ev.clear(); for (float v : big[0]) loud = std::max(loud, std::fabs(v)); } bool kept = true; for (size_t i = sizeof row[0]; i < sizeof row; ++i) kept &= ((const uint8_t*)row)[i] == 0xCC;
          check(loud > .05f && kept, "a host that says 34 outputs and hands over one hears the kit on it"); run(300); }
        { // 1.0.15: two notes that overlap on one pad. Where the host numbers its notes, the end of one leaves the next one alone; without numbers it ends both, as it always did
          auto song = std::make_unique<nb::Drums>(); { std::lock_guard<std::mutex> g(song->edit); song->kit = nb::factoryKit(20); } int pad = 0; while (std::strcmp(song->kit.pad[pad].name, "Crash")) ++pad; const int note = (int)song->kit.pad[pad].fx.note; const auto now = nb::saveState(*song); song->ends = false; const auto before = nb::saveState(*song);
          auto send = [&](bool on, int32 id, float vel = 0) { Event n{}; n.type = on ? Event::kNoteOnEvent : Event::kNoteOffEvent; if (on) { n.noteOn.pitch = (int16)note; n.noteOn.velocity = vel; n.noteOn.noteId = id; } else { n.noteOff.pitch = (int16)note; n.noteOff.noteId = id; } ev.addEvent(n); };
          auto crash = [&](const std::vector<uint8_t>& in, bool under, int32 one, int32 two) { MemoryStream st; int32 n = (int32)in.size(), w; st.write(&n, 4, &w); st.write((void*)in.data(), n, &w); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); comp->setActive(false); comp->setActive(true);
              if (under) send(true, one, .3f); run(50); send(true, two, .9f); run(20); if (under) send(false, one); run(60); const size_t at = heard[0].size(); run(100); double e = 1e-9; for (size_t i = at; i < heard[0].size(); ++i) e += heard[0][i] * heard[0][i]; send(false, two); run(1); return 10 * std::log10(e); }; // how loud a crash that is held rings, .8 to 1.8 s after its strike; under: a note before it on the same pad ends .2 s into it
          const double alone = crash(now, false, 0, 7), numbered = crash(now, true, 5, 7), none = crash(now, true, -1, -1), same = crash(now, true, 0, 0), older = crash(before, true, 5, 7); std::printf("      a crash that is held: %.1f dB alone, %.1f over a note that ends, %.1f without numbers, %.1f with the same one twice, %.1f in a project from before\n", alone, numbered, none, same, older);
          check(std::fabs(numbered - alone) < 2, "a note's end leaves the next hit of its pad alone"); check(none < alone - 6 && same < alone - 6, "a host without note numbers ends both, as a keyboard does"); check(older < alone - 6, "and so does a project from before"); load(nb::factoryKit(0)); run(300); }
        // 1.0.15: a groove that goes with a looping song. A host may end its block where the loop ends, or loop in the middle of one and say where the loop is: both must sound the same
        { static float big[2][2048]; float* two[2] = {big[0], big[1]}; AudioBusBuffers one{}; one.numChannels = 2; one.channelBuffers32 = two; ProcessData x = d; x.numOutputs = 1; x.outputs = &one; ProcessContext song{}; x.processContext = &song;
          auto project = std::make_unique<nb::Drums>(); project->kit = nb::factoryKit(20); project->setGroove(20 * 16); project->follow = true; const auto data = nb::saveState(*project); bool same = true; int hits = 0;
          struct Loop { double from, to, bpm; int block; }; for (const Loop l : {Loop{4, 8, 120, 512}, Loop{2, 5, 133, 1000}, Loop{0, 4, 97, 2048}, Loop{9, 9.25, 140, 2048}}) { std::vector<float> tape[2];
            for (int way = 0; way < 2; ++way) { auto another = owned(new PlugProvider(mod->getFactory(), ci, true)); another->initialize(); IPtr<IComponent> comp = owned(another->getComponent()); IPtr<IEditController> its = owned(another->getController()); FUnknownPtr<IAudioProcessor> au(comp); // a new one each time: no two hits of one NiilBongo are the same
              ProcessSetup setup = ps; setup.maxSamplesPerBlock = 2048; au->setupProcessing(setup); comp->activateBus(kAudio, kOutput, 0, true); comp->setActive(true); au->setProcessing(true);
              MemoryStream st; int32 n = (int32)data.size(), w; st.write(&n, 4, &w); st.write((void*)data.data(), n, &w); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); song.state = ProcessContext::kTempoValid; song.tempo = l.bpm;
              const double sample = l.bpm / 60 / 48000; double beat = l.from; song.state |= ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid | (way ? ProcessContext::kCycleValid | ProcessContext::kCycleActive : 0); song.cycleStartMusic = l.from; song.cycleEndMusic = l.to;
              for (int at = 0; at < 48000 * 6; at += l.block) for (int done = 0; done < l.block;) { const int left = (int)std::lround((l.to - beat) / sample), now = way ? l.block : std::min(l.block - done, left); song.projectTimeMusic = beat; x.numSamples = now; process(au, x); for (int i = 0; i < now; ++i) tape[way].push_back(big[0][i]);
                done += now; beat += now * sample; while (std::lround((l.to - beat) / sample) <= 0) beat -= l.to - l.from; }
              au->setProcessing(false); comp->setActive(false); }
            same &= tape[0] == tape[1]; for (float v : tape[0]) hits += std::fabs(v) > .1f; }
          check(same && hits > 1000, "a host that loops in the middle of a block hears the same groove as one that ends its block there"); }
        // 1.0.15: automation goes as it is drawn, whatever the length of the host's blocks. Each song is played twice, in blocks of 64 samples and in long ones, and must sound the same
        { static float big[2][8192]; float* two[2] = {big[0], big[1]}; AudioBusBuffers one{}; one.numChannels = 2; one.channelBuffers32 = two; ProcessData x = d; x.numOutputs = 1; x.outputs = &one;
          nb::Kit k = nb::factoryKit(0); for (int i = 1; i < nb::kLayers; ++i) k.pad[0].layer[i].on = 0; nb::Sound& s = k.pad[0].layer[0]; s = nb::Sound(); s.tune = 220; s.decay = 12; s.vary = s.snap = 0; s.level = .4f; const auto note = k.pad[0].fx.note; k.pad[0].fx = nb::PadFx(); k.pad[0].fx.note = note; k.master[nb::MRevLevel] = k.master[nb::MDlyLevel] = 0; // no reverb and no echo before the song brings them in, or their slow movements would stand elsewhere in each of the two
          struct Point { int at; double v; }; enum How { AsDrawn, EachBlock }; // the points of a knob's line in the song. EachBlock: a host that hands over one value for each block, at its first sample
          auto song = [&](int block, int length, std::vector<int> notes, ParamID id, std::vector<Point> line, How how = AsDrawn) {
              au->setProcessing(false); comp->setActive(false); ps.maxSamplesPerBlock = block; au->setupProcessing(ps); comp->setActive(true); au->setProcessing(true); load(k); x.numSamples = block; process(au, x); std::vector<float> tape;
              auto drawn = [&](int t) { if (t <= line[0].at) return line[0].v; for (size_t i = 1; i < line.size(); ++i) if (t <= line[i].at) return line[i - 1].v + (line[i].v - line[i - 1].v) * (t - line[i - 1].at) / (line[i].at - line[i - 1].at); return line.back().v; };
              for (int at = 0; at < length; at += block) { const int end = at + block - 1; for (int n : notes) if (n >= at && n <= end) hit(nb::kFirstNote, .8f, n - at);
                  if (int32 i; end >= line[0].at && at <= line.back().at) { auto* q = pc.addParameterData(id, i); if (how == EachBlock) q->addPoint(0, drawn(at), i); else { for (const Point& p : line) if (p.at >= at && p.at < end) q->addPoint(p.at - at, p.v, i); q->addPoint(block - 1, drawn(end), i); } } // a line that goes on is handed over as the point where the block ends
                  process(au, x); for (int i = 0; i < block; ++i) tape.push_back(big[0][i]); ev.clear(); pc.clearQueue(); }
              return tape; };
          auto apart = [](const std::vector<float>& a, const std::vector<float>& b) { double e = 0, d2 = 1e-12; for (size_t i = 0; i < a.size() && i < b.size(); ++i) { e += a[i] * a[i]; d2 += (a[i] - b[i]) * (a[i] - b[i]); } return 10 * std::log10(d2 / (e + 1e-12)); }; // dB
          const ParamID level = find("Pad A1 Level"), tune = find("Pad A1 Tune"), fx = find("FX"); char say[200]; auto at = [](const char* format, double v) { static char t[200]; snprintf(t, sizeof t, format, v); return t; };
          load(k); const double rest = ctl->getParamNormalized(level); const std::vector<Point> sweep = {{8000, rest}, {40000, .35}}; const double s1 = apart(song(64, 65536, {0}, level, sweep), song(2048, 65536, {0}, level, sweep)), s2 = apart(song(64, 65536, {0}, level, sweep), song(8192, 65536, {0}, level, sweep));
          check(s1 < -50 && s2 < -50, at("a drawn sweep of a pad's Level is the same in blocks of 64, 2,048 and 8,192 samples (%.0f dB apart)", std::max(s1, s2)));
          const std::vector<Point> jump = {{0, .5}, {12287, .5}, {12288, .75}}; const double t1 = apart(song(64, 32768, {500, 12000, 12288, 20000}, tune, jump), song(8192, 32768, {500, 12000, 12288, 20000}, tune, jump));
          check(t1 < -50, at("a jump of its Tune in the middle of a block counts from its own sample: the hit before it keeps its pitch, the one on it has the new (%.0f dB apart)", t1));
          const std::vector<Point> big1 = {{0, 0}, {12287, 0}, {12288, 1}}; const double f1 = apart(song(64, 32768, {500, 12000, 12288, 20000}, fx, big1), song(8192, 32768, {500, 12000, 12288, 20000}, fx, big1));
          check(f1 < -50, at("so does another FX state (%.0f dB apart)", f1));
          { const auto t = song(2048, 49152, {0}, level, {{0, rest}, {40960, .35}}, EachBlock); auto loud = [&](size_t from) { double re = 0, im = 0; for (int i = 0; i < 1024; ++i) { const double w = .5 - .5 * std::cos(6.283185307 * i / 1024), p = 6.283185307 * 220 * i / 48000; re += t[from + i] * w * std::cos(p); im += t[from + i] * w * std::sin(p); } return 20 * std::log10(std::hypot(re, im) + 1e-9); };
            double flat = 99; for (int b = 4; b < 18; ++b) flat = std::min(flat, (loud(b * 2048) - loud(b * 2048 + 1024)) / (loud(b * 2048) - loud((b + 1) * 2048))); snprintf(say, sizeof say, "a host that sends one value for each block gets a slope too, no steps (half a block does %.0f %% of its way or more)", flat * 100); check(flat > .35, say); }
          au->setProcessing(false); comp->setActive(false); ps.maxSamplesPerBlock = kLen; au->setupProcessing(ps); comp->setActive(true); au->setProcessing(true); load(nb::factoryKit(0)); run(2); }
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
          load(nb::factoryKit(0)); rest(); param(list, 5 / 22.); run(1); ctl->setParamNormalized(list, 5 / 22.); check(nb::factoryIndexOf(kit()) == nb::hostKitAt(5) && same(), "after a kit was picked by automation, the host reads the new kit's values");
          param(level, .3); param(list, 7 / 22.); run(1); check(nb::factoryIndexOf(kit()) == nb::hostKitAt(7) && std::fabs(now->get((int)level) - .3f) < 1e-3f, "a knob that is drawn at the very place where the kit changes goes where it is drawn (1.0.15)"); ctl->setParamNormalized(level, .3); ctl->setParamNormalized(list, 7 / 22.);
          param(fx, 2 / 3.); run(1); ctl->setParamNormalized(fx, 2 / 3.); check(kit().fxIndex() == 2 && same(), "and after an FX state, the new state's"); ctl->setParamNormalized(fx, 0); check(kit().fxIndex() == 0 && same(), "an FX state picked in the host's own list is in at once");
          { nb::Kit own = nb::factoryKit(7); strcpy(own.name, "My own kit"); own.pad[0].layer[0].tune = 61; load(own); MemoryStream st; comp->getState(&st); const auto all = values(); bool stays = true;
            for (int way = 0; way < 3; ++way) { load(nb::factoryKit(12)); run(1); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); if (way != 1) for (auto& v : all) param(v.first, v.second); run(1); if (way != 0) for (auto& v : all) ctl->setParamNormalized(v.first, v.second);
                stays &= !strcmp(kit().name, "My own kit") && now->kit.pad[0].layer[0].tune == 61 && same(); }
            check(stays, "a host that puts back every value it knows after opening a project leaves a kit of your own in");
            // Cubase sends an instrument a program of its own accord right after it has opened a project: here the first of the list, then two more, in the first block or a moment later, and each one to the window's side too
            stays = true; for (const int wait : {0, 60}) { load(nb::factoryKit(12)); run(1); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st); run(wait); for (const int k : {0, 3, 22}) { param(list, k / 22.); run(3); ctl->setParamNormalized(list, k / 22.); stays &= !strcmp(kit().name, "My own kit") && now->kit.pad[0].layer[0].tune == 61 && same(); } }
            check(stays, "a program that the host sends of its own accord right after opening a project doesn't replace the project's kit"); st.seek(0, IBStream::kIBSeekSet, nullptr); comp->setState(&st);
            cx.state |= ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid; cx.projectTimeMusic = 0; param(list, 6 / 22.); run(1); cx.state = ProcessContext::kTempoValid; ctl->setParamNormalized(list, 6 / 22.); check(nb::factoryIndexOf(kit()) == nb::hostKitAt(6) && same(), "but one in the song counts as soon as the song plays");
            rest(); ctl->setParamNormalized(list, 9 / 22.); check(nb::factoryIndexOf(kit()) == nb::hostKitAt(9) && same(), "and picking another kit from its list still brings that one in"); }
          { String128 t; check(ctl->getParamStringByValue(list, -.2, t) == kResultOk && t[0] == 'H' && ctl->getParamStringByValue(list, NAN, t) == kResultOk, "the kit list has a name for a value below its first"); param(level, NAN); param(list, NAN); run(2); check(nb::factoryIndexOf(kit()) == nb::hostKitAt(9) && same(), "a value that is no number changes nothing"); }
          { // 1.0.15: the pads' names, for the host's piano roll, and whose programs a MIDI program change turns
            FUnknownPtr<IUnitInfo> units(ctl); says.units = units; bool all = true; auto off = [&] { int n = 0; const nb::Kit& k = kit(); for (int key = 0; key < 128; ++key) { std::string s; for (char16_t c : says.keys[key]) s += c < 128 ? (char)c : '?'; n += s != nb::keyName(k, key); } return n; };
            auto heard = [&](const char* after, int times = 1) { const int wrong = off(); if (says.namesTold != times || wrong) { all = false; printf("      after %s the host was told %d times, and shows %d wrong names\n", after, says.namesTold, wrong); } says.namesTold = 0; };
            load(nb::factoryKit(12)); says.namesTold = 0; load(nb::factoryKit(0)); heard("a project was opened"); all &= says.keys[nb::kFirstNote] == u"Kick" && says.keys[nb::kFirstNote - 1].empty(); load(nb::factoryKit(0)); heard("the same project once more", 0);
            rest(); param(list, 4 / 22.); run(1); ctl->setParamNormalized(list, 4 / 22.); heard("a kit from the host's list"); param(level, .4); run(1); ctl->setParamNormalized(level, .4); heard("a knob", 0);
            nb::Kit k = nb::factoryKit(0); for (int i = 0; i < nb::kPads; ++i) k.pad[i].fx.note = (float)(36 + i); nb::setName(k.pad[0].name, "Hyv\xC3\xA4 \xF0\x9F\xA5\x81"); load(k); all &= says.namesTold == 1 && says.keys[36] == u"Hyv\u00e4 \U0001F941" && says.keys[37] == u"Side Stick" && says.keys[36 + nb::kPads].empty(); // a letter of two bytes, and one that takes two places in the host's text
            String128 t{}; for (int p = 0; p < 23; ++p) all &= units->hasProgramPitchNames(list, p) == kResultTrue && units->getProgramPitchName(list, p, 37, t) == kResultOk && !std::u16string((const char16_t*)t).compare(says.keys[37]);
            all &= units->hasProgramPitchNames(list, 23) != kResultTrue && units->hasProgramPitchNames(list, -1) != kResultTrue && units->hasProgramPitchNames((ProgramListID)list + 1, 0) != kResultTrue && units->getProgramPitchName(list, 23, 37, t) != kResultOk && units->getProgramPitchName(list, 0, 20, t) != kResultOk;
            { auto more = owned(new PlugProvider(mod->getFactory(), ci, true)); more->initialize(); IPtr<IComponent> in = owned(more->getComponent()); IPtr<IEditController> its = owned(more->getController()); Handler hears; its->setComponentHandler(&hears); // one that has just been put in, and opens an empty kit first
              const auto data = nb::saveKit(nb::Kit()); MemoryStream s; int32 n = (int32)data.size(), w; s.write(&n, 4, &w); s.write((void*)data.data(), n, &w); s.seek(0, IBStream::kIBSeekSet, nullptr); all &= in->setState(&s) == kResultOk && hears.namesTold == 1; its->setComponentHandler(nullptr); }
            check(all, "the host's piano roll shows the pads' names, and is told once when they change (1.0.15)");
            UnitID unit = -1; bool every = true; for (int channel = 0; channel < 16; ++channel) { unit = -1; every &= units->getUnitByBus(kEvent, kInput, 0, channel, unit) == kResultTrue && unit == kRootUnitId; } UnitInfo info{}; units->getUnitInfo(0, info);
            check(every && info.id == kRootUnitId && info.programListId == (ProgramListID)list && units->getUnitByBus(kEvent, kInput, 1, 0, unit) != kResultTrue && units->getUnitByBus(kAudio, kOutput, 0, 0, unit) != kResultTrue, "a program change on any MIDI channel belongs to the list of kits (1.0.15)"); says.namesTold = 0; }
          { load(nb::factoryKit(3)); run(2); const float was = now->get((int)level); auto is = [&](double v) { kit(); return std::fabs(now->get((int)level) - v) < 1e-3; }; Sleep(700); ctl->setParamNormalized(level, .42); const bool rests = is(.42); // the project as it would be saved now
            param(level, .42); run(1); ctl->setParamNormalized(level, .77); check(rests && was != .42f && is(.42), "a knob that the host turns while it asks for no sound is in the project at once; while sound runs, it comes with the block (1.0.15)"); param(level, .77); run(1); }
          { // 1.0.15: a kit picked in the host's own list goes to process, in the audio's thread, and to the controller at the same moment. Whoever is first, the host is told to read the new kit's values
            struct Reads : Handler { IEditController* from; std::vector<double> all; tresult PLUGIN_API restartComponent(int32 f) override { if (f & kParamValuesChanged) for (int p = 0; p < nb::kNumParams; ++p) all[p] = from->getParamNormalized(p >= nb::kFxParam ? p + 1 : p); return Handler::restartComponent(f); } } reads; reads.from = ctl; reads.all.resize(nb::kNumParams); ctl->setComponentHandler(&reads);
            static float mine[kBuses][2][64]; float* two[kBuses][2]; AudioBusBuffers out[kBuses]; for (int b = 0; b < kBuses; ++b) { two[b][0] = mine[b][0]; two[b][1] = mine[b][1]; out[b].numChannels = 2; out[b].channelBuffers32 = two[b]; }
            std::atomic<int> go{0}, done{0}; std::atomic<double> to{0}; const int times = 400; rest(); std::thread audio([&] { ParameterChanges knobs; ProcessData x = d; x.numSamples = 64; x.outputs = out; x.inputEvents = nullptr; x.inputParameterChanges = &knobs;
                for (int seen = 1; seen <= times; ++seen) { while (go < seen) {} for (volatile int i = 0; i < seen * 37 % 3000; ++i) {} int32 at; if (auto* q = knobs.addParameterData(list, at)) q->addPoint(0, to, at); process(au, x); knobs.clearQueue(); done = seen; } });
            int old = 0, wrong = 0; for (int i = 1; i <= times; ++i) { const int place = i * 7 % 23; to = place / 22.; go = i; for (volatile int k = 0; k < i * 53 % 3000; ++k) {} ctl->setParamNormalized(list, place / 22.); while (done < i) {} kit(); wrong += nb::factoryIndexOf(now->kit) != nb::hostKitAt(place); int off = 0; for (int p = 0; p < nb::kNumParams; ++p) off += std::fabs(reads.all[p] - now->get(p)) > 1e-4; old += off > 0; }
            audio.join(); ctl->setComponentHandler(&says); if (old || wrong) printf("      of %d kits, %d wrong, and %d times the host kept the last kit's values\n", times, wrong, old); check(!old && !wrong, "a kit that comes from two of the host's threads at once: the host reads its values (1.0.15)"); }
          { au->setProcessing(false); comp->setActive(false); says.starts = 0; au->setupProcessing(ps); check(says.starts == 0, "set up again as it was, it doesn't ask the host to start over"); ps.sampleRate = 96000; au->setupProcessing(ps); check(says.starts == 1, "with another delay it does, once");
            ps.sampleRate = 48000; au->setupProcessing(ps); comp->setActive(true); au->setProcessing(true); }
          IPlugView* v = ctl->createView(ViewType::kEditor); v->attached(w, kPlatformTypeHWND); HWND c = GetWindow(w, GW_CHILD); auto at = [&](UINT m, int x, int y, WPARAM k = 0) { SendMessageA(c, m, k, MAKELPARAM(x, y)); };
          auto right = [&](int x, int y) { says.window = nullptr; says.asked = kNoParamId; PostMessageA(c, WM_KEYDOWN, VK_ESCAPE, 0); at(WM_RBUTTONDOWN, x, y); at(WM_RBUTTONUP, x, y); MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); }; // Escape: should a menu of NiilBongo's own open, it closes
          at(WM_LBUTTONDOWN, 769, 32, MK_LBUTTON); at(WM_LBUTTONUP, 769, 32); const int x = 530, y = 208; // the first knob of the Touch page
          right(x, y); says.log.clear(); at(WM_LBUTTONDOWN, x, y, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 20, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 40, MK_LBUTTON); at(WM_LBUTTONUP, x, y - 40); check(says.log == "bppe" && says.turned == find("Brush pressure"), "a drag on the Touch page is one edit of that knob");
          check(says.asked == says.turned && says.window == v, "and a right click there opens the host's menu for the same one"); says.log.clear(); at(WM_LBUTTONDBLCLK, x, y, MK_LBUTTON); at(WM_LBUTTONUP, x, y); check(says.log == "bpe", "a double click is a whole edit, with its beginning and end");
          { bool right = true; const ParamID knob = find("Brush pressure"); auto click = [&](int bx, int by, WPARAM keys = 0) { at(WM_LBUTTONDOWN, bx, by, MK_LBUTTON | keys); at(WM_LBUTTONUP, bx, by, keys); };
            auto typed = [&](const char* text) { click(x, y, MK_CONTROL); HWND box = FindWindowExA(c, 0, "EDIT", 0); if (!box) { right = false; return; } SetWindowTextA(box, text); }; auto arrive = [&] { for (auto& e : says.edits) param(e.first, e.second); says.edits.clear(); run(1); };
            auto rest = [&] { MSG m; for (int i = 0; i < 100; ++i) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(5); } }; // the window looks at its kit a few times a second, for Undo
            param(list, 21 / 22.); run(1); ctl->setParamNormalized(list, 21 / 22.); run(100); rest(); says.edits.clear(); const double was = ctl->getParamNormalized(knob);
            typed("100"); click(928, 32); arrive(); right &= same() && std::fabs(ctl->getParamNormalized(knob) - was) < 1e-4; const bool undone = right; // Undo takes the box's value, and undoes it
            nb::Kit next = nb::factoryKit(nb::hostKitAt(22)); typed("100"); click(460, 32); arrive(); right &= same() && nb::factoryIndexOf(kit()) == nb::hostKitAt(22) && std::fabs(ctl->getParamNormalized(knob) - nb::toNorm(nb::paramField(nb::kTouchParam), *nb::paramPtr(next, nb::kTouchParam))) < 1e-4;
            if (!right) printf("      after Undo %d, knob %.3f, it was %.3f\n", undone, ctl->getParamNormalized(knob), was);
            typed("0"); at(WM_LBUTTONDOWN, 700, 700, MK_LBUTTON); at(WM_LBUTTONUP, 700, 700); arrive(); run(100); click(200 + 12, 32); const bool quiet = says.edits.empty(); arrive(); right &= quiet && same(); // a knob turned long ago has arrived: nothing to tell
            check(right, "a value typed and taken by the click on Undo or on the next kit stays out of the kit that comes in (1.0.15)");
            // while a song plays, what it automates is no step for Undo. What was turned here is one, also when the host hands every value of the drag back later
            const ParamID sung = find("Reverb size"); const double first = ctl->getParamNormalized(knob); const auto still = cx.state; cx.state |= ProcessContext::kPlaying | ProcessContext::kProjectTimeMusicValid; run(1); rest(); says.edits.clear();
            at(WM_LBUTTONDOWN, x, y, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 20, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 40, MK_LBUTTON); at(WM_LBUTTONUP, x, y - 40); const double turned = ctl->getParamNormalized(knob); run(2); for (auto& e : says.edits) { param(e.first, e.second); run(1); } says.edits.clear(); rest();
            for (double v : {.2, .5, .9}) { param(sung, v); run(1); ctl->setParamNormalized(sung, v); rest(); } auto stands = [&](double v) { return same() && std::fabs(ctl->getParamNormalized(knob) - v) < 1e-4 && std::fabs(ctl->getParamNormalized(sung) - .9) < 1e-3; };
            click(928, 32); arrive(); const bool back = stands(first); click(964, 32); arrive(); const bool again = stands(turned); cx.state = still; run(1); if (!back || !again) printf("      it was %.3f, turned %.3f, after Undo %d, after Redo %d: %.3f and %.3f\n", first, turned, back, again, ctl->getParamNormalized(knob), ctl->getParamNormalized(sung));
            check(turned != first && back && again, "while a song automates another knob, Undo and Redo take what was turned here and leave that one alone (1.0.15)"); }
          { load(nb::factoryKit(0)); says.namesTold = 0; at(WM_LBUTTONDOWN, 645, 32, MK_LBUTTON); at(WM_LBUTTONUP, 645, 32); at(WM_LBUTTONDOWN, 520, 86, MK_LBUTTON); at(WM_LBUTTONUP, 520, 86); const HWND box = FindWindowExA(c, 0, "EDIT", 0); if (box) { SetWindowTextW(box, L"Hyv\u00e4"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); } MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
            int key = 0; while (key < 128 && says.keys[key] != u"Hyv\u00e4") ++key; check(box && says.namesTold == 1 && key < 128, "a pad renamed in the window has its new name in the host's piano roll too (1.0.15)"); at(WM_LBUTTONDOWN, 769, 32, MK_LBUTTON); at(WM_LBUTTONUP, 769, 32); }
          { IPlugView* second = ctl->createView(ViewType::kEditor); ViewRect r; second->getSize(&r); second->release(); right(x, y); check(says.window == v, "a second window, made only to ask its size, doesn't cut the first one off"); }
          { // 1.0.15: the window closed in the middle of a turn: the host hears that the knob was let go. The next window opens on the same page, and Undo there takes the turn back
            const auto rest = [] { MSG m; for (int i = 0; i < 100; ++i) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(5); } }; const ParamID knob = find("Brush pressure"); rest(); const double first = ctl->getParamNormalized(knob);
            says.log.clear(); at(WM_LBUTTONDOWN, x, y, MK_LBUTTON); at(WM_MOUSEMOVE, x, y - 30, MK_LBUTTON); const double turned = ctl->getParamNormalized(knob); v->removed(); v->release(); const std::string log = says.log; const double left = ctl->getParamNormalized(knob);
            v = ctl->createView(ViewType::kEditor); v->attached(w, kPlatformTypeHWND); c = GetWindow(w, GW_CHILD); rest(); at(WM_LBUTTONDOWN, 928, 32, MK_LBUTTON); at(WM_LBUTTONUP, 928, 32); const double back = ctl->getParamNormalized(knob); says.turned = kNoParamId; at(WM_LBUTTONDBLCLK, x, y, MK_LBUTTON); at(WM_LBUTTONUP, x, y);
            if (log != "bpe" || turned == first || left != turned || back != first || says.turned != knob) printf("      the host heard \"%s\"; the knob was %.3f, turned %.3f, %.3f after closing, %.3f after Undo; the next window turns %d\n", log.c_str(), first, turned, left, back, (int)says.turned);
            check(log == "bpe" && turned != first && left == turned && back == first && says.turned == knob, "a window closed in the middle of a turn lets go of the knob, and the next one goes on from there (1.0.15)"); }
          v->removed(); v->release(); ctl->setComponentHandler(nullptr); }
        au->setProcessing(false); comp->setActive(false);
    }
    printf("%d failed\n", bad); fflush(stdout); return bad;
}
