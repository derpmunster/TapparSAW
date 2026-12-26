// The plugin window, shared by every version. Drawing and behaviour live in Panel.cpp,
// operating system details in PlatformWin.cpp and PlatformMac.mm.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "../engine/Instrument.h"
#include "../engine/ChopMidi.h"
#include "Platform.h"

struct PanelHost {
    virtual ~PanelHost() = default;
    virtual engine::Instrument& instrument() = 0;
    virtual void beginEdit(int param) = 0;
    virtual void edit(int param, float norm) = 0;    // must also set the value in the synth
    virtual void endEdit(int param) = 0;
    virtual void stateChanged() = 0;                 // something that is not a parameter changed
    virtual void loaded() {}                         // another preset is there, and its name (since 1.17)
    virtual void setMulticore(bool on) = 0;
    virtual void resized(int w, int h) = 0;
    virtual bool usesPitchWheel() const { return false; }
    virtual bool insideFL() const { return false; }  // then FL Studio's own MIDI settings say which controller is in use
    virtual bool paramMenu(int, PanelWindow&, int, int) { return false; } // the host's own right-click menu
    // The standalone app (since 1.5.1) has no host, so it puts its audio, MIDI and tempo choices at the top of Settings.
    virtual bool standalone() const { return false; }
    virtual void appMenu(std::vector<MenuItem>&) {}  // ids from 20000
    virtual void appPick(int) {}
    virtual double tempo() const { return 0; }       // what Settings shows and lets you type
    virtual void setTempo(double) {}
    // The keyboard under the window (since 1.6). A note from it, velocity 0..1; 0 lets it go. Each version plays it its own way.
    virtual void playNote(int note, float velocity) { (void)note; (void)velocity; }
    virtual int typingKeys() const { return -1; } // the app: the lowest note the computer keyboard plays now, or -1
    virtual int typingVelocity() const { return 0; } // the app (since 1.10.2): how hard the computer keyboard plays, 1..127; Up and Down change it (C and V until 1.10.2)
    virtual int typingSpan() const { return 18; } // the app: how many notes up from typingKeys() the computer keyboard reaches (32 since 1.11)
    virtual std::wstring typingLetter(int k) const { (void)k; return {}; } // the app (since 1.10.2): the key that plays the k-th note from typingKeys(), as printed on it
    virtual bool midiClock() const { return false; } // the app: a MIDI clock sets the tempo now
    virtual bool toPianoRoll(const std::vector<engine::ChopEvent>&) { return false; } // FL Studio (since 1.9): Axechops notes into this channel's piano roll
};

class Panel {
public:
    static constexpr int W = 1120, H = 672, KB = 108, LIST = 230; // KB: the keyboard strip under the window, when it is shown (since 1.6). LIST: how much taller the window is with the preset list (1.17)
    static int firstPercent(int display, int height); static float scale(); // shared by all windows in this process
    static int width(); static int height(bool standalone = false); // in window pixels, with the keyboard when it is shown
    static Panel* create(void* parent, PanelHost& host);
    virtual ~Panel() = default;
    virtual void* window() const = 0;
    virtual void destroy() = 0; // closes the window and deletes the object
};

void panelModuleInit(void* instance); // Windows: the DLL's HINSTANCE. Nothing to do on a Mac
void panelModuleExit(void* instance);
