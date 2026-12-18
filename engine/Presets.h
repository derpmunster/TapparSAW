// Factory sounds: changes from the default patch, in real units, plus an optional
// sequencer pattern and drawn wave. The patterns are original.
#pragma once
#include <initializer_list>
#include <utility>
#include "Voice.h"

namespace engine {
inline const char* const kCategories[] = {"Bass", "Synth", "Lead", "Pad", "Plucks"};

struct Preset {
    int category; bool sequence; const char* name;
    std::initializer_list<std::pair<int, float>> set;
    const char* pattern; // 16 steps: semitones, "." rest, "!" accent, "-" soft, "~" slide into
    int wave;            // 0 = leaves the drawn waves alone
    int morph;           // built-in imprint + 1, 0 = leaves it alone
    float trimDb;        // loudness match, measured
};

inline const Preset kPresets[] = {
    {1, 0, "Init", {}, "", 0, 0, 0},
    {0, 0, "Night Drive", {{O1Detune, .14f}, {O1Mix, .35f}, {O1Width, .2f}, {O1Level, .65f}, {SubLevel, .6f}, {FType, 4}, {Cutoff, 240}, {Reso, .28f}, {FDrive, .4f}, {FEnv, .38f}, {FDec, 280}, {FSus, .1f}, {ADec, 500}, {ASus, .7f}, {ARel, 120}, {DistMix, .25f}, {DistDrive, .25f}}, "", 0, 0, 6.4f},
    {0, 0, "Acid Wire", {{O1Detune, 0}, {O1Mix, 0}, {O1Width, 0}, {FType, 6}, {Cutoff, 320}, {Reso, .86f}, {FDrive, .45f}, {FEnv, .42f}, {FDec, 230}, {FSus, 0}, {ASus, .8f}, {ARel, 60}, {Glide, 45}, {DistMix, .5f}, {DistDrive, .45f}, {DlMix, .14f}}, "", 0, 0, -1.4f},
    {0, 0, "Warehouse Reese", {{O1Detune, .55f}, {O1Mix, .6f}, {O1Width, .5f}, {O2Wave, 0}, {O2Fine, -18}, {O2Level, .6f}, {SubLevel, .5f}, {FType, 4}, {Cutoff, 520}, {Reso, .15f}, {FDrive, .5f}, {FEnv, 0}, {LWave, 1}, {LRate, .15f}, {LFilter, .12f}, {DistMix, .45f}, {DistDrive, .35f}, {PhMix, .35f}, {PhRate, .12f}, {ASus, 1}, {ARel, 140}}, "", 0, 0, -1.7f},
    {0, 0, "House Organ", {{O1Wave, 3}, {O1Detune, 0}, {O1Mix, 0}, {O1Width, 0}, {SubLevel, .25f}, {FType, 1}, {Cutoff, 1500}, {FEnv, .18f}, {FDec, 90}, {FSus, .1f}, {ADec, 380}, {ASus, .45f}, {ARel, 70}, {PEnv, 3}}, "", 1, 0, 12.0f},
    {0, 0, "Slap House", {{O1Detune, .08f}, {O1Mix, .2f}, {O1Width, .1f}, {O2Wave, 1}, {O2PW, 32}, {O2Level, .45f}, {SubLevel, .55f}, {FType, 4}, {Cutoff, 210}, {Reso, .22f}, {FDrive, .55f}, {FEnv, .5f}, {FDec, 150}, {FSus, .08f}, {ADec, 350}, {ASus, .55f}, {ARel, 80}, {DistMix, .4f}, {DistDrive, .4f}}, "", 0, 0, 2.6f},
    {0, 0, "Donk", {{O1Level, 0}, {O2Wave, 3}, {O2Level, 1}, {SubLevel, 0}, {Cutoff, 3500}, {FEnv, 0}, {FDec, 45}, {FSus, 0}, {PEnv, 24}, {ADec, 190}, {ASus, 0}, {ARel, 90}, {DistMix, .6f}, {DistDrive, .35f}}, "", 0, 0, 5.9f},
    {0, 0, "Pure Sub", {{O1Level, 0}, {O2Wave, 3}, {O2Level, 1}, {Cutoff, 900}, {FEnv, 0}, {ASus, 1}, {AAtt, 4}, {ARel, 110}, {DistMix, .3f}, {DistDrive, .12f}, {Drift, 0}}, "", 0, 0, 1.3f},
    {0, 0, "Digital Punch", {{O1Wave, 3}, {O1Detune, 0}, {O1Mix, 0}, {O1Width, 0}, {SubLevel, .3f}, {FType, 8}, {Cutoff, 480}, {Reso, .2f}, {FEnv, .5f}, {FDec, 170}, {FSus, .05f}, {ADec, 420}, {ASus, .35f}, {ARel, 90}, {DistMix, .2f}}, "", 3, 0, 6.1f},
    {0, 0, "Hoover Low", {{O1Detune, .5f}, {O1Mix, .75f}, {O1Width, .6f}, {O2Wave, 1}, {O2Level, .6f}, {LWave, 1}, {LRate, 2.2f}, {LPwm, .6f}, {SubLevel, .5f}, {Cutoff, 2200}, {Reso, .1f}, {FEnv, .1f}, {FAtt, 40}, {FDec, 300}, {PEnv, -5}, {AAtt, 8}, {ASus, 1}, {ARel, 180}, {ChMix, .5f}, {DistMix, .35f}}, "", 0, 0, -1.6f},
    {0, 0, "Electro Square", {{O1Wave, 1}, {O1Detune, .06f}, {O1Mix, .25f}, {O1Width, .15f}, {O1Level, .8f}, {SubLevel, .4f}, {FType, 5}, {Cutoff, 700}, {Reso, .4f}, {FDrive, .35f}, {FEnv, .3f}, {FDec, 200}, {FSus, .2f}, {ASus, .8f}, {ARel, 70}, {DistMix, .3f}, {DistDrive, .5f}}, "", 0, 0, 2.0f},
    {0, 0, "Growl Morph", {{O1Detune, .2f}, {O1Mix, .4f}, {O1Width, .2f}, {SubLevel, .5f}, {FType, 4}, {Cutoff, 1800}, {FDrive, .5f}, {ASus, 1}, {ARel, 120}, {DistMix, .4f}, {DistDrive, .35f}, {MMode, 2}, {MAmount, .75f}, {MSpeed, .8f}}, "", 0, 2, 1.7f},
    {0, 1, "Rolling Sixteenths", {{O1Detune, .1f}, {O1Mix, .25f}, {O1Width, .1f}, {SubLevel, .55f}, {FType, 4}, {Cutoff, 230}, {Reso, .25f}, {FDrive, .45f}, {FEnv, .38f}, {FDec, 130}, {FSus, 0}, {ADec, 220}, {ASus, .5f}, {ARel, 45}, {DistMix, .25f}, {SeqGate, 55}, {SeqOn, 1}}, ". 0 0 0! . 0 0 0! . 0 0 0! . 0 0 0!", 0, 0, 6.3f},
    {0, 1, "Acid Line", {{O1Detune, 0}, {O1Mix, 0}, {O1Width, 0}, {FType, 6}, {Cutoff, 300}, {Reso, .88f}, {FDrive, .45f}, {FEnv, .4f}, {FDec, 190}, {FSus, 0}, {ASus, .9f}, {ARel, 40}, {DistMix, .5f}, {DistDrive, .45f}, {DlMix, .18f}, {SeqGate, 58}, {SeqOn, 1}}, "0! 0 12 0~ . 3! 0 10~ 0 . 0! 12~ 15 0 -2! .", 0, 0, -2.1f},
    {0, 1, "Octave Disco", {{O1Detune, .12f}, {O1Mix, .3f}, {O1Width, .15f}, {O2Wave, 1}, {O2Level, .4f}, {SubLevel, .3f}, {FType, 4}, {Cutoff, 420}, {Reso, .2f}, {FEnv, .36f}, {FDec, 180}, {FSus, .1f}, {ASus, .7f}, {ARel, 60}, {SeqRate, 1}, {SeqSteps, 8}, {SeqGate, 60}, {SeqOn, 1}}, "0! 12 0 12 0! 12 0 12", 0, 0, 11.1f},
    {0, 1, "Offbeat Bounce", {{O1Detune, .1f}, {O1Mix, .3f}, {O1Width, .1f}, {SubLevel, .6f}, {FType, 4}, {Cutoff, 260}, {Reso, .2f}, {FDrive, .5f}, {FEnv, .42f}, {FDec, 170}, {FSus, .05f}, {ASus, .7f}, {ARel, 60}, {DistMix, .35f}, {SeqGate, 90}, {SeqOn, 1}}, ". . 0! . . . 0! . . . 0! . . 0 0! .", 0, 0, 2.8f},
    {0, 1, "Garage Skip", {{O1Wave, 3}, {O1Detune, 0}, {O1Mix, 0}, {O1Width, 0}, {SubLevel, .35f}, {FType, 1}, {Cutoff, 1200}, {FEnv, .2f}, {FDec, 100}, {FSus, .1f}, {ASus, .6f}, {ARel, 50}, {SeqSwing, 28}, {SeqGate, 55}, {SeqOn, 1}}, "0! . . 0 . . 7 . 0! . 10 . . 0 . 12", 1, 0, 10.4f},
    {0, 1, "Techno Rumble", {{O1Level, .25f}, {O1Mix, 0}, {O1Detune, 0}, {O2Wave, 3}, {O2Level, .9f}, {FType, 4}, {Cutoff, 170}, {Reso, .15f}, {FDrive, .6f}, {FEnv, .18f}, {FDec, 120}, {FSus, 0}, {ASus, .8f}, {ARel, 70}, {DistMix, .5f}, {DistDrive, .4f}, {RvMix, .18f}, {RvDecay, 1.1f}, {RvDamp, .9f}, {SeqGate, 70}, {SeqOn, 1}}, ". 0- 0 0! . 0- 0 0! . 0- 0 0! . 1- 0 0!", 0, 0, -0.5f},
    {0, 1, "Talking Roller", {{O1Detune, .12f}, {O1Mix, .3f}, {O1Width, .1f}, {SubLevel, .5f}, {FType, 4}, {Cutoff, 1600}, {FDrive, .5f}, {ASus, .9f}, {ARel, 50}, {DistMix, .35f}, {MMode, 1}, {MAmount, .8f}, {MSpeed, 2.4f}, {SeqGate, 75}, {SeqOn, 1}}, "0! . 0 0 . 3! . 0 0! . 0 12 . 0! -2 .", 0, 1, 2.5f},
    {1, 0, "Polysynth Brass", {{O1Detune, .16f}, {O1Mix, .5f}, {O1Width, .4f}, {O2Wave, 0}, {O2Level, .4f}, {O2Fine, 6}, {Cutoff, 500}, {Reso, .12f}, {FEnv, .42f}, {FAtt, 55}, {FDec, 900}, {FSus, .45f}, {AAtt, 18}, {ARel, 220}, {Drift, .4f}, {ChMix, .45f}, {RvMix, .16f}}, "", 0, 0, 2.2f},
    {1, 0, "Rave Stab", {{O1Detune, .5f}, {O1Mix, .9f}, {O2Wave, 0}, {O2Semi, 7}, {O2Level, .4f}, {FType, 2}, {Cutoff, 900}, {Reso, .35f}, {FEnv, .3f}, {FDec, 200}, {FSus, 0}, {ADec, 320}, {ASus, 0}, {ARel, 180}, {DistMix, .5f}, {RvMix, .35f}, {RvSize, .8f}, {DlMix, .2f}}, "", 0, 0, -1.2f},
    {1, 0, "Hoover Classic", {{O1Detune, .62f}, {O1Mix, .85f}, {O1Width, .8f}, {O2Wave, 1}, {O2Oct, 1}, {O2Level, .65f}, {LWave, 1}, {LRate, 2.6f}, {LPwm, .7f}, {SubLevel, .35f}, {Cutoff, 5200}, {FEnv, 0}, {FAtt, 60}, {FDec, 400}, {FSus, 1}, {PEnv, -7}, {O2Semi, 0}, {ASus, 1}, {ARel, 260}, {ChMix, .7f}, {RvMix, .2f}}, "", 0, 0, -1.6f},
    {1, 0, "Filter House Chord", {{O1Detune, .28f}, {O1Mix, .7f}, {O2Wave, 0}, {O2Semi, 7}, {O2Level, .35f}, {FType, 4}, {Cutoff, 750}, {Reso, .35f}, {FDrive, .4f}, {FEnv, .25f}, {FDec, 350}, {FSus, .2f}, {ADec, 500}, {ASus, .5f}, {ARel, 160}, {PhMix, .45f}, {PhRate, .2f}, {DistMix, .2f}}, "", 0, 0, 4.7f},
    {1, 0, "Swirl Keys", {{O1Wave, 2}, {O1Detune, .2f}, {O1Mix, .5f}, {O2Wave, 3}, {O2Oct, 3}, {O2Level, .25f}, {Cutoff, 3500}, {FEnv, .15f}, {ADec, 1400}, {ASus, .35f}, {ARel, 450}, {PhMix, .8f}, {PhRate, .22f}, {PhFeed, .55f}, {RvMix, .24f}}, "", 0, 0, 8.5f},
    {1, 0, "Club Organ", {{O1Wave, 3}, {O1Detune, .06f}, {O1Mix, .3f}, {O1Width, .4f}, {FType, 1}, {Cutoff, 4200}, {FEnv, .12f}, {FDec, 80}, {FSus, .1f}, {PEnv, 2}, {ADec, 700}, {ASus, .55f}, {ARel, 110}, {ChMix, .3f}, {RvMix, .14f}}, "", 1, 0, 4.9f},
    {1, 0, "Electro Comp", {{O1Wave, 1}, {O1Detune, .18f}, {O1Mix, .5f}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .4f}, {FType, 6}, {Cutoff, 650}, {Reso, .45f}, {FDrive, .35f}, {FEnv, .35f}, {FDec, 240}, {FSus, .1f}, {ADec, 420}, {ASus, .4f}, {ARel, 120}, {DistMix, .3f}, {ChMix, .3f}}, "", 0, 0, -3.4f},
    {1, 0, "French Touch", {{O1Detune, .3f}, {O1Mix, .75f}, {O2Wave, 1}, {O2Level, .3f}, {FType, 2}, {Cutoff, 1400}, {Reso, .4f}, {FDrive, .4f}, {FEnv, .15f}, {FDec, 300}, {LWave, 0}, {LRate, .3f}, {LFilter, .16f}, {ASus, .8f}, {ARel, 140}, {DistMix, .35f}, {PhMix, .5f}, {PhRate, .35f}}, "", 0, 0, -5.3f},
    {1, 0, "Hyper Saw Chord", {{O1Detune, .6f}, {O1Mix, .95f}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .35f}, {Cutoff, 12000}, {FEnv, 0}, {HiPass, 180}, {ADec, 900}, {ASus, .75f}, {ARel, 200}, {DistMix, .3f}, {DistDrive, .3f}, {RvMix, .22f}, {RvDecay, 1.8f}}, "", 0, 0, -0.8f},
    {1, 0, "Vowel Machine", {{O1Wave, 3}, {O1Detune, .22f}, {O1Mix, .6f}, {MMode, 1}, {MAmount, .5f}, {FType, 9}, {Cutoff, 950}, {Reso, .5f}, {FEnv, .18f}, {FAtt, 120}, {FDec, 500}, {FSus, .4f}, {LFilter, .1f}, {LRate, .8f}, {ASus, .9f}, {ARel, 200}, {ChMix, .5f}, {DistMix, .25f}}, "", 2, 3, 1.9f},
    {1, 0, "Muted Brass Morph", {{O1Detune, .22f}, {O1Mix, .6f}, {O2Wave, 0}, {O2Level, .3f}, {Cutoff, 7000}, {FEnv, 0}, {AAtt, 12}, {ASus, .9f}, {ARel, 200}, {ChMix, .3f}, {RvMix, .2f}, {MMode, 1}, {MAmount, .7f}, {MSpeed, 1.2f}}, "", 0, 4, 4.7f},
    {1, 1, "Chord Gate", {{O1Detune, .42f}, {O1Mix, .85f}, {O1Width, .9f}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .25f}, {Cutoff, 6500}, {FEnv, .1f}, {ASus, 1}, {ARel, 60}, {HiPass, 140}, {DlMix, .25f}, {RvMix, .3f}, {SeqGate, 55}, {SeqOn, 1}}, "0! 0 . 0! . 0 0! . 0! . 0 0! . 0 0! 0", 0, 0, 2.0f},
    {1, 1, "Piano House Rhythm", {{O1Wave, 3}, {O1Detune, .1f}, {O1Mix, .4f}, {O1Width, .5f}, {Cutoff, 5000}, {FEnv, .2f}, {FDec, 160}, {FSus, .1f}, {ADec, 420}, {ASus, .2f}, {ARel, 120}, {ChMix, .25f}, {RvMix, .2f}, {SeqGate, 70}, {SeqOn, 1}}, "0! . . 0! . . 0 . 0! . 0 . . 0! . .", 4, 0, 8.9f},
    {1, 1, "Rave Pattern", {{O1Detune, .5f}, {O1Mix, .9f}, {O2Wave, 0}, {O2Semi, 7}, {O2Level, .4f}, {FType, 0}, {Cutoff, 1600}, {Reso, .3f}, {FEnv, .3f}, {FDec, 150}, {FSus, 0}, {ASus, .7f}, {ARel, 70}, {DistMix, .45f}, {RvMix, .25f}, {SeqGate, 50}, {SeqOn, 1}}, "0! . 0 . 3! . 0 . 0 5! . 3 . 0! . -2", 0, 0, -1.1f},
    {1, 1, "Detroit Parallel", {{O1Wave, 1}, {O1Detune, .2f}, {O1Mix, .5f}, {O2Wave, 0}, {O2Semi, 3}, {O2Level, .35f}, {FType, 4}, {Cutoff, 900}, {Reso, .3f}, {FEnv, .28f}, {FDec, 200}, {FSus, 0}, {ASus, .6f}, {ARel, 120}, {DlMix, .35f}, {DlFeed, .5f}, {RvMix, .25f}, {SeqGate, 45}, {SeqSwing, 12}, {SeqOn, 1}}, "0! . . 0 . . 0! . . 5 . . 3! . . .", 0, 0, 10.4f},
    {1, 1, "Minimal Blips", {{O1Level, 0}, {O2Wave, 3}, {O2Oct, 3}, {O2Level, .9f}, {Cutoff, 4000}, {FEnv, 0}, {FDec, 30}, {FSus, 0}, {PEnv, 9}, {ADec, 70}, {ASus, 0}, {ARel, 50}, {DlMix, .35f}, {DlTime, 3}, {DlFeed, .5f}, {RvMix, .15f}, {SeqGate, 40}, {SeqSwing, 16}, {SeqOn, 1}}, "0! . 12 . . 7- . . 0 . . 15! . 12- . .", 0, 0, 4.6f},
    {1, 1, "Trance Organ Run", {{O1Wave, 3}, {O1Detune, .12f}, {O1Mix, .5f}, {O2Wave, 0}, {O2Level, .25f}, {Cutoff, 3200}, {Reso, .2f}, {FEnv, .2f}, {FDec, 120}, {FSus, 0}, {ASus, .6f}, {ARel, 80}, {DlMix, .3f}, {RvMix, .25f}, {SeqGate, 50}, {SeqOn, 1}}, "0! 7 12 7 15! 12 7 12 0! 7 12 7 14! 10 7 10", 1, 0, 3.3f},
    {1, 1, "Gong Stabs", {{O1Detune, .4f}, {O1Mix, .8f}, {O2Wave, 1}, {O2Level, .35f}, {Cutoff, 9000}, {FEnv, 0}, {ADec, 400}, {ASus, .5f}, {ARel, 140}, {RvMix, .3f}, {DlMix, .2f}, {MMode, 1}, {MAmount, .85f}, {MSpeed, 3}, {SeqGate, 60}, {SeqOn, 1}}, "0! . . 0 . . 3! . . 0 . 5! . . 3 .", 0, 10, -0.5f},
    {2, 0, "Stadium Lead", {{O1Detune, .42f}, {O1Mix, .85f}, {O1Width, .9f}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .35f}, {Cutoff, 9000}, {Reso, .12f}, {FEnv, .1f}, {HiPass, 120}, {ARel, 320}, {DlMix, .22f}, {DlFeed, .42f}, {RvMix, .28f}, {RvDecay, 3.2f}}, "", 0, 0, 5.6f},
    {2, 0, "Future Rave", {{O1Detune, .5f}, {O1Mix, .9f}, {O1Width, .8f}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .45f}, {FType, 4}, {Cutoff, 3200}, {Reso, .25f}, {FDrive, .55f}, {FEnv, .2f}, {FDec, 400}, {FSus, .5f}, {HiPass, 90}, {DistMix, .5f}, {DistDrive, .45f}, {RvMix, .3f}, {DlMix, .18f}, {ARel, 240}}, "", 0, 0, -2.1f},
    {2, 0, "Hard Screech", {{O1Wave, 1}, {O1Detune, .1f}, {O1Mix, .3f}, {O1Width, .3f}, {O2Wave, 0}, {O2Level, .5f}, {FType, 6}, {Cutoff, 1600}, {Reso, .8f}, {FDrive, .6f}, {FEnv, .25f}, {FAtt, 30}, {FDec, 260}, {FSus, .3f}, {PEnv, 2}, {DistMix, .7f}, {DistDrive, .6f}, {HiPass, 200}, {RvMix, .2f}, {ARel, 120}}, "", 0, 0, -7.0f},
    {2, 0, "Euro Anthem", {{O1Detune, .35f}, {O1Mix, .7f}, {O2Wave, 1}, {O2Oct, 3}, {O2PW, 30}, {O2Level, .45f}, {Cutoff, 7000}, {FEnv, .12f}, {ADec, 700}, {ASus, .7f}, {ARel, 220}, {HiPass, 150}, {DlMix, .3f}, {DlTime, 3}, {RvMix, .22f}, {Glide, 25}}, "", 0, 0, 5.5f},
    {2, 0, "Whistle Glide", {{O1Level, 0}, {O2Wave, 3}, {O2Oct, 3}, {O2Level, .9f}, {Cutoff, 8000}, {FEnv, 0}, {Glide, 110}, {LRate, 5.5f}, {LPitch, 14}, {AAtt, 12}, {ASus, 1}, {ARel, 180}, {NoiseLevel, .02f}, {DlMix, .28f}, {RvMix, .35f}}, "", 0, 0, 0.2f},
    {2, 0, "Square Hero", {{O1Wave, 1}, {O1Detune, .16f}, {O1Mix, .45f}, {O1Width, .5f}, {O2Wave, 1}, {O2Level, .5f}, {O2PW, 25}, {FType, 5}, {Cutoff, 3800}, {Reso, .2f}, {FDrive, .35f}, {Glide, 60}, {LRate, 5.8f}, {LPitch, 8}, {ASus, .95f}, {ARel, 200}, {DlMix, .3f}, {RvMix, .2f}}, "", 0, 0, 4.5f},
    {2, 0, "Big Room Saw", {{O1Detune, .28f}, {O1Mix, .7f}, {O1Width, .6f}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .6f}, {SubLevel, .25f}, {Cutoff, 5200}, {Reso, .18f}, {FDrive, .3f}, {FEnv, .15f}, {DistMix, .35f}, {HiPass, 70}, {RvMix, .35f}, {RvSize, .8f}, {ADec, 500}, {ASus, .8f}, {ARel, 160}}, "", 0, 0, -2.4f},
    {2, 0, "Sync Style", {{O1Wave, 3}, {O1Detune, .08f}, {O1Mix, .3f}, {O1Width, .3f}, {FType, 1}, {Cutoff, 3400}, {Reso, .3f}, {FEnv, .28f}, {FDec, 600}, {FSus, .3f}, {FDrive, .4f}, {DistMix, .3f}, {DlMix, .22f}, {RvMix, .15f}, {ARel, 160}, {Glide, 30}}, "", 5, 0, 2.9f},
    {2, 0, "Afterhours Solo", {{O1Detune, .1f}, {O1Mix, .25f}, {O1Width, .2f}, {O2Wave, 2}, {O2Level, .5f}, {FType, 4}, {Cutoff, 1500}, {Reso, .3f}, {FDrive, .4f}, {FEnv, .2f}, {FDec, 700}, {FSus, .4f}, {Glide, 80}, {LRate, 5}, {LPitch, 9}, {ASus, .95f}, {ARel, 240}, {DlMix, .35f}, {DlFeed, .5f}, {RvMix, .3f}}, "", 0, 0, 10.4f},
    {2, 0, "Happy Hardcore", {{O1Detune, .7f}, {O1Mix, 1}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .4f}, {Cutoff, 14000}, {FEnv, 0}, {HiPass, 220}, {ADec, 420}, {ASus, .6f}, {ARel, 180}, {DistMix, .25f}, {DlMix, .2f}, {RvMix, .25f}, {RvDecay, 1.6f}}, "", 0, 0, 4.0f},
    {2, 0, "Hand Wah Lead", {{O1Detune, .3f}, {O1Mix, .7f}, {O1Width, .6f}, {O2Wave, 1}, {O2Level, .3f}, {Cutoff, 12000}, {FEnv, 0}, {Glide, 40}, {ASus, 1}, {ARel, 180}, {DlMix, .28f}, {RvMix, .2f}, {MMode, 2}, {MAmount, .8f}, {MSpeed, 1.3f}}, "", 0, 3, 2.3f},
    {2, 1, "Uplift Arp", {{O1Detune, .4f}, {O1Mix, .85f}, {O1Width, .9f}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .3f}, {Cutoff, 5200}, {Reso, .2f}, {FEnv, .2f}, {FDec, 180}, {FSus, .1f}, {ASus, .7f}, {ARel, 110}, {HiPass, 150}, {DlMix, .35f}, {DlFeed, .5f}, {RvMix, .35f}, {SeqGate, 60}, {SeqOn, 1}}, "0! 12 7 12 3! 12 7 12 0! 15 7 15 5! 14 7 10", 0, 0, 7.5f},
    {2, 1, "Euro Riff", {{O1Detune, .32f}, {O1Mix, .7f}, {O2Wave, 1}, {O2Oct, 3}, {O2PW, 30}, {O2Level, .4f}, {Cutoff, 7000}, {FEnv, .15f}, {FDec, 200}, {ASus, .75f}, {ARel, 90}, {HiPass, 150}, {DlMix, .28f}, {RvMix, .2f}, {SeqGate, 65}, {SeqOn, 1}}, "0! . 0 3 . 0 7! . 5 . 3 5! . 3 -2 .", 0, 0, 5.0f},
    {2, 1, "Hard Runner", {{O1Wave, 1}, {O1Detune, .1f}, {O1Mix, .3f}, {O2Wave, 0}, {O2Level, .5f}, {FType, 6}, {Cutoff, 1500}, {Reso, .7f}, {FDrive, .6f}, {FEnv, .28f}, {FDec, 130}, {FSus, .1f}, {DistMix, .7f}, {DistDrive, .55f}, {HiPass, 180}, {ASus, .8f}, {ARel, 40}, {RvMix, .15f}, {SeqGate, 50}, {SeqRate, 4}, {SeqSteps, 12}, {SeqOn, 1}}, "0! 0 0 12! 0 0 3! 0 0 10! 7 3", 0, 0, -6.1f},
    {2, 1, "Peak Time Pulse", {{O1Detune, .45f}, {O1Mix, .85f}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .4f}, {FType, 4}, {Cutoff, 1400}, {Reso, .4f}, {FDrive, .5f}, {FEnv, .3f}, {FDec, 140}, {FSus, .05f}, {ASus, .7f}, {ARel, 70}, {DistMix, .4f}, {DlMix, .3f}, {RvMix, .3f}, {SeqGate, 55}, {SeqOn, 1}}, "0! 0- 0 0! 0- 0 0! 0- 0 0! 0- 0 1! 0- 1 0", 0, 0, 1.8f},
    {2, 1, "Glide Hook", {{O1Wave, 1}, {O1Detune, .14f}, {O1Mix, .4f}, {O2Wave, 0}, {O2Level, .35f}, {FType, 5}, {Cutoff, 3000}, {Reso, .25f}, {FEnv, .15f}, {ASus, .95f}, {ARel, 120}, {DlMix, .32f}, {RvMix, .25f}, {SeqRate, 1}, {SeqGate, 80}, {SeqOn, 1}}, "0! 12~ . 10 7~ . 5! 7~ 0 . 3! 5~ 7~ . -2 .", 0, 0, 7.6f},
    {2, 1, "Chip Champion", {{O1Wave, 1}, {O1Detune, 0}, {O1Mix, 0}, {O1Width, 0}, {O2Wave, 1}, {O2PW, 25}, {O2Oct, 3}, {O2Level, .35f}, {Cutoff, 12000}, {FEnv, 0}, {Drift, 0}, {ASus, .8f}, {ARel, 40}, {DlMix, .2f}, {SeqRate, 5}, {SeqGate, 90}, {SeqSteps, 12}, {SeqOn, 1}}, "0! 7 12 0 7 12 3! 7 15 3 7 15", 0, 0, 4.8f},
    {2, 1, "Siren Hook", {{O1Detune, .4f}, {O1Mix, .8f}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .3f}, {Cutoff, 12000}, {FEnv, 0}, {ASus, .9f}, {ARel, 90}, {DlMix, .3f}, {RvMix, .28f}, {MMode, 2}, {MAmount, .7f}, {MSpeed, 1.6f}, {SeqGate, 60}, {SeqOn, 1}}, "0! 0 7 . 10! 7 . 5 0! 0 7 . 12! 10 7 .", 0, 15, 12.0f},
    {3, 0, "Summer 1984", {{O1Wave, 1}, {O1Detune, .25f}, {O1Mix, .6f}, {O1Level, .6f}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .35f}, {Cutoff, 1300}, {Reso, .1f}, {FEnv, .16f}, {FAtt, 900}, {FSus, .6f}, {AAtt, 550}, {ARel, 1500}, {LFilter, .05f}, {LRate, .25f}, {Drift, .5f}, {ChMix, .7f}, {ChDepth, .6f}, {RvMix, .4f}, {RvDecay, 5}}, "", 0, 0, 0.1f},
    {3, 0, "Hollow PWM Strings", {{O1Level, .25f}, {O1Detune, .3f}, {O2Wave, 1}, {O2Level, .75f}, {LWave, 1}, {LRate, .6f}, {LPwm, .65f}, {Cutoff, 3800}, {Reso, .08f}, {FEnv, 0}, {HiPass, 180}, {AAtt, 160}, {ARel, 700}, {ChMix, .8f}, {ChRate, .45f}, {RvMix, .28f}}, "", 0, 0, -1.4f},
    {3, 0, "Glass Horizon", {{O1Oct, 3}, {O1Detune, .3f}, {O1Level, .5f}, {O2Wave, 2}, {O2Level, .45f}, {FType, 10}, {Cutoff, 1800}, {Reso, .3f}, {LFilter, .25f}, {LRate, .12f}, {FEnv, 0}, {AAtt, 900}, {ARel, 2600}, {HiPass, 250}, {PhMix, .4f}, {PhRate, .08f}, {DlMix, .3f}, {DlFeed, .55f}, {RvMix, .5f}, {RvDecay, 8}, {RvSize, .9f}}, "", 0, 0, 3.5f},
    {3, 0, "Sunrise Trance", {{O1Detune, .45f}, {O1Mix, .9f}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .3f}, {Cutoff, 2600}, {Reso, .1f}, {FEnv, .15f}, {FAtt, 1200}, {FSus, .8f}, {AAtt, 420}, {ARel, 1400}, {HiPass, 130}, {ChMix, .35f}, {RvMix, .45f}, {RvDecay, 5}, {RvSize, .8f}}, "", 0, 0, 0.6f},
    {3, 0, "Deep House Haze", {{O1Detune, .2f}, {O1Mix, .6f}, {O2Wave, 2}, {O2Level, .5f}, {FType, 4}, {Cutoff, 700}, {Reso, .15f}, {FEnv, .1f}, {FAtt, 300}, {FSus, .7f}, {AAtt, 120}, {ARel, 900}, {LFilter, .06f}, {LRate, .2f}, {Drift, .6f}, {ChMix, .6f}, {RvMix, .35f}, {NoiseLevel, .03f}}, "", 0, 0, 3.5f},
    {3, 0, "Choir Circuit", {{O1Wave, 3}, {O1Detune, .3f}, {O1Mix, .8f}, {O1Width, 1}, {FType, 1}, {Cutoff, 2200}, {FEnv, 0}, {LRate, 4.6f}, {LPitch, 5}, {AAtt, 350}, {ARel, 1100}, {HiPass, 160}, {ChMix, .7f}, {RvMix, .45f}, {RvDecay, 4.5f}}, "", 2, 0, 2.0f},
    {3, 0, "Dark Drone", {{O1Oct, 1}, {O1Detune, .5f}, {O1Mix, .7f}, {O2Wave, 1}, {O2Oct, 1}, {O2Semi, 7}, {O2Level, .35f}, {SubLevel, .4f}, {FType, 4}, {Cutoff, 420}, {Reso, .35f}, {FDrive, .4f}, {FEnv, .12f}, {FAtt, 2500}, {FSus, 1}, {LFilter, .12f}, {LRate, .09f}, {AAtt, 800}, {ARel, 2200}, {PhMix, .5f}, {PhRate, .06f}, {RvMix, .4f}, {RvDecay, 7}}, "", 0, 0, 2.2f},
    {3, 0, "Melodic Techno Veil", {{O1Detune, .35f}, {O1Mix, .8f}, {O2Wave, 0}, {O2Semi, -12}, {O2Level, .35f}, {FType, 4}, {Cutoff, 900}, {Reso, .3f}, {FEnv, .2f}, {FAtt, 1800}, {FSus, .7f}, {LWave, 0}, {LRate, .11f}, {LFilter, .14f}, {AAtt, 600}, {ARel, 1800}, {HiPass, 90}, {DlMix, .25f}, {RvMix, .45f}, {RvDecay, 6}}, "", 0, 0, 6.6f},
    {3, 0, "Frozen Lake", {{O1Wave, 2}, {O1Oct, 3}, {O1Detune, .4f}, {O1Mix, .8f}, {O2Wave, 3}, {O2Oct, 4}, {O2Level, .2f}, {Cutoff, 5000}, {FEnv, 0}, {AAtt, 1200}, {ARel, 3500}, {HiPass, 300}, {PhMix, .35f}, {PhRate, .05f}, {DlMix, .35f}, {DlTime, 6}, {DlFeed, .6f}, {RvMix, .6f}, {RvDecay, 10}, {RvSize, 1}}, "", 0, 0, -0.3f},
    {3, 0, "Warm Analogue", {{O1Detune, .15f}, {O1Mix, .45f}, {O1Width, .6f}, {O2Wave, 0}, {O2Fine, 8}, {O2Level, .5f}, {Cutoff, 1100}, {Reso, .08f}, {FEnv, .12f}, {FAtt, 500}, {FSus, .6f}, {AAtt, 260}, {ARel, 900}, {Drift, .7f}, {ChMix, .5f}, {RvMix, .25f}}, "", 0, 0, 0.9f},
    {3, 0, "Wine Glass Morph", {{O1Detune, .4f}, {O1Mix, .85f}, {O1Width, 1}, {Cutoff, 12000}, {FEnv, 0}, {AAtt, 700}, {ARel, 2200}, {ChMix, .4f}, {RvMix, .5f}, {RvDecay, 7}, {MMode, 2}, {MAmount, .6f}, {MSpeed, .4f}, {MSmooth, 90}}, "", 0, 9, 0.2f},
    {3, 1, "Trance Gate", {{O1Detune, .45f}, {O1Mix, .9f}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .3f}, {Cutoff, 4500}, {FEnv, 0}, {AAtt, 3}, {ASus, 1}, {ARel, 70}, {HiPass, 130}, {DlMix, .25f}, {RvMix, .4f}, {RvDecay, 4}, {SeqGate, 60}, {SeqOn, 1}}, "0! 0 0! . 0 0! . 0 0! . 0 0! 0 . 0! 0", 0, 0, 2.0f},
    {3, 1, "Slow Tide", {{O1Detune, .3f}, {O1Mix, .8f}, {O2Wave, 2}, {O2Level, .4f}, {Cutoff, 1400}, {FEnv, .25f}, {FAtt, 400}, {FDec, 700}, {FSus, .4f}, {AAtt, 250}, {ARel, 700}, {ChMix, .5f}, {RvMix, .5f}, {RvDecay, 6}, {SeqRate, 0}, {SeqSteps, 8}, {SeqGate, 95}, {SeqOn, 1}}, "0 . 7 . 5 . 3 .", 0, 0, -0.1f},
    {3, 1, "Breathing Chords", {{O1Detune, .4f}, {O1Mix, .85f}, {O1Width, 1}, {Cutoff, 2600}, {FEnv, .15f}, {FAtt, 120}, {FDec, 300}, {FSus, .7f}, {AAtt, 110}, {ASus, 1}, {ARel, 60}, {HiPass, 120}, {RvMix, .3f}, {SeqRate, 0}, {SeqSteps, 1}, {SeqGate, 88}, {SeqOn, 1}}, "0", 0, 0, 1.3f},
    {3, 1, "Northern Pulse", {{O1Wave, 2}, {O1Oct, 3}, {O1Detune, .3f}, {O2Wave, 0}, {O2Level, .3f}, {FType, 4}, {Cutoff, 1100}, {Reso, .3f}, {FEnv, .25f}, {FDec, 260}, {FSus, .1f}, {AAtt, 12}, {ASus, .7f}, {ARel, 400}, {DlMix, .4f}, {DlTime, 3}, {DlFeed, .6f}, {RvMix, .5f}, {RvDecay, 7}, {SeqGate, 50}, {SeqOn, 1}}, "0! . 0- . 7 . 0- . 0! . 0- 10 . 7- . .", 0, 0, 7.1f},
    {3, 1, "Glitter Field", {{O1Wave, 3}, {O1Oct, 3}, {O1Detune, .2f}, {O1Mix, .6f}, {Cutoff, 6000}, {FEnv, 0}, {ADec, 300}, {ASus, .2f}, {ARel, 900}, {HiPass, 300}, {DlMix, .45f}, {DlTime, 4}, {DlFeed, .6f}, {RvMix, .6f}, {RvDecay, 8}, {SeqRate, 4}, {SeqGate, 40}, {SeqOn, 1}}, "0 12- 7 19- 12 7- 24 . 15 7- 12 . 19 12- 7 .", 4, 0, 3.7f},
    {3, 1, "Sidechain Wash", {{O1Detune, .5f}, {O1Mix, .95f}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 3}, {O2Level, .2f}, {Cutoff, 3800}, {FEnv, 0}, {AAtt, 90}, {ASus, 1}, {ARel, 40}, {HiPass, 140}, {RvMix, .35f}, {SeqRate, 1}, {SeqSteps, 2}, {SeqGate, 92}, {SeqOn, 1}}, ". 0!", 0, 0, 1.7f},
    {3, 1, "Bowed Motion", {{O1Detune, .35f}, {O1Mix, .8f}, {O1Width, 1}, {O2Wave, 0}, {O2Level, .3f}, {Cutoff, 8000}, {FEnv, 0}, {AAtt, 40}, {ASus, 1}, {ARel, 300}, {RvMix, .45f}, {RvDecay, 5}, {DlMix, .2f}, {MMode, 2}, {MAmount, .8f}, {MSpeed, .6f}, {MSmooth, 30}, {SeqRate, 1}, {SeqGate, 85}, {SeqOn, 1}}, "0! . 0 0 . 0 . 0 0! . 0 0 . 0 0 .", 0, 8, -4.1f},
    {4, 0, "Trance Pluck", {{O1Detune, .38f}, {O1Mix, .8f}, {O2Wave, 1}, {O2Oct, 3}, {O2Level, .3f}, {Cutoff, 420}, {Reso, .3f}, {FEnv, .58f}, {FDec, 260}, {FSus, 0}, {FRel, 200}, {ADec, 700}, {ASus, 0}, {ARel, 260}, {HiPass, 90}, {DlMix, .32f}, {DlFeed, .5f}, {RvMix, .3f}}, "", 0, 0, 4.6f},
    {4, 0, "Melodic Techno", {{O1Detune, .12f}, {O1Mix, .4f}, {O1Width, .4f}, {O2Wave, 1}, {O2Level, .4f}, {FType, 4}, {Cutoff, 360}, {Reso, .45f}, {FDrive, .35f}, {FEnv, .45f}, {FDec, 220}, {FSus, 0}, {ADec, 500}, {ASus, 0}, {ARel, 240}, {DlMix, .4f}, {DlFeed, .55f}, {RvMix, .35f}, {RvDecay, 4}}, "", 0, 0, 12.0f},
    {4, 0, "Afro Marimba", {{O1Level, 0}, {O2Wave, 4}, {O2Level, .9f}, {Cutoff, 2600}, {FEnv, .15f}, {FDec, 60}, {FSus, 0}, {PEnv, 1}, {ADec, 320}, {ASus, 0}, {ARel, 220}, {DlMix, .22f}, {RvMix, .22f}, {RvDecay, 1.6f}}, "", 6, 0, 9.3f},
    {4, 0, "Tropical Flute Pluck", {{O1Level, 0}, {O2Wave, 2}, {O2Oct, 3}, {O2Level, .9f}, {NoiseLevel, .06f}, {Cutoff, 2400}, {FEnv, .2f}, {FDec, 90}, {FSus, .1f}, {ADec, 280}, {ASus, .08f}, {ARel, 180}, {DlMix, .25f}, {RvMix, .3f}}, "", 0, 0, 6.1f},
    {4, 0, "Bell Digital", {{O1Level, 0}, {O2Wave, 4}, {O2Oct, 3}, {O2Level, .9f}, {Cutoff, 9000}, {FEnv, 0}, {ADec, 1100}, {ASus, 0}, {ARel, 900}, {HiPass, 200}, {ChMix, .35f}, {DlMix, .25f}, {RvMix, .35f}}, "", 4, 0, 6.8f},
    {4, 0, "Muted Guitar Synth", {{O1Detune, .05f}, {O1Mix, .15f}, {O1Width, .1f}, {FType, 5}, {Cutoff, 1100}, {Reso, .25f}, {FEnv, .35f}, {FDec, 90}, {FSus, 0}, {ADec, 180}, {ASus, 0}, {ARel, 90}, {ChMix, .4f}, {DlMix, .2f}, {RvMix, .12f}}, "", 0, 0, 12.0f},
    {4, 0, "Big Saw Pluck", {{O1Detune, .5f}, {O1Mix, .95f}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .35f}, {Cutoff, 900}, {Reso, .15f}, {FEnv, .5f}, {FDec, 340}, {FSus, 0}, {ADec, 600}, {ASus, 0}, {ARel, 300}, {HiPass, 80}, {RvMix, .35f}, {DlMix, .2f}}, "", 0, 0, 7.6f},
    {4, 0, "Deep Chord Pluck", {{O1Wave, 1}, {O1Detune, .18f}, {O1Mix, .5f}, {O2Wave, 0}, {O2Level, .3f}, {FType, 5}, {Cutoff, 520}, {Reso, .3f}, {FEnv, .4f}, {FDec, 160}, {FSus, 0}, {ADec, 300}, {ASus, 0}, {ARel, 200}, {DlMix, .4f}, {DlTime, 3}, {DlFeed, .6f}, {RvMix, .35f}}, "", 0, 0, 12.0f},
    {4, 0, "Zap", {{O1Level, .5f}, {O1Detune, 0}, {O1Mix, 0}, {O2Wave, 3}, {O2Level, .7f}, {FType, 6}, {Cutoff, 1200}, {Reso, .6f}, {FEnv, .4f}, {FDec, 60}, {FSus, 0}, {PEnv, 24}, {ADec, 160}, {ASus, 0}, {ARel, 100}, {DistMix, .3f}, {DlMix, .2f}}, "", 0, 0, 3.0f},
    {4, 0, "Koto Wire", {{O1Wave, 3}, {O1Detune, .04f}, {O1Mix, .2f}, {O1Width, .3f}, {FType, 8}, {Cutoff, 1500}, {Reso, .35f}, {FEnv, .3f}, {FDec, 120}, {FSus, 0}, {ADec, 650}, {ASus, 0}, {ARel, 350}, {DlMix, .18f}, {RvMix, .25f}}, "", 5, 0, 11.0f},
    {4, 0, "Thumb Piano Morph", {{O1Detune, .15f}, {O1Mix, .5f}, {O2Wave, 2}, {O2Level, .4f}, {Cutoff, 9000}, {FEnv, 0}, {ADec, 420}, {ASus, 0}, {ARel, 260}, {DlMix, .22f}, {RvMix, .22f}, {MMode, 1}, {MAmount, .9f}, {MSpeed, 1.4f}}, "", 0, 11, 8.0f},
    {4, 1, "Melodic Run", {{O1Detune, .12f}, {O1Mix, .4f}, {O1Width, .4f}, {O2Wave, 1}, {O2Level, .4f}, {FType, 4}, {Cutoff, 420}, {Reso, .4f}, {FDrive, .35f}, {FEnv, .42f}, {FDec, 170}, {FSus, 0}, {ADec, 350}, {ASus, 0}, {ARel, 180}, {DlMix, .4f}, {DlFeed, .55f}, {RvMix, .35f}, {SeqGate, 60}, {SeqOn, 1}}, "0! 7 12 3 . 7! 10 . 0! 7 15 12 . 10! 7 3", 0, 0, 7.2f},
    {4, 1, "Trance Arp", {{O1Detune, .38f}, {O1Mix, .8f}, {O2Wave, 1}, {O2Oct, 3}, {O2Level, .3f}, {Cutoff, 500}, {Reso, .3f}, {FEnv, .52f}, {FDec, 150}, {FSus, 0}, {ADec, 350}, {ASus, 0}, {ARel, 160}, {HiPass, 100}, {DlMix, .35f}, {DlFeed, .5f}, {RvMix, .3f}, {SeqGate, 70}, {SeqOn, 1}}, "0! 3 7 12 3! 7 12 15 7! 12 15 19 12! 7 3 7", 0, 0, 2.5f},
    {4, 1, "Afro Pattern", {{O1Level, 0}, {O2Wave, 4}, {O2Level, .9f}, {Cutoff, 2800}, {FEnv, .15f}, {FDec, 60}, {FSus, 0}, {PEnv, 1}, {ADec, 280}, {ASus, 0}, {ARel, 180}, {DlMix, .25f}, {RvMix, .22f}, {SeqSwing, 18}, {SeqGate, 70}, {SeqOn, 1}}, "0! . 7 . . 10! . 7 . 12 . . 5! . 3 .", 6, 0, 5.9f},
    {4, 1, "Tropical Bounce", {{O1Level, 0}, {O2Wave, 2}, {O2Oct, 3}, {O2Level, .9f}, {NoiseLevel, .05f}, {Cutoff, 2600}, {FEnv, .2f}, {FDec, 80}, {FSus, .1f}, {ADec, 240}, {ASus, .05f}, {ARel, 150}, {DlMix, .28f}, {RvMix, .28f}, {SeqGate, 60}, {SeqOn, 1}}, "0! . . 4 . . 7! . . 12 . 7 . 4! . .", 0, 0, 4.2f},
    {4, 1, "Night Bus Echo", {{O1Wave, 1}, {O1Detune, .15f}, {O1Mix, .5f}, {O2Wave, 0}, {O2Level, .3f}, {FType, 4}, {Cutoff, 420}, {Reso, .35f}, {FEnv, .34f}, {FDec, 140}, {FSus, 0}, {ADec, 240}, {ASus, 0}, {ARel, 160}, {DlMix, .5f}, {DlFeed, .65f}, {DlTime, 3}, {RvMix, .4f}, {SeqGate, 50}, {SeqOn, 1}}, "0! . . . . . 3 . . 7! . . . . . .", 0, 0, 11.9f},
    {4, 1, "Bell Cascade", {{O1Level, 0}, {O2Wave, 4}, {O2Oct, 3}, {O2Level, .9f}, {Cutoff, 8000}, {FEnv, 0}, {ADec, 500}, {ASus, 0}, {ARel, 500}, {HiPass, 220}, {DlMix, .35f}, {DlTime, 4}, {RvMix, .45f}, {RvDecay, 5}, {SeqRate, 4}, {SeqSteps, 12}, {SeqGate, 70}, {SeqOn, 1}}, "24! 19 15 12 7 3 22! 17 15 10 7 5", 4, 0, 3.0f},
    {4, 1, "Wood Bar Run", {{O1Detune, .1f}, {O1Mix, .35f}, {O2Wave, 1}, {O2Level, .3f}, {Cutoff, 9000}, {FEnv, 0}, {ADec, 220}, {ASus, 0}, {ARel, 160}, {DlMix, .32f}, {DlFeed, .5f}, {RvMix, .25f}, {MMode, 1}, {MAmount, .9f}, {MSpeed, 1}, {SeqGate, 70}, {SeqOn, 1}}, "0! 7 . 12 10 . 7! . 3 7 . 15! 12 . 10 7", 0, 13, 5.4f},
};
inline constexpr int kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);

inline void parsePattern(const char* s, Step (&steps)[kSeqSteps]) {
    for (Step& x : steps) x = Step{};
    for (int i = 0; i < kSeqSteps && *s; ++i) {
        while (*s == ' ') ++s;
        if (!*s) break;
        Step x;
        if (*s == '.') { x.on = false; ++s; }
        else { char* end; x.semi = (int)std::strtol(s, &end, 10); s = end; }
        for (; *s && *s != ' '; ++s) { if (*s == '!') x.vel = 1; else if (*s == '-') x.vel = .5f; else if (*s == '~') x.slide = true; }
        steps[i] = x;
    }
}

inline Wave presetWave(int id) {
    // amplitudes of the first harmonics
    static const float h[7][16] = {{0},
        {1, .8f, .5f, .35f, 0, .3f, 0, .22f},                                        // organ
        {.5f, .7f, 1, .8f, .35f, .2f, .12f, .1f, .2f, .3f, .22f, .1f, .05f},          // vowel
        {1, .1f, .6f, .05f, .5f, .05f, .35f, .05f, .22f, 0, .12f},                    // digital bass
        {1, .12f, .05f, .5f, .04f, 0, .3f, 0, 0, .16f, 0, 0, 0, .08f},                // bell
        {.7f, .5f, .6f, .9f, 1, .8f, .5f, .3f, .25f, .3f, .28f, .2f, .12f, .1f, .08f, .06f}, // sync
        {1, 0, .06f, .35f, 0, 0, 0, 0, 0, .1f}};                                      // marimba
    Wave w; float peak = 1e-6f;
    for (int i = 0; i < kPoints; ++i) { float x = 0; for (int k = 0; k < 16; ++k) x += h[id][k] * std::sin(6.2831853f * (k + 1) * (i + .5f) / kPoints); w[i] = x; peak = std::max(peak, std::fabs(x)); }
    for (float& x : w) x /= peak;
    return w;
}

template <class F> void applyPreset(int index, F&& set) {
    float v[NumParams];
    for (int i = 0; i < NumParams; ++i) v[i] = defaultNorm(i);
    for (auto& kv : kPresets[index].set) v[kv.first] = toNorm(kv.first, kv.second);
    v[Volume] = toNorm(Volume, kPresets[index].trimDb);
    for (int i = 0; i < NumParams; ++i) set(i, v[i]);
}
} // namespace engine
