// 1.1.0 The cinematic hits: who strikes what, when, and from where. Every family is one recipe that hands its parts to HitSound (Hit.h).
// The numbers of the pads are in FactoryHits.h, which tools/hits.py writes. Eetu's two rules for all of them: an atonal hit is noise in
// character, with no note ringing in it; a tonal hit can be tuned over at least half an octave and stays the same kind of sound.
// Levels are in dB, times in s to fall by 60 dB unless they end in Ms, and pitches in Hz or in times the hit's own.
#pragma once
#include "Hit.h"

namespace nb {

struct HitKnobs { // how a pad turns its hit: -1..1, 0 as made. length: times its own. players: 0 as many as it was made with
    float size = 0, weight = 0, impact = 0, tail = 0, drive = 0, tone = 0, tight = 0, spread = 0, length = 1, vary = 0, beat = .5f; /* s, 1.2.0: the song's, for what leads up to something */ int players = 0;
    static float up(float x, float most, float least) { return x > 0 ? most * x : least * x; } // dB: so many at 1, so many less at -1
    float slower() const { return std::exp2(.45f * size); } // a larger thing takes longer over everything
    float lasts() const { return slower() * std::pow(length, .8f) * std::exp2(tail < 0 ? .9f * tail : .3f * tail); } // what rings by itself: skins, plates, the sub
};

struct HitBody { // what every hit has
    int seed;                                                  // who its players are: the same ones at every strike
    float hz, size;                                            // its main pitch, and how high everything lies that has none
    float crack, crackMs, smack, smackMs, land;                // the strike on top: a crack for the ear, a smack for the room; land: ms a big beater takes to land
    float thump, thumpHz, thumpT;                              // a knock in the chest, just over the main pitch
    float stage, first, last, echoT;                           // the first echoes of the hall: level, the ms between which they come, and how fast they fade
    float wall, wallTilt, wallHigh, wallDrop, wallDropTilt, wallT, wallTTilt; // the noise behind the tail, see HitSound::wall
    float own, ownTilt, ownColour, ownDrop, ownT, ownTTilt;    // the tail made of what sounded, see HitSound::tailOf
    float gap, gapMs, tailCut, scoop, centre;                  // what the tail loses, see HitSound::tailShape
    float press, hot, attack, release, punch, punchMs, fin, wide, split; // the desk
    float meltHz;                                              // how fast its lows wander once they melt
    void soften(float d) { // d: 0 a full strike, 1 none. Softer is duller, with less stick and a shorter, lower tail, and not only quieter
        crack -= 19 * d; smack -= 11 * d; thump -= 3 * d; thumpT *= 1 - .3f * d; wall -= 9 * d; wallHigh -= 2.5f * d; wallT *= 1 - .4f * d; own -= 5 * d; ownTilt -= 1.5f * d; ownDrop += 3 * d; ownT *= 1 - .45f * d; press *= 1 - .2f * d;
    }
    void turn(const HitKnobs& q, bool tonal) {
        const float slow = q.slower(), tail = slow * q.length * std::exp2(q.tail < 0 ? 1.3f * q.tail : .8f * q.tail), hard = q.up(q.impact, 8, 20), bright = 3 * q.tone;
        if (!tonal) hz *= std::exp2(-.4f * q.size); size *= std::exp2(-.55f * q.size + .2f * q.tone); // a tonal hit keeps its note: its size is heard in everything else
        crack += hard + bright; smack += q.up(q.impact, 6, 12); thump += q.up(q.impact, 2.5f, 3) + q.up(q.weight, 2.5f, 8); crackMs *= slow; smackMs *= slow; land += 1.5f * std::max(0.f, q.size) + 5 * std::max(0.f, -q.impact);
        punch = std::max(0.f, punch + q.up(q.impact, 3, 3)); attack *= std::exp2(.6f * q.impact); thumpT *= q.lasts();
        first *= slow; last *= slow; echoT *= slow; stage += q.up(q.tail, 2, 10);
        wall += q.up(q.tail, 7, 22); own += q.up(q.tail, 6, 22); wallT *= tail; ownT *= tail; wallHigh += 2 * q.tone; ownTilt += 1.5f * q.tone; tailCut *= std::exp2(-.3f * q.size); meltHz *= std::exp2(-.6f * q.size);
        press = std::max(0.f, press + q.up(q.drive, 4, 3)); hot += q.up(q.drive, 13, 12); split *= std::exp2(-.4f * std::max(0.f, q.drive)); fin = std::max(0.f, fin + q.up(q.drive, 3, 3)); wide += 3 * std::max(0.f, q.spread);
    }
};

struct TaikoHit { // drums around a stage: a few giants in the middle, a row of alike ones, a few small ones
    int lead, row, little;                                      // how many players of each
    float leadT, rowT, rowTune, smallTune, detune;             // how long they ring, where they are tuned, and how far apart
    float damp, hard, tilt;                                    // the skins: how much sooner the high modes end, up to where the sticks reach (Hz), and dB an octave
    float rowLevel, smallLevel, skin, skinMs, slap, stick;     // skin, slap, stick: three bands of noise in every stroke, from low to high
    float late, bend;                                          // how far apart they strike (1: within 21 ms), and how much sharper a skin starts
    float boom, boomT, boomFast, rise;                         // the sub under them
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); leadT *= long_; rowT *= long_; boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); skinMs *= q.slower(); late *= std::exp2(.5f * q.size - 2 * q.tight); detune *= std::exp2(-.8f * q.tight);
        hard *= std::exp2(-.5f * q.size + 1.2f * q.tone); boom += q.up(q.weight, 7, 24); stick += q.up(q.impact, 8, 18) + 4 * q.tone; slap += q.up(q.impact, 5, 10) + 2 * q.tone; rise *= std::exp2(.6f * q.size); }
    void soften(float d) { stick -= 17 * d; slap -= 11 * d; skin -= 4 * d; hard *= 1 - .62f * d; leadT *= 1 - .4f * d; rowT *= 1 - .5f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; bend *= 1 - .8f * d; }
};

struct SlamHit { // a wall of drums with a steel door on either side
    float drums, drumT, damp, span, late;                      // seven drums; span: how far apart they are tuned
    float body, bodyLen, snap;                                 // two bands of noise in every one of them
    float door, doorHz, doorT, doorMs;                         // the doors; doorMs: how long their notes last before they melt
    float burst, roar, roarMs, roarHz;                         // air that breaks, and a rumble that sinks
    float boom, boomT, boomFast, hold, drive, rise;
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); drumT *= long_; doorT *= long_; doorMs *= q.slower(); boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); roarMs *= long_; bodyLen *= q.slower(); late *= std::exp2(.5f * q.size - 2 * q.tight);
        span *= std::exp2(-.3f * q.tight); boom += q.up(q.weight, 7, 24); snap += q.up(q.impact, 8, 18) + 4 * q.tone; burst += q.up(q.impact, 7, 16) + 3 * q.tone; body += q.up(q.impact, 3, 6); drive = std::clamp(drive + q.up(q.drive, .3f, .3f), 0.f, 1.f); rise *= std::exp2(.6f * q.size); }
    void soften(float d) { snap -= 17 * d; burst -= 17 * d; body -= 7 * d; roar -= 9 * d; door -= 5 * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; drumT *= 1 - .45f * d; doorT *= 1 - .45f * d; drive *= 1 - .6f * d; }
};

struct GongHit { // a tam-tam: a mallet, metal that is soon gone, and a wide bloom of air. Two banks of Bronze.h
    float plate, low, lowSlope, lowT, rough;                   // how small the plate is, and its lowest notes, in pairs that beat
    float wash, uneven, weight, high, bloom, dip;              // the bloom: level, unevenness, tilt under and over 1.4 kHz, and how slowly and how far it comes up
    float metal, metalT, airT, fall, grain;                    // the metal over the air, how long each lasts, and the plate's fine hills and valleys
    float boom, boomT, boomFast, rise;
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); lowT *= long_; airT *= long_; metalT *= long_; boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); plate *= std::exp2(-.4f * q.size); bloom *= std::exp2(.5f * q.size);
        boom += q.up(q.weight, 7, 24); high += 6 * q.tone; metal += q.up(q.impact, 4, 6); rise *= std::exp2(.6f * q.size); }
    void soften(float d) { metal -= 5 * d; lowT *= 1 - .4f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; airT *= 1 - .35f * d; metalT *= 1 - .4f * d; bloom *= 1 + .4f * d; dip *= 1 - .4f * d; high -= 12 * d; }
};

struct DropHit { // a sub that falls, with a growl of saws on its pitch
    float start, top, fallT, curve, hold, ring, drive;         // from start through top (times its pitch) down to .78 of it; fallT in s
    float growl, growlCut, growlEnd, growlT, growlRing, growlDrive, growlHz; // the filter sinks from growlCut to growlEnd (Hz) in growlT; growlHz: how fast they blur
    float drums, drumT, body, snap, air, airHz, airMs;         // four drums at the strike, and air that sinks with the drop
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); ring *= long_; growlRing *= long_; growlT *= q.slower(); fallT *= q.slower() * std::sqrt(q.length); hold *= long_; drumT *= long_; airMs *= long_; snap += q.up(q.impact, 8, 18) + 4 * q.tone; body += q.up(q.impact, 4, 8); drums += q.up(q.impact, 3, 6);
        growlCut *= std::exp2(q.tone + .5f * q.drive - .4f * q.size); growl += q.up(q.drive, 4, 10); growlDrive = std::clamp(growlDrive + .4f * q.drive, 0.f, 1.f); drive = std::clamp(drive + .3f * q.drive, 0.f, 1.f); air += q.up(q.tail, 4, 10); }
    void soften(float d) { snap -= 17 * d; body -= 7 * d; growl -= 7 * d; air -= 9 * d; growlRing *= 1 - .45f * d; growlT *= 1 - .3f * d; ring *= 1 - .4f * d; drumT *= 1 - .45f * d; drive *= 1 - .6f * d; growlCut *= 1 - .6f * d; }
};

struct BellHit { // tonal: a bell cast for the note it plays, over a sub in tune with it. A lower note is a bigger bell
    float bell, bright, ring, beat, octave, cents, clank;      // five of them a few cents apart, two an octave up; beat: how fast each partial beats
    float sub, sub2, subT, subHold, drive, drum, knock;
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); ring *= long_; subT *= long_ * std::exp2(.4f * q.weight); subHold *= long_; sub += q.up(q.weight, 7, 24); clank += q.up(q.impact, 8, 16) + 4 * q.tone; knock += q.up(q.impact, 5, 12); drum += q.up(q.impact, 3, 6); bright += 2 * q.tone; cents *= std::exp2(-1.5f * q.tight); beat *= std::exp2(-q.tight);
        drive = std::clamp(drive + .3f * q.drive, 0.f, 1.f); }
    void soften(float d) { clank -= 14 * d; knock -= 6 * d; drum -= 2 * d; bright -= 3 * d; subT *= 1 - .35f * d; ring *= 1 - .25f * d; }
};

struct KettleHit { // tonal: timpani. A kettle holds its skin so that the notes it rings on stand near 2 : 3 : 4 : 5 : 6, which the ear takes for one note
    int count;                                                 // how many drums play the note together
    float skin, bright, ring, dull, cents, spot;               // level, dB an octave, s, how much sooner the high ones end, how far apart they are tuned, and where they are struck
    float dead, felt, flap;                                    // the thud of the mode the kettle swallows, the felt on the skin, and the skin's own noise
    float sub, sub2, subT, subHold, drive;                     // the same sub as the bell's
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); ring *= long_; subT *= long_ * std::exp2(.4f * q.weight); subHold *= long_; sub += q.up(q.weight, 7, 24); felt += q.up(q.impact, 8, 14) + 4 * q.tone; flap += q.up(q.impact, 5, 10); dead += q.up(q.impact, 3, 6); bright += 2.5f * q.tone; cents *= std::exp2(-1.5f * q.tight);
        drive = std::clamp(drive + .3f * q.drive, 0.f, 1.f); }
    void soften(float d) { felt -= 14 * d; flap -= 7 * d; dead -= 2 * d; bright -= 4 * d; subT *= 1 - .35f * d; ring *= 1 - .25f * d; }
};

struct WoodHit { // sticks, rims, logs and beams: every player strikes one piece of wood, which knocks and does not ring
    int count;
    float woodHz, wood, woodT, dull, span;                     // the pieces: pitch (times the hit's own), level, s, how much sooner the high modes end, and how far apart they are (octaves)
    float knock, knockMs, click, clickMs;                      // two bands of noise in every one of them
    float late;                                                // ms within which they strike
    float chips, chipsMs;                                      // what splits off afterwards: small cracks, fewer and fewer
    float falls, fallsMs;                                      // the wood comes down again, twice, each time softer and sooner after the last
    float boom, boomT, boomFast, rise;
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); woodT *= std::sqrt(long_); knockMs *= q.slower(); boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); late *= std::exp2(.5f * q.size - 2 * q.tight); chipsMs *= long_; chips += q.up(q.tail, 4, 14);
        boom += q.up(q.weight, 7, 24); click += q.up(q.impact, 8, 18) + 4 * q.tone; knock += q.up(q.impact, 4, 8); rise *= std::exp2(.6f * q.size); }
    void soften(float d) { click -= 17 * d; knock -= 7 * d; chips -= 14 * d; falls -= 8 * d; woodT *= 1 - .35f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; }
};

struct SteelHit { // anvils, rails, doors and containers: pieces of steel that are struck and melt into noise before a note can settle
    int count, modes;                                          // pieces, and how many notes each of them has
    float steelHz, span, wide, steel, tilt, steelT, dull;      // where they begin (times the hit's own pitch), how far apart the pieces are and how far up each one goes (octaves), level, dB an octave, s, how much sooner the high ones end
    float melts, melted;                                       // ms until its notes are noise, and how wide that is (share of the note)
    float clank, clankMs, box, boxHz, boxMs;                   // the hammer on it, and the air inside
    float late, falls, fallsMs, rattle, rattleMs;              // ms between them; it lands again, twice; what hangs loose rattles on
    float boom, boomT, boomFast, rise;
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); steelT *= long_; melts *= q.slower(); boxMs *= long_; rattleMs *= q.slower(); fallsMs *= q.slower(); boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); late *= std::exp2(.5f * q.size - 2 * q.tight); steelHz *= std::exp2(-.2f * q.size);
        boom += q.up(q.weight, 7, 24); clank += q.up(q.impact, 8, 18) + 4 * q.tone; box += q.up(q.impact, 3, 6); tilt += 1.5f * q.tone; rise *= std::exp2(.6f * q.size); }
    void soften(float d) { clank -= 16 * d; box -= 6 * d; tilt -= 3 * d; rattle -= 12 * d; falls -= 8 * d; steelT *= 1 - .4f * d; boxMs *= 1 - .3f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; }
};

struct CymbalHit { // two of Bronze.h's cymbals, larger than a drummer's, with the air of a hall behind them
    float first, plate, lasts, level;                          // which kind, how small (times its own), how long, level
    float second, plate2, lasts2, level2;
    float swell;                                               // s that soft mallets roll up to the strike (0: struck at once)
    float splash, boom, boomT, boomFast, rise;                 // the short middle of a crash, and what a stage adds under it
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); lasts *= long_; lasts2 *= long_; plate *= std::exp2(-.4f * q.size); plate2 *= std::exp2(-.4f * q.size); boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); boom += q.up(q.weight, 7, 24); splash += q.up(q.impact, 5, 10); rise *= std::exp2(.6f * q.size); }
    void soften(float d) { splash -= 9 * d; lasts *= 1 - .35f * d; lasts2 *= 1 - .35f * d; level2 -= 6 * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; }
};

struct NoteHit { // tonal: strings, tubes and bowed metal. A set of partials, the thing that sets them going, and the same sub as the bell's
    int set, count;                                            // 0 strings, 1 a tube, 2 a bowed bar; how many play the note together
    float level, bright, ring, dull, cents, beat;              // level, dB an octave, s, how much sooner the high ones end, how far apart they are tuned, and how fast each one beats by itself
    float stretch, spot, top;                                  // how stiff a string is, where it is struck or plucked (share of its length), and Hz where the hammer's or finger's softness begins
    float speak, late;                                         // ms to speak, ms between the players
    float knock, knockHz, knockMs, snap, snapHz, snapMs, breath; // the hammer or the fingerboard, the slap or the click on top, and the bow's own noise
    float sub, sub2, subT, subHold, drive;
    float even;                                                // dB less an octave up, so that the high notes are no louder to the ear
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); ring *= long_; subT *= long_ * std::exp2(.4f * q.weight); subHold *= long_; sub += q.up(q.weight, 7, 24); knock += q.up(q.impact, 5, 10); snap += q.up(q.impact, 8, 18) + 4 * q.tone; breath += 5 * q.tone; bright += 1.5f * q.tone; speak *= std::exp2(.7f * q.size - 1.2f * q.impact); late *= std::exp2(.5f * q.size - 2 * q.tight); drive = std::clamp(drive + .3f * q.drive, 0.f, 1.f); top *= std::exp2(-.3f * q.size + .5f * q.tone); }
    void soften(float d) { snap -= 17 * d; knock -= 7 * d; breath -= 6 * d; bright -= 3.5f * d; top *= std::exp2(-1.3f * d); speak *= 1 + .7f * d; subT *= 1 - .35f * d; ring *= 1 - .25f * d; }
};

struct BraamHit { // tonal: 1.2.0. A choir of machines on one note: saws, or sines that bend each other, through a filter that opens like a mouth, into a loudspeaker
    int kind, count;                                           // 0 brass, 1 saws, 2 metal, 3 a torn speaker, 4 the voice of a boom; how many play
    float level, cents, below, above;                          // dB, how far apart they are tuned, and how loud those an octave under and over the note are
    float attack, hold, ring;                                  // s
    float shut, open, opens, closes, q, track;                 // the filter (times the note), s to open, s to close; track: 1 it follows the note, 0 it stands still
    float mouth1, gain1, mouth2, gain2;                        // two bands that stand out (Hz)
    float push, crook, gap, top;                               // the loudspeaker, see HitSound::Horn
    float flutter, depth, uneven;
    float index, ratio, indexT, indexEnd;
    float scoop, scoopT, sway, swayHz, haze, buzz;
    float bite, biteHz, biteMs, breath;                        // what is heard before the note: a stab of noise, and air
    float sub, sub2, subT, subHold, drive;                     // the same sub as the bell's
    float even;                                                // dB less an octave up
    float pulse, pulseHz, clang, clangBy, crush, bits;         // 1.2.0, what makes it a machine: see HitSound::Horn. clang: its ring, clangBy and crush: times the note
    float flange, flangeHz, flangeMs, talk, talkHz, talkQ;
    float gate, gateHz, gateEnd, gateT, dive, diveT;
    float zap, zapFrom, zapTo, zapMs;                          // a beam: level, from where to where (times the note), and how fast it falls
    int chats;
    float chat, chatHz, chatT;                                 // a computer that answers: so many short tones out of the note's own overtones, their level, their middle, and for how long
    void turn(const HitKnobs& q_) { const float long_ = q_.lasts(); chatT *= long_; diveT *= long_; gateT *= long_; zap += q_.up(q_.impact, 5, 12); chat += q_.up(q_.tail, 5, 14) + 2 * q_.tone; bits -= 1.2f * q_.drive; hold *= long_; ring *= long_; closes *= long_; subT *= long_ * std::exp2(.4f * q_.weight); subHold *= long_; sub += q_.up(q_.weight, 7, 24); attack *= std::exp2(.7f * q_.size - 1.4f * q_.impact); opens *= std::exp2(.5f * q_.size - 1.2f * q_.impact);
        bite += q_.up(q_.impact, 7, 14); open *= std::exp2(1.1f * q_.tone + .4f * q_.drive); push += q_.up(q_.drive, 10, 9); buzz *= std::exp2(q_.drive); top *= std::exp2(.6f * q_.tone); cents *= std::exp2(-1.5f * q_.tight); drive = std::clamp(drive + .3f * q_.drive, 0.f, 1.f); index *= std::exp2(.7f * q_.tone); }
    void soften(float d) { zap -= 12 * d; chat -= 9 * d; open *= std::exp2(-1.9f * d); bite -= 12 * d; push -= 7 * d; attack *= 1 + .8f * d; opens *= 1 + d; hold *= 1 - .3f * d; ring *= 1 - .3f * d; index *= 1 - .6f * d; buzz *= 1 - .7f * d; subT *= 1 - .35f * d; }
};

struct QuakeHit { // 1.2.0: a boom that breaks its loudspeaker, or the ground that moves. Noise in character: the pitch wanders so fast that none is left
    float grit, gritT, open, shut, push, crook, gap, buzz, haze; // the torn part: level, s, where its filter begins and ends (times its pitch), and the loudspeaker
    int waves;
    float earth, earthHz, earthT;                              // rumble that comes in waves: how many, level, height (times its pitch), s
    float stones, stonesHz, stonesT;                           // what it shakes loose
    float knock, knockHz, knockMs, snap;                       // the strike
    float boom, start, sink, boomT, boomFast, hold, drive, rise;
    float pulse, pulseHz, clang, clangBy, crush, bits;         // 1.2.0, what makes it a machine: see HitSound::Horn. clang: its ring, clangBy and crush: times the note
    float flange, flangeHz, flangeMs, talk, talkHz, talkQ;
    float gate, gateHz, gateEnd, gateT, dive, diveT;
    float zap, zapFrom, zapTo, zapMs;                          // a beam: level, from where to where (times the note), and how fast it falls
    int chats;
    float chat, chatHz, chatT;                                 // a computer that answers: so many short tones out of the note's own overtones, their level, their middle, and for how long
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); chatT *= long_; diveT *= long_; gateT *= long_; zap += q.up(q.impact, 5, 12); chat += q.up(q.tail, 5, 14) + 2 * q.tone; bits -= 1.2f * q.drive; gritT *= long_; earthT *= long_; stonesT *= long_; boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); hold *= long_; boom += q.up(q.weight, 7, 24); knock += q.up(q.impact, 5, 10); snap += q.up(q.impact, 8, 18) + 4 * q.tone; grit += q.up(q.drive, 4, 12); push += q.up(q.drive, 8, 8);
        open *= std::exp2(q.tone); stones += q.up(q.tail, 4, 14) + 2 * q.tone; earth += q.up(q.tail, 3, 6); drive = std::clamp(drive + .3f * q.drive, 0.f, 1.f); rise *= std::exp2(.6f * q.size); }
    void soften(float d) { zap -= 12 * d; chat -= 9 * d; snap -= 17 * d; knock -= 7 * d; grit -= 9 * d; push -= 6 * d; open *= std::exp2(-1.5f * d); stones -= 14 * d; earthT *= 1 - .3f * d; gritT *= 1 - .4f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; drive *= 1 - .6f * d; }
};

struct FutureHit { // 1.2.0: impacts out of a machine that breaks, and whatever leads up to a hit or away from it, by the song's own beats
    int tuned, cuts, cutFast;                                  // 1: it has a note; pieces a beat, at first and in the end
    float beats, fadeT;                                        // how long it is on its way, and s to fall by 60 dB when it is there. beats 0: it starts at its loudest, under 0: and takes so many to go
    float from, shape, cut;                                    // dB it begins under its loudest, how late most of it comes, how deep it is cut
    float air, airFrom, airTo, airBend, airQ, airFall, airFallT; // the wind: level, its band at first and where it leads (Hz), then where it falls to and how fast
    float hiss, hissFrom, hissTo;                              // a second, higher one
    float pan, width;                                          // it passes from one side to the other
    float voice, cents, lift, liftShape, open, shut, push, crook, gap, buzz, haze, bottom;
    int count;
    float boom, start, sink, boomT, boomFast, hold, drive, rise;
    float knock, knockHz, knockMs, snap;
    int arcs;
    float arc, arcHz, arcT;                                    // sparks: how many, level, height, for how long
    int shreds;
    float shred, shredHz;                                      // bits of sound that get stuck and repeat, on the beat's own grid
    float close;                                               // a thud where it leads to
    float pulse, pulseHz, clang, clangBy, crush, bits;         // 1.2.0, what makes it a machine: see HitSound::Horn. clang: its ring, clangBy and crush: times the note
    float flange, flangeHz, flangeMs, talk, talkHz, talkQ;
    float gate, gateHz, gateEnd, gateT, dive, diveT;
    float zap, zapFrom, zapTo, zapMs;                          // a beam: level, from where to where (times the note), and how fast it falls
    int chats;
    float chat, chatHz, chatT;                                 // a computer that answers: so many short tones out of the note's own overtones, their level, their middle, and for how long
    void turn(const HitKnobs& q) { const float long_ = q.lasts(); if (beats == 0) { fadeT *= long_; airFallT *= long_; diveT *= long_; gateT *= long_; } chatT *= long_; arcT *= long_; boomT *= long_ * std::exp2(.4f * q.weight); boomFast *= long_ * std::exp2(.4f * q.weight); hold *= long_; zap += q.up(q.impact, 5, 12); snap += q.up(q.impact, 8, 18) + 4 * q.tone; knock += q.up(q.impact, 5, 10); arc += q.up(q.impact, 3, 6) + 2 * q.tone; close += q.up(q.impact, 5, 12); bits -= 1.2f * q.drive; push += q.up(q.drive, 8, 8);
        boom += q.up(q.weight, 7, 24); chat += q.up(q.tail, 5, 14); hiss += 6 * q.tone; airTo *= std::exp2(.7f * q.tone - .4f * q.size); airFrom *= std::exp2(-.4f * q.size); open *= std::exp2(q.tone); drive = std::clamp(drive + .3f * q.drive, 0.f, 1.f); cents *= std::exp2(-1.5f * q.tight); }
    void soften(float d) { zap -= 12 * d; chat -= 9 * d; snap -= 17 * d; knock -= 7 * d; arc -= 8 * d; shred -= 5 * d; hiss -= 10 * d; airTo *= std::exp2(-1.3f * d); open *= std::exp2(-1.7f * d); push -= 6 * d; close -= 8 * d; if (beats <= 0) fadeT *= 1 - .3f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; drive *= 1 - .6f * d; }
};

struct MythHit { // 1.3.0: sounds out of old tales. Skins, plates, stones, breath, a throat and glass, each of them heard only where a hit asks for it
    int tuned, chord, drums;                                   // 1: it has a note; which tones it leaves behind (kGlass); how many drums
    float beats;                                               // > 0: it leads up to its blow, for so many of the song's beats. The boom and what comes again are at its start then, everything else is struck where it arrives
    float drum, drumHz, drumT, damp, hard, span, late;         // level, pitch (times the hit's own), s, how much sooner the high modes end, how hard the sticks are (Hz), how far apart they are tuned (octaves) and struck (ms)
    float skin, skinMs, stick;                                 // two bands of noise in every one of them
    int pieces;
    float plate, plateHz, plateT, dull, wide, melts, melted;   // metal: so many pieces, as in SteelHit
    float clank, clankMs;
    int grains;
    float grain, grainHz, grainWide, grainQ, grainMs, grainAt, grainT, grainFall; // small things: level, height, how far around it (octaves), how sharp, how long each one is, from when (s), for how long, and dB from the first to the last
    float air, airUp, airLow, airShape, air1, air2, airBend, airQ, airT, airFall, airFallT; // breath: level, s until it is there, dB it begins under that, the shape of the way, its band at first and there (Hz), then s to fall by 60 dB, and where its band falls to
    float hiss, hiss1, hiss2, width;                           // a second, higher one, and how wide both are
    int voices;
    float voice, voiceHz, cents, attack, hold, ring, shut, open, opens, closes, q; // the throat: level, its pitch (times the hit's own), s, and a filter (times that)
    float mouth1, gain1, mouth2, gain2, push, crook, gap, buzz, haze, hazeHz, flutter, depth, uneven, scoop, scoopT, dive, diveT, climb, bottom; // climb: semitones it comes up from until the breath is there
    int tones;
    float glass, bright, glassT, speak, beat;                  // high clear tones that are rubbed, not struck; without a note a shimmer around grainHz: dB an octave, s, ms to speak, and how fast they beat
    float boom, start, sink, boomT, boomFast, drop, drive, rise; // drop: s it holds
    int again;
    float againS, againLess, knock, knockHz, knockMs, snap;    // the boom comes again: so many times, after so many s, dB less each time
    float sub, sub2, subT, subHold;                            // under a note, the same sub as the bell's
    void turn(const HitKnobs& k) { const float long_ = k.lasts(), slow = k.slower(); drumT *= long_; plateT *= long_; grainT *= slow * k.length; airT *= long_; airUp *= slow * std::sqrt(k.length); hold *= long_; ring *= long_; closes *= long_; glassT *= long_; boomT *= long_ * std::exp2(.4f * k.weight); boomFast *= long_ * std::exp2(.4f * k.weight); subT *= long_ * std::exp2(.4f * k.weight); subHold *= long_; diveT *= slow; againS *= slow;
        late *= std::exp2(.5f * k.size - 2 * k.tight); hard *= std::exp2(1.2f * k.tone - .5f * k.size); boom += k.up(k.weight, 7, 24); sub += k.up(k.weight, 7, 24); knock += k.up(k.impact, 5, 10); snap += k.up(k.impact, 8, 18) + 4 * k.tone; stick += k.up(k.impact, 8, 18) + 4 * k.tone; clank += k.up(k.impact, 8, 18) + 4 * k.tone; grain += k.up(k.tail, 4, 12) + 2 * k.tone; air += k.up(k.tail, 3, 8); hiss += 5 * k.tone;
        push += k.up(k.drive, 9, 9); open *= std::exp2(k.tone); buzz *= std::exp2(k.drive); drive = std::clamp(drive + .3f * k.drive, 0.f, 1.f); cents *= std::exp2(-1.2f * k.tight); air1 *= std::exp2(-.4f * k.size); air2 *= std::exp2(.6f * k.tone - .4f * k.size); mouth1 *= std::exp2(-.3f * k.size); mouth2 *= std::exp2(-.3f * k.size); bright += 2 * k.tone; rise *= std::exp2(.6f * k.size); }
    void soften(float d) { stick -= 17 * d; snap -= 17 * d; clank -= 14 * d; skin -= 5 * d; knock -= 7 * d; grain -= 13 * d; hiss -= 11 * d; air -= 4 * d; air2 *= std::exp2(-.9f * d); voice -= 3 * d; open *= std::exp2(-1.6f * d); push -= 6 * d; hard *= 1 - .6f * d; bright -= 3 * d; drumT *= 1 - .4f * d; plateT *= 1 - .4f * d; ring *= 1 - .3f * d; hold *= 1 - .3f * d; airT *= 1 - .3f * d; boomT *= 1 - .4f * d; boomFast *= 1 - .4f * d; drive *= 1 - .6f * d; subT *= 1 - .35f * d; }
};

struct HitLevels { float note; struct { float top, peak, over, out, body; } at[4]; }; // what the desk is set to at that note, at the strengths 1, .75, .5 and .25, see dev/hitlevels.cpp
inline float onTheBeat(float length) { // the part of its length that such a hit takes: the nearest of these
    static constexpr float kSteps[9] = {.125f, .25f, .5f, .75f, 1, 1.5f, 2, 3, 4}; float times = 1; for (float x : kSteps) if (std::fabs(std::log2(length / x)) < std::fabs(std::log2(length / times))) times = x; return times; }
struct HitKind { const char* name; HitBody body; const TaikoHit* taiko; const SlamHit* slam; const GongHit* gong; const DropHit* drop; const BellHit* bell; const KettleHit* kettle; const WoodHit* wood; const SteelHit* steel; const CymbalHit* cymbal; const NoteHit* note; const BraamHit* braam; const QuakeHit* quake; const FutureHit* future; const MythHit* myth; const HitLevels* levels; int notes; // one of the fourteen says which recipe it follows
    float beats() const { return future ? future->beats : myth ? myth->beats : 0.f; } // > 0: how many beats it leads up to where it arrives, < 0: how many it takes to go
    bool tonal() const { return bell || kettle || note || braam || (future && future->tuned) || (myth && myth->tuned); }
    int players() const { return taiko ? taiko->lead + taiko->row + taiko->little : slam ? 7 : gong ? 1 : drop ? 4 : kettle ? kettle->count : wood ? wood->count : steel ? steel->count : cymbal ? 2 : note ? note->count : braam ? braam->count : quake ? 1 : future ? future->count : myth ? std::max({myth->drums, myth->pieces, myth->voices, 1}) : 5; }
    float weight(const HitKnobs& q) const { return drop ? q.up(q.weight, 5, 12) : q.up(q.weight, 7, 24); } // dB the sub gains or loses. In a drop it is the hit itself
    float length() const { return body.wallT; } // s: what a pad's Decay says when the hit is as long as it was made
};

#include "FactoryHits.h" // kHits[]: only ever added to at the end once released, because projects save a hit by its place

struct Dice { // the random numbers of Python's `random`, so that every pad keeps the very players it was approved with
    explicit Dice(uint32_t seed) {
        m[0] = 19650218u; for (int i = 1; i < kN; ++i) m[i] = 1812433253u * (m[i - 1] ^ (m[i - 1] >> 30)) + i;
        int i = 1; auto stir = [&](uint32_t by, uint32_t plus, uint32_t each) { m[i] = (m[i] ^ ((m[i - 1] ^ (m[i - 1] >> 30)) * by)) + plus - each * i; if (++i == kN) { m[0] = m[kN - 1]; i = 1; } };
        for (int k = 0; k < kN; ++k) stir(1664525u, seed, 0);
        for (int k = 1; k < kN; ++k) stir(1566083941u, 0, 1);
        m[0] = 0x80000000u;
    }
    double random() { const uint32_t a = word() >> 5, b = word() >> 6; return (a * 67108864. + b) / 9007199254740992.; }
    float from(double a, double b) { return (float)(a + (b - a) * random()); }
    double normal(double middle, double width) { if (kept) { kept = false; return middle + spare * width; } const double turn = random() * 6.283185307179586, away = std::sqrt(-2 * std::log(1 - random())); spare = std::sin(turn) * away; kept = true; return middle + std::cos(turn) * away * width; }
private:
    static constexpr int kN = 624; uint32_t m[kN]; int at = kN; bool kept = false; double spare = 0;
    uint32_t word() {
        if (at == kN) { for (int i = 0; i < kN; ++i) { const uint32_t y = (m[i] & 0x80000000u) | (m[(i + 1) % kN] & 0x7FFFFFFFu); m[i] = m[(i + 397) % kN] ^ (y >> 1) ^ (y & 1 ? 0x9908B0DFu : 0u); } at = 0; }
        uint32_t y = m[at++]; y ^= y >> 11; y ^= (y << 7) & 0x9D2C5680u; y ^= (y << 15) & 0xEFC60000u; return y ^ (y >> 18);
    }
};

class HitRecipe { // puts one strike together
public:
    HitRecipe(HitSound& sound, const HitKind& kind, float velocity, float note, Rng& each, const HitKnobs& knobs = {}) : s(sound), k(kind), q(knobs), h(kind.body), dice((uint32_t)kind.body.seed), more((uint32_t)kind.body.seed + 7919u), luck(each), at(note), soft(1 - std::clamp(velocity, 0.f, 1.f)) {
        h.turn(q, k.tonal()); h.soften(soft); if (!k.tonal()) h.size *= std::exp2(note / 24); /* tuned up or down, the sticks and the air follow half the way, as with a smaller or a larger drum */ hz = h.hz * std::exp2((note + (k.tonal() ? 0.f : wob(.35f))) / 12); s.begin((uint32_t)h.seed, luck); { const float dull = std::max(soft, -.9f * q.tone); desk.dark = dull > 0 ? 14000 * std::exp2(-5 * dull) : 0; }
        if (k.taiko) taiko(*k.taiko); else if (k.slam) slam(*k.slam); else if (k.gong) gong(*k.gong); else if (k.drop) drop(*k.drop); else if (k.bell) bell(*k.bell); else if (k.kettle) kettle(*k.kettle); else if (k.wood) wood(*k.wood); else if (k.steel) steel(*k.steel); else if (k.cymbal) cymbal(*k.cymbal); else if (k.note) strings(*k.note); else if (k.braam) braam(*k.braam); else if (k.quake) quake(*k.quake); else if (k.future) future(*k.future); else if (k.myth) myth(*k.myth);
        s.tailShape(std::max(20.f, h.tailCut), h.scoop, 300, h.centre, h.gap, h.gapMs, (k.taiko ? .85f : .95f) * stand(1), 140);
        desk.press = h.press; desk.hot = h.hot; desk.attack = h.attack; desk.release = h.release; desk.split = h.split; desk.wide = h.wide; desk.fin = h.fin; desk.punch = h.punch; desk.punchMs = h.punchMs;
    }
    void strike(const HitSound::Level& level) { s.strike(desk, level); }
    void strike(float peak = -3) { // sets the desk for this strike: its highest sample comes to about so many dB
        if (k.note) peak -= k.note->even * at / 12; if (k.braam) peak -= k.braam->even * at / 12; if (k.future && k.future->tuned) peak -= .5f * at / 12; if (k.myth && k.myth->tuned) peak -= .8f * at / 12;
        const float v = std::clamp(4 * soft, 0.f, 3.f); const int i = std::min(2, (int)v); int n = 0; while (n + 2 < k.notes && at > k.levels[n + 1].note) ++n; const HitLevels &a = k.levels[n], &b = k.levels[std::min(n + 1, k.notes - 1)]; const float y = k.notes > 1 ? std::clamp((at - a.note) / (b.note - a.note), 0.f, 1.f) : 0.f;
        auto of = [&](auto part) { auto one = [&](const HitLevels& l) { return part(l.at[i]) + (part(l.at[i + 1]) - part(l.at[i])) * (v - i); }; return one(a) + (one(b) - one(a)) * y; };
        const float loud = s.guess(desk), out = db(of([](auto& l) { return l.out; })), body = db(of([](auto& l) { return l.body; })), sub = std::pow(10.f, k.weight(q) / 20);
        HitSound::Level set; set.top = loud + of([](auto& l) { return l.top; }); set.into = db(-loud - of([](auto& l) { return l.peak; })); set.over = db(of([](auto& l) { return l.over; })); set.out = db(peak - q.up(q.drive, 3.6f, 2.4f) + (k.gong ? 3.f : 1.3f) * std::max(0.f, -q.tone) - q.spread - .7f * q.impact) / (std::cbrt(out) * std::pow(body + std::max(0.f, out - body) * sub, 2 / 3.f)); s.strike(desk, set); // a knob changes the sound and leaves the loudness
    }
    static void warm() { swing(0, 0); noiseTable(); Fft::of(HitSound::kFrame); } // makes the tables, so that the first strike doesn't have to
    HitSound::Desk desk;

private:
    using Tone = HitSound::Tone;
    Rng own_; HitSound& s; const HitKind& k; const HitKnobs q; HitBody h; Dice dice, more; Rng& luck; float at, soft, hz = 0; // dice: the players it was approved with. more: those who join them
    float wob(float amount) { return q.vary > 0 ? amount * q.vary * luck.next() : 0.f; } // no two strikes are alike
    float stand(float pan) const { return std::clamp(pan * (1 + q.spread), -1.f, 1.f); }
    int players(int most) const { return q.players > 0 ? std::min(q.players, most) : k.players(); }
    static float db(float d) { return std::pow(10.f, d / 20); }

    // ---- what several families share
    void melting(float below, float lowMs = 150, float lowEven = .7f) { s.melting(1, 40, .3f, .2f, 1, lowMs, h.meltHz, lowEven, below); } // every note is a band of noise after 40 ms, and the weight of the hit moves as one thing
    void front(float f) {
        const int n = players(16); const float loose = n > 1 ? k.gong ? std::exp2(-q.tight) : std::max(0.f, -q.tight) : 0.f; // loose players are heard one by one
        s.crack(0, 5600 * h.size, 3200 * h.size, 5, .55f, h.land, h.crackMs, db(h.crack - 4 * std::min(1.f, loose)), 0, .6f * stand(1)); s.crack(0, 1900 * h.size, 800 * h.size, 12, .6f, h.land, h.smackMs, db(h.smack - 4 * std::min(1.f, loose)), 0, .3f * stand(1));
        if (loose > 0) for (int i = 0; i < std::min(4, n - 1); ++i) {
            static constexpr struct { float at, less, pan; } kLate[4] = {{.018f, 3, -.55f}, {.031f, 6, .6f}, {.011f, 5, .3f}, {.047f, 8, -.35f}}; const auto& c = kLate[i]; const float at_ = std::max(0.f, c.at * (.5f + .5f * std::min(2.f, loose)) * std::exp2(.5f * q.size) + wob(.006f)), less = c.less + 6 * std::max(0.f, 1 - loose);
            s.crack(at_, 5100 * h.size, 3000 * h.size, 5, .55f, h.land, .8f * h.crackMs, db(h.crack - less), stand(c.pan), .2f * stand(1)); s.crack(at_, 1700 * h.size, 800 * h.size, 12, .6f, h.land, .8f * h.smackMs, db(h.smack - less), stand(c.pan), .1f * stand(1));
        }
        s.boom(f * h.thumpHz * 2.4f, f * h.thumpHz * 1.15f, .009f, f * h.thumpHz, .06f, 1, .0008f, .012f, h.thumpT, 1.4f * h.thumpT, .25f, db(h.thump), 0, true);
    }
    struct Skin { float zero; int lines; }; // a mode of a round skin: a zero of the Bessel function J(lines), and how many diameters stand still
    static constexpr Skin kSkin[44] = {{2.404826f, 0}, {3.831706f, 1}, {5.135622f, 2}, {5.520078f, 0}, {6.380162f, 3}, {7.015587f, 1}, {7.588342f, 4}, {8.417244f, 2}, {8.653728f, 0}, {8.771484f, 5}, {9.761023f, 3}, {9.93611f, 6}, {10.17347f, 1}, {11.06471f, 4}, {11.08637f, 7}, {11.61984f, 2}, {11.79153f, 0}, {12.22509f, 8}, {12.3386f, 5}, {13.0152f, 3}, {13.32369f, 1}, {13.3543f, 9}, {13.58929f, 6}, {14.37254f, 4}, {14.47550f, 10}, {14.79595f, 2}, {14.82127f, 7}, {14.93092f, 0}, {15.58985f, 11}, {15.70017f, 5}, {16.03777f, 8}, {16.22347f, 3}, {16.47063f, 1}, {16.69825f, 12}, {17.0038f, 6}, {17.24122f, 9}, {17.616f, 4}, {17.80144f, 13}, {17.95982f, 2}, {18.07106f, 0}, {18.28758f, 7}, {18.43346f, 10}, {18.98013f, 5}, {19.40942f, 3}};
    static float swing(int mode, float spot) { // how far a mode swings when it is struck at `spot`, 0 the middle .. 1 the edge: J(lines, zero * spot)
        static constexpr int kSpots = 96;
        static const std::vector<float> table = [] {
            std::vector<float> v(44 * (kSpots + 1));
            for (int m = 0; m < 44; ++m)
                for (int i = 0; i <= kSpots; ++i) {
                    const int n = kSkin[m].lines; const double x = .5 * kSkin[m].zero * i / kSpots; double term = 1;
                    for (int k = 1; k <= n; ++k) term *= x / k;
                    double sum = term;
                    for (int k = 1; k < 40; ++k) { term *= -x * x / (k * (double)(n + k)); sum += term; }
                    v[m * (kSpots + 1) + i] = (float)sum;
                }
            return v;
        }();
        const float at = std::clamp(spot, 0.f, .9999f) * kSpots; const int i = (int)at; const float* v = table.data() + mode * (kSpots + 1) + i; return v[0] + (v[1] - v[0]) * (at - i);
    }
    void drum(float f, float gain, float t60, float damp, float hard, float at, float pan, float bend, float bendMs, float tilt) { // a skin over a deep shell, struck between a fifth and two fifths of the way from its middle by a stick that is `hard`
        const float spot = dice.from(.22, .42); Tone t[44];
        for (int i = 0; i < 44; ++i) {
            const float zero = kSkin[i].zero; const bool high = i > 0; const float r = std::pow(zero / kSkin[0].zero, high ? .93f : 1.f) * (1 + (high ? (float)dice.normal(0, .012) : 0.f)), tone = f * r;
            t[i] = {tone, gain * std::fabs(swing(i, spot)) * (kSkin[i].lines ? 1.4f : 1.f) * std::pow(r, tilt) / (1 + (tone / hard) * (tone / hard)), std::max(.03f, t60 * std::pow(r, -damp) * (high && !kSkin[i].lines ? .6f : 1.f)), 0};
        }
        s.bank(at, pan, bend, bendMs, t, 44);
    }
    struct Player { float tune, gain, at, pan; };
    template <class Row, size_t N> float gather(Player* out, int n, const Row (&row)[N], float lowest, float highest) { // n players: those of the row first, then others like them. Returns what keeps them together as loud as the row
        float was = 0, now = 0; for (const auto& d : row) was += d.gain * d.gain; const float closer = std::min(1.f, std::sqrt((n - 1) / 3.f)); // one alone stands in the middle
        for (int i = 0; i < n; ++i) { if (i < (int)N) out[i] = {row[i].tune, row[i].gain, row[i].at, row[i].pan * closer}; else { const float tune = lowest * std::pow(highest / lowest, more.from(0, 1)); out[i] = {tune, .9f * std::pow(tune, -.75f), more.from(.002, .02), more.from(-1, 1)}; } now += out[i].gain * out[i].gain; }
        return std::sqrt(was / now);
    }
    void sinkingBoom(float f0, float f1, float tau1, float f2, float sink, float sinkT, float rise, float hold, float fast, float slow, float down, float level, float drive) { s.boom(f0, f1, tau1, f2 * std::exp2(-sink / 12), sinkT, 1, rise, hold, fast, slow, down, db(level), drive, true); } // no low note stands still: it goes on sinking by a few semitones
    void octaveSub(float sub, float sub2, float subT, float subHold, float drive) { // under a tonal hit, in tune with it
        float low = hz; while (low >= 54) low /= 2; // the sub: an octave of the note that is low enough to be felt and high enough to be heard. Where it gets too low it hands over to the octave above, at the same strength
        const float share = std::sin(1.570796f * std::clamp(std::log(low / 27) / std::log(37 / 27.f), 0.f, 1.f)), part[2] = {share, std::sqrt(std::max(0.f, 1 - share * share))};
        for (int i = 0; i < 2; ++i) {
            const float f = low * (i + 1), even = std::pow(f / 36.7f, -.6f); if (part[i] <= .02f) continue;
            s.boom(2 * f, f, .012f, f, .5f, 1, .004f, subHold, .6f * subT, subT, .3f, part[i] * db(sub) * even, drive, false, -.0031416f * f * i); s.boom(4 * f, 2 * f, .01f, 2 * f, .5f, 1, .004f, .7f * subHold, .5f * subT, .8f * subT, .3f, part[i] * db(sub + sub2) * even, drive, false, -.025133f * f); // half a ms and two ms late, so that it meets the bell's own hum in step
        }
    }
    void hall(float cutHz, int n = 22, float bright = 9000, float dark = 2200) { // the first echoes
        s.echoCut(cutHz); const float level = db(h.stage);
        for (int i = 0; i < n; ++i) {
            const float x = (i + dice.from(.1, .9)) / n, ms = h.first * std::pow(h.last / h.first, x), loud = dice.from(.7, 1.25), sign = dice.random() < .8 ? 1.f : -1.f, side = stand((i & 1 ? 1.f : -1.f) * dice.from(.35, 1)), g = level * sign * loud * std::exp(-(ms - h.first) / h.echoT), an = (side + 1) * .785398f;
            s.echo(ms, g * std::cos(an), g * std::sin(an), bright * std::pow(dark / bright, x));
        }
    }
    void tail(float wallFast, float longer = 1, float ownLonger = 1) { s.wall(h.wall, h.wallTilt, h.wallHigh, h.wallDrop, h.wallDropTilt, h.wallT * longer, h.wallTTilt, wallFast); s.tailOf(h.own, h.ownTilt, h.ownColour, h.ownDrop, h.ownT * ownLonger, h.ownTTilt, .5f); }

    // ---- Taiko Ensemble
    void taiko(TaikoHit t) {
        static constexpr float at[18] = {0, .0035f, .0012f, .006f, .0045f, .0095f, .013f, .0075f, .017f, .021f, .011f, .0165f, .0145f, .0185f, .0055f, .0145f, .0025f, .0195f}, pan[18] = {-.2f, .25f, .35f, -.6f, .62f, -.35f, .82f, -.85f, .1f, -.95f, .45f, -.5f, .95f, -.75f, .7f, -.05f, -.3f, .55f}, giants[4] = {-1, 1, 0, -.5f};
        t.turn(q); t.soften(soft); melting(hz * h.thumpHz * 1.15f); front(hz);
        const int all = t.lead + t.row + t.little, n = players(16); const float loud[3] = {1, .5f * db(t.rowLevel), .5f * db(t.smallLevel)}; float even = 1, closer = 1;
        if (n != all) { // fewer or more of them, in the same proportions and together as loud. A few stand closer to the middle, and one drummer plays the big drum there alone
            const float was = t.lead * loud[0] * loud[0] + t.row * loud[1] * loud[1] + t.little * loud[2] * loud[2]; const int lead = std::max(1, (int)std::lround(t.lead * n / (float)all)), little = std::min(n - lead, (int)std::lround(t.little * n / (float)all));
            t.lead = lead; t.little = little; t.row = n - lead - little; even = std::sqrt(was / (t.lead * loud[0] * loud[0] + t.row * loud[1] * loud[1] + t.little * loud[2] * loud[2])); closer = std::min(1.f, std::sqrt((n - 1) / 8.f));
        }
        for (int i = 0; i < n; ++i) {
            const int kind = i < t.lead ? 0 : i < t.lead + t.row ? 1 : 2; const float own = std::clamp((float)dice.normal(0, 1), -2.f, 2.f), late = std::max(0.f, at[i] * t.late + wob(.004f) * (i > 0)), less = (kind == 0 ? .9f : kind == 1 ? .75f : .6f) * even, x = stand(pan[i] * closer);
            const float tune = (kind == 0 ? 1 + giants[i % 4] * 1.2f * t.detune * closer : (kind == 1 ? t.rowTune : t.smallTune) * (1 + t.detune * own)) * (1 + wob(.012f)), gain = even * loud[kind] * dice.from(.85, 1.15) * db(wob(2));
            drum(hz * tune, gain, kind == 0 ? t.leadT : t.rowT * (kind == 1 ? 1.f : .6f), t.damp, t.hard * (kind == 0 ? .6f : kind == 1 ? 1.f : 1.8f), late, x, t.bend, kind == 0 ? 55.f : kind == 1 ? 40.f : 25.f, t.tilt);
            { const float a = dice.from(260, 420), b = dice.from(200, 280), ms = t.skinMs * dice.from(.8, 1.2); s.stroke(late, h.size * a, h.size * b, 40, .55f, .5f, ms, db(t.skin) * less, x * .8f, .15f * stand(1)); }
            { const float a = dice.from(700, 1300), ms = dice.from(80, 120); s.stroke(late, h.size * a, h.size * 520, 25, .6f, .2f, ms, db(t.slap) * less, x, .1f * stand(1)); }
            { const float a = dice.from(2400, 4000), ms = dice.from(18, 30); s.stroke(late, h.size * a, h.size * 2400, 9, .8f, 0, ms, db(t.stick) * less, x, 0); }
        }
        sinkingBoom(hz * 1.9f, hz * 1.02f, .022f, hz * .95f, 5, .8f, t.rise, .06f, t.boomFast, t.boomT, .28f, t.boom, .3f * std::max(0.f, q.drive));
        hall(150, 24, 7000, 1500); tail(.4f); desk.low = 24;
    }

    // ---- Trailer Slam
    void slam(SlamHit p) {
        static constexpr struct { float tune, gain, at, pan; } kDrums[7] = {{1.15f, .8f, 0, 0}, {1.5f, .6f, .004f, -.5f}, {1.9f, .55f, .007f, .55f}, {2.6f, .4f, .012f, -.8f}, {3.1f, .36f, .015f, .85f}, {4.2f, .3f, .009f, .3f}, {5, .26f, .018f, -.3f}};
        p.turn(q); p.soften(soft); melting(hz * 1.12f); sinkingBoom(hz * 3.2f, hz * 1.12f, .02f, hz * .8f, 4, .8f, p.rise, p.hold, p.boomFast, p.boomT, .3f, p.boom, p.drive); front(hz * 1.04f);
        const int n = players(16); Player wall[16]; const float even = gather(wall, n, kDrums, 1.3f, 5);
        for (int i = 0; i < n; ++i) {
            const Player& d = wall[i]; const float at = std::max(0.f, d.at * p.late + wob(.004f) * (i > 0)), x = stand(d.pan), g = even * d.gain * db(p.drums + wob(2)) * 1.19f, root = std::sqrt(g / even) * even; drum(hz * std::pow(d.tune, p.span) * (1 + wob(.012f)), g, p.drumT, p.damp, 1700 * h.size * std::exp2(q.tone), at, x, .1f, 40, .5f);
            { const float a = dice.from(500, 1000), ms = dice.from(150, 240) * p.bodyLen; s.stroke(at, h.size * a, h.size * 340, 25, .55f, .2f, ms, db(p.body) * root, x, .3f * stand(1)); }
            { const float a = dice.from(3000, 5200), ms = dice.from(22, 34); s.stroke(at, h.size * a, h.size * 2600, 10, .7f, 0, ms, db(p.snap) * root, x, .2f * stand(1)); }
        }
        for (int side = 1; side <= 2; ++side) { // a steel door on either side: a bent plate, its modes nowhere near a chord
            Dice own((uint32_t)(h.seed * 10 + side)); Tone t[52]; float f = p.doorHz * own.from(.92, 1.08);
            for (auto& m : t) { f *= 1 + (float)std::fabs(own.normal(.075, .035)); const float loud = own.from(.3, 1.2), longer = own.from(.6, 1.3), turn = own.from(0, .3); m = {f, db(p.door) * loud * std::pow(f / 400, -.25f), std::max(.12f, p.doorT * std::pow(f / (p.doorHz * 300 / 143), -.62f) * longer), turn}; }
            s.bank(.002f + .005f * side, stand(side == 1 ? -.75f : .75f), .012f, 60, t, 52, 130, -1, p.doorMs, .12f);
        }
        s.stroke(0, 5200 * h.size, 3800 * h.size, 30, .6f, 0, 70, db(p.burst), 0, .8f * stand(1)); s.stroke(0, p.roarHz * h.size / k.body.size * 1.6f, p.roarHz * h.size / k.body.size * .7f, 260, .5f, 2, p.roarMs, db(p.roar), 0, .8f * stand(1));
        hall(170, 22, 9000, 1800); tail(.6f); desk.low = 22;
    }

    // ---- Tam-Tam
    void gong(GongHit p) {
        static constexpr struct { float hz, level, dip, swell, fall, ring, down; } kBands[9] = {{127, -24, 3, .06f, 10, 30, 10}, {255, -11, 6, .1f, 9, 28, 10}, {620, -10, 8, .17f, 10, 22, 9}, {1018, -6.5f, 8, .2f, 10, 17, 8}, {2036, 0, 12, .2f, 7, 10.5f, 7}, {2880, -8, 17, .18f, 7, 9, 7}, {4073, -18, 29, .22f, 7, 7.6f, 7}, {6500, -28, 30, .22f, 5.5f, 6, 7}, {16000, -46, 30, .2f, 2.5f, 3, 7}}; // after a big orchestral one: strongest between 1 and 3 kHz, where it takes half a second to come up
        p.turn(q); p.soften(soft); p.plate *= std::exp2(at / 16); const int n = players(16); p.bloom *= 1 + .15f * std::log2((float)n) * std::exp2(-q.tight); const float even = 1 / std::sqrt((float)n), thump = 50 * hz / 88; melting(thump * h.thumpHz * 1.15f); Rng own; own.s = luck.s ^ 0x55u; front(thump); float when[16] = {};
        for (int g_ = 0; g_ < n; ++g_) { // every plate's lowest notes, one by one and in pairs that beat; above them there are too many to tell apart. More of them hang around the first, each a little larger or smaller
            Dice& own_ = g_ ? more : dice; const float other = g_ ? more.from(.7, 1.45) : 1.f, at_ = g_ ? std::max(0.f, .045f * std::exp2(.5f * q.size - 2 * q.tight) * (float)more.random() + wob(.004f)) : 0.f, x = g_ ? more.from(-1, 1) : 0.f; const int most = std::min(120, 800 / n); when[g_] = at_;
            Tone half[2][64]; int count[2] = {}, i = 0; const float u = hz / 88 * .8f * other; float f = hz * .72f * other;
            while (f < 640 * u && i < most) { f += 30 * u * (float)std::fabs(own_.normal(1, .5)); const float up = std::log2(f / (260 * u)), g = even * db(p.low - p.lowSlope * std::fabs(up) + (float)own_.normal(0, p.rough)), t = p.lowT * std::pow(f / (150 * u), -.3f) * own_.from(.7, 1.3), apart = f * own_.from(.004, .012), turn = own_.from(0, 6.28), g2 = g * own_.from(.5, 1), t2 = t * own_.from(.8, 1.1), turn2 = own_.from(0, 6.28);
                for (const Tone& m : {Tone{f, g, t, turn}, Tone{f + apart, g2, t2, turn2}}) { const int side = (i++ & 2) >> 1; half[side][count[side]++] = m; } }
            for (int side = 0; side < 2; ++side) s.bank(at_, stand(g_ ? x : side ? .6f : -.6f), .004f, 500, half[side], count[side], 110);
            s.stroke(at_, h.size * other * 260, h.size * other * 170, 40, .6f, 2.5f, 260, even * db(h.thump), stand(x), .2f * stand(1)); s.stroke(at_, h.size * other * 900, h.size * other * 500, 30, .6f, 1.2f, 90, even * db(h.thump - 8.5f), stand(x), .2f * stand(1));
        }
        sinkingBoom(hz * .95f, hz * .56f, .03f, hz * .5f, 4, .8f, p.rise, .05f, p.boomFast, p.boomT, .3f, p.boom, 0);
        for (int air = 0; air < 2; ++air) { // first the metal, restless and soon gone; then the air, which blooms and has no note in it
            BronzeKind b{}; b.name = k.name; b.gap = 6.4f; b.uneven = p.uneven; b.waver = 6; b.settled = air ? 6.f : 2.f; b.calm = air ? 1.f : .5f; b.decay = b.splash = b.swell = 1; b.stickHz = 3000; b.stickMs = 1; b.top = 18000; b.grain = air ? p.grain : 0; b.bands = 9;
            for (int i = 0; i < 9; ++i) { const auto& z = kBands[i]; const float level = z.level + p.high * std::max(0.f, std::log2(z.hz / 2036)) / 2 + p.weight * std::max(0.f, std::log2(1018 / z.hz)) / 2, less = std::pow(z.hz / 1000, -.15f);
                b.band[i] = air ? BronzeBand{z.hz * p.plate, level, z.dip * p.dip, z.swell * p.bloom, z.fall * p.airT, std::pow(z.ring, .85f) * p.airT, z.down, 1} : BronzeBand{z.hz * p.plate, level, .6f * z.dip * p.dip, z.swell * p.bloom, p.metalT * less, 1.6f * p.metalT * less, 14, .3f}; }
            s.bronze(b, db(p.wash + (air ? 0 : p.metal)), own, stand(1));
        }
        if (n > 1) s.crowd(when, n);
        hall(200); tail(.6f); desk.low = 24;
    }

    // ---- Sub Drop
    void drop(DropHit p) {
        static constexpr struct { float times, detune, level, pan; } kSaws[6] = {{1, .006f, .5f, -.8f}, {1, -.006f, .5f, .8f}, {2, .009f, .3f, .9f}, {2, -.008f, .3f, -.9f}, {3, .004f, .16f, -.5f}, {3, -.005f, .16f, .5f}};
        static constexpr struct { float tune, gain, at, pan; } kDrums[4] = {{1.6f, .7f, 0, 0}, {2.3f, .5f, .004f, -.6f}, {2.7f, .5f, .008f, .6f}, {3.6f, .4f, .012f, .2f}};
        p.turn(q); p.soften(soft); melting(hz * p.top); s.boom(hz * p.start, hz * p.top, .03f, hz * .78f, p.fallT, p.curve, .0015f, p.hold, .75f * p.ring, p.ring, .3f, db(k.weight(q)), p.drive, true); front(1.25f * hz);
        const int n = players(16); Player row[16]; const float even = gather(row, n, kDrums, 1.5f, 4);
        for (int i = 0; i < n; ++i) {
            const Player& d = row[i]; const float at = std::max(0.f, d.at * std::exp2(.5f * q.size - 2 * q.tight) + wob(.004f) * (i > 0)), x = stand(d.pan), g = even * d.gain * db(p.drums + wob(2)) * 1.41f, root = std::sqrt(g / even) * even; drum(hz * d.tune * (1 + wob(.012f)), g, p.drumT, 1.1f, 1500 * h.size * std::exp2(q.tone), at, x, .12f, 40, .5f);
            { const float a = dice.from(500, 1000); s.stroke(at, h.size * a, h.size * 340, 25, .55f, .2f, 180, db(p.body) * root, x, .3f * stand(1)); }
            { const float a = dice.from(3000, 5000); s.stroke(at, h.size * a, h.size * 2600, 10, .7f, 0, 26, db(p.snap) * root, x, .2f * stand(1)); }
        }
        s.stroke(0, p.airHz * h.size / k.body.size, 160, 900, .9f, 6, p.airMs, db(p.air), 0, .9f * stand(1)); hall(170); tail(.6f); desk.low = 20;
        for (const auto& w : kSaws) s.saw(w.times, w.detune, w.level * db(p.growl + 6), p.growlCut, p.growlEnd, p.growlT, .8f, .004f, p.growlRing, stand(w.pan), p.growlDrive);
        s.sawHaze(.7f, p.growlHz);
    }

    // ---- Bell and Sub: one bell for the whole range. Its size follows the note, so the four pads join without a seam
    void bell(BellHit p) {
        static constexpr struct { float times, level, ring; } kPartials[18] = {{.5f, .7f, 1.6f}, {1, .8f, 1.1f}, {1.19f, .95f, 1.05f}, {1.5f, .5f, .7f}, {2, 1.25f, .95f}, {2.52f, .6f, .62f}, {2.66f, .62f, .6f}, {3.01f, 1, .62f}, {4.16f, .95f, .46f}, {5.42f, .8f, .34f}, {6.8f, .65f, .26f}, {8.22f, .5f, .2f}, {9.7f, .38f, .16f}, {11.3f, .3f, .13f}, {13, .24f, .11f}, {14.8f, .19f, .095f}, {16.7f, .15f, .08f}, {18.7f, .12f, .07f}};
        p.turn(q); p.soften(soft); constexpr float kRoot = 146.8324f; const float x = std::log2(hz / kRoot); auto grown = [x](float a) { return std::exp2(a * x); }; // x: octaves over the root pad
        struct Ringer { float cents, gain, at, pan, times; } bells[16] = {{0, 1, 0, 0, 1}, {-p.cents, .72f, .004f, -.8f, 1}, {p.cents, .72f, .007f, .8f, 1}, {-.6f * p.cents, db(p.octave), .002f, .5f, 2}, {.6f * p.cents, db(p.octave), .009f, -.5f, 2}};
        const int count = players(16); float even = 0, was = 0; for (int i = 0; i < std::max(5, count); ++i) { if (i >= 5) bells[i] = {p.cents * more.from(-1.8, 1.8), i % 3 ? .6f : .7f * db(p.octave), more.from(.001, .014), more.from(-1, 1), i % 3 ? 1.f : 2.f}; const float e = bells[i].gain * bells[i].gain; if (i < 5) was += e; if (i < count) even += e; } even = std::sqrt(was / even); // more of them, or fewer: together as loud
        h.size *= grown(.2f); h.land += std::max(0.f, .5f * (1 - x)); const float thump = 55 * grown(.3f) * std::exp2(-.3f * q.size); melting(thump * h.thumpHz * 1.15f, 80, .5f); front(thump); // the thump stays a thump: it has no note
        const float ring = p.ring * grown(-.5f), speaks = std::max(0.f, 1.2f * (1 - .8f * x)) * std::exp2(1.5f * q.size - q.impact); // big ones speak later and ring longer
        for (int i_ = 0; i_ < count; ++i_) { const Ringer& b = bells[i_]; const float at_ = std::max(0.f, b.at * std::exp2(.5f * q.size - 2 * q.tight) + wob(.004f) * (i_ > 0));
            const float f = hz * b.times + kRoot * b.times * (std::exp2(b.cents / 1200) - 1) * grown(.3f), gain = even * b.gain * (b.times > 1 ? grown(-.25f) : 1.f) * db(wob(1.5f)); Tone t[54]; int n = 0; // they beat in Hz, a little faster the smaller the bell: every semitone swells alike
            for (const auto& q_ : kPartials) {
                const float a = q_.level * (q_.times < .9f ? grown(-.3f) * std::exp2(.6f * q.size) : q_.times > 1.9f && q_.times < 2.1f ? grown(.1f) : 1.f) // a big bell hums, a small one sings
                    * std::sqrt((1 + std::pow(kRoot * q_.times * b.times / 5200, 4.f)) / (1 + std::pow(f * q_.times / 5200, 4.f))); // the hammer stays the same: what it shakes ends at the same height
                for (int i = 0; i < (i_ < 5 ? 3 : 2); ++i) {
                    const float apart = (i - 1) * dice.from(.0004, .0011) * p.beat * grown(-.7f), m = f * q_.times * (1 + apart), t60 = ring * q_.ring * (b.times > 1 ? .7f : 1.f) * dice.from(.85, 1.1), turn = i ? dice.from(0, 6.28) : 0.f; const double later = (double)m * at_;
                    if (m < 20000) t[n++] = {m, db(p.bell + p.bright * std::log2(q_.times)) * gain * a * (i == 0 ? 1.f : i == 1 ? .7f : .55f), t60, turn + (float)(6.2832 * (later - std::floor(later)))}; // the later copies begin in step with the first: no semitone may lose its note between them
                }
            }
            s.bank(at_, stand(b.pan), 0, 50, t, n, 120, speaks); const float a = dice.from(2400, 3600); s.stroke(at_, h.size * grown(.05f) * a, h.size * grown(.05f) * 2200, 12, .8f, .1f, 45, db(p.clank) * gain, stand(b.pan), .2f * stand(1));
        }
        octaveSub(p.sub, p.sub2, p.subT * grown(-.12f), p.subHold, p.drive);
        drum(73.4f * grown(.3f), db(p.drum), .9f * grown(-.35f), 1.2f, 900, 0, 0, .06f, 40, .35f); s.stroke(0, 420 * h.size, 260 * h.size, 30, .6f, 1, 170, db(p.knock), 0, .3f * stand(1));
        hall(170); tail(.5f, grown(-.2f), grown(-.25f)); desk.low = 20;
    }

    // ---- Timpani: one recipe for the whole range, like the bell's. A lower note is a wider kettle
    void kettle(KettleHit p) {
        static constexpr struct { float times, level, ring; int lines; } kModes[11] = {{1, 1, 1, 1}, {1.504f, .95f, 1.15f, 2}, {1.98f, .72f, 1.05f, 3}, {2.44f, .5f, .8f, 4}, {2.89f, .34f, .6f, 5}, {3.34f, .22f, .44f, 6}, {3.78f, .15f, .33f, 7}, {4.21f, .11f, .26f, 8}, {4.65f, .08f, .2f, 9}, {5.09f, .06f, .16f, 10}, {5.52f, .05f, .13f, 11}}; // the modes that ring: each with one still line more
        static constexpr float kDead[5][2] = {{.85f, 1}, {1.73f, .5f}, {2.36f, .35f}, {2.77f, .3f}, {3.3f, .2f}}; // and those that push the air in the kettle, which soon eats them
        p.turn(q); p.soften(soft); constexpr float kRoot = 73.4162f; const float x = std::log2(hz / kRoot); auto grown = [x](float a) { return std::exp2(a * x); };
        h.size *= grown(.25f); h.land += std::max(0.f, .5f * (1 - x)); const float thump = 58 * grown(.3f) * std::exp2(-.3f * q.size); melting(thump * h.thumpHz * 1.15f, 80, .5f); front(thump);
        const int n = players(16); const float each = 1 / std::sqrt((float)n), ring = p.ring * grown(-.4f), speaks = std::max(0.f, 1.5f * (1 - .6f * x)) * std::exp2(1.5f * q.size - q.impact);
        for (int i = 0; i < n; ++i) {
            const float side = n == 1 ? 0.f : i ? (i & 1 ? -1.f : 1.f) * (i < 3 ? .7f : more.from(.2, 1)) : 0.f, at_ = i ? std::max(0.f, (.004f + .012f * (float)more.random()) * std::exp2(.5f * q.size - 2 * q.tight) + wob(.004f)) : 0.f, cents = i ? (i & 1 ? 1.f : -1.f) * p.cents * more.from(.6, 1.2) : 0.f, gain = each * (i ? .8f : 1.f) * db(wob(1.5f)), pan = stand(side), spot = std::clamp(p.spot + more.from(-.05, .05), .3f, .95f);
            const float f = hz + kRoot * (std::exp2(cents / 1200) - 1) * grown(.4f); Tone t[24], dead[8]; int m = 0, d = 0;
            for (const auto& z : kModes) { const float hit = std::pow(spot, .35f * (z.lines - 1)), high = std::log2(z.times), tone = f * z.times; const double later = (double)tone * at_; const float turn = (float)(6.2832 * (later - std::floor(later)));
                const float a = db(p.skin + p.bright * high) * gain * z.level * hit * std::sqrt((1 + std::pow(kRoot * z.times / 1400, 4.f)) / (1 + std::pow(tone / 1400, 4.f))), t60 = ring * std::pow(z.ring, p.dull) * more.from(.92, 1.08);
                t[m++] = {tone, a, t60, turn}; if (z.lines < 5) t[m++] = {tone * (1 + .0012f * grown(-.6f) * more.from(.6, 1.2)), .45f * a, .9f * t60, turn}; } // a skin is never tuned quite evenly: two of each low mode, which beat slowly
            for (const auto& z : kDead) dead[d++] = {f * z[0], db(p.dead) * gain * z[1], .34f * grown(-.3f), 0};
            s.bank(at_, pan, .004f, 90, t, m, 110, speaks); s.bank(at_, pan, .03f, 40, dead, d, 110);
            { const float a = dice.from(1500, 2300); s.stroke(at_, h.size * a, h.size * 1100, 14, .6f, .3f, 40, db(p.felt) * gain, pan, .2f * stand(1)); } s.stroke(at_, h.size * 520, h.size * 300, 40, .55f, 1, 150, db(p.flap) * gain, pan, .3f * stand(1));
        }
        octaveSub(p.sub, p.sub2, p.subT * grown(-.12f), p.subHold, p.drive); hall(170); tail(.5f, grown(-.2f), grown(-.25f)); desk.low = 20;
    }

    // ---- Stick and Rim Clacks, Log and Wood Slams
    void wood(WoodHit p) {
        static constexpr float kBar[7] = {1, 1.47f, 2.09f, 2.76f, 3.9f, 5.4f, 8.93f}; // a beam that is thick and struck off its middle: its bending modes, and between them those of its width
        p.turn(q); p.soften(soft); melting(hz * h.thumpHz * 1.15f); front(hz);
        const int n = players(16); const float each = 1 / std::sqrt((float)n);
        for (int i = 0; i < n; ++i) {
            const float at_ = i ? std::max(0.f, p.late * .001f * (float)std::pow(more.random(), 1.4) + wob(.004f)) : 0.f, pan = n == 1 ? 0.f : stand(i ? more.from(-1, 1) : 0.f), gain = each * dice.from(.8, 1.2) * db(wob(2)), f = hz * p.woodHz * std::exp2(p.span * (n == 1 ? 0.f : (float)i / (n - 1) - .5f)) * (1 + wob(.015f)); Tone t[14]; int m = 0;
            for (float z : kBar) for (int two = 0; two < 2; ++two) { const float tone = f * z * (1 + (float)dice.normal(0, .035)), t60 = std::max(.018f, p.woodT * std::pow(z, -p.dull) * dice.from(.7, 1.3)); t[m++] = {tone, db(p.wood) * gain * dice.from(.5, 1.1) * std::pow(z, -.35f), t60, dice.from(0, 6.28)}; }
            s.bank(at_, pan, .02f, 12, t, m, 130, -1, 18, .22f);
            { const float a = dice.from(1.6, 2.6), b = dice.from(.8, 1.2); s.stroke(at_, f * a, f * b, 14, .7f, .1f, p.knockMs * dice.from(.8, 1.25), db(p.knock) * gain, pan, .2f * stand(1)); }
            { const float a = dice.from(3000, 5200); s.stroke(at_, h.size * a, h.size * 2400, 7, .8f, 0, p.clickMs * dice.from(.8, 1.25), db(p.click) * gain, pan, .1f * stand(1)); }
        }
        if (p.falls > -40) for (int i = 0; i < 4; ++i) {
            const int fall = i / 2; const float at_ = .001f * p.fallsMs * (fall ? 1.62f : 1.f) * (1 + wob(.12f)) + (i & 1 ? .001f * more.from(6, 20) : 0.f), pan = stand(more.from(-.8, .8)), gain = db(p.falls - 6 * fall + wob(2)) * .7f, f = hz * p.woodHz * std::exp2(p.span * more.from(-.4, .5)); Tone t[7]; int m = 0;
            for (float z : kBar) t[m++] = {f * z * (1 + (float)more.normal(0, .035)), db(p.wood) * gain * more.from(.5, 1.1) * std::pow(z, -.5f), std::max(.018f, .8f * p.woodT * std::pow(z, -p.dull)), more.from(0, 6.28)};
            s.bank(at_, pan, .02f, 12, t, m, 130, -1, 18, .22f); s.stroke(at_, f * more.from(1.4, 2.2), f, 14, .7f, .1f, .8f * p.knockMs, db(p.knock) * gain, pan, .2f * stand(1));
        }
        if (p.chips > -40) for (int i = 0; i < 14; ++i) { const float x = (i + more.from(0, 1)) / 14, at_ = .012f + .001f * p.chipsMs * x * x + wob(.006f); s.stroke(std::max(.004f, at_), h.size * more.from(1200, 5200), h.size * more.from(900, 3000), 6, 1.4f, .1f, more.from(10, 34), db(p.chips - 11 * x + more.from(-4, 3)), stand(more.from(-1, 1)), 0); }
        if (p.boom > -40) sinkingBoom(hz * 1.9f, hz * 1.02f, .02f, hz * .95f, 5, .7f, p.rise, .04f, p.boomFast, p.boomT, .28f, p.boom, .3f * std::max(0.f, q.drive));
        hall(150, 24, 7500, 1600); tail(.35f); desk.low = 24;
    }

    // ---- Anvil and Struck Steel, Heavy Door and Container
    void steel(SteelHit p) {
        p.turn(q); p.soften(soft); melting(hz * h.thumpHz * 1.15f); front(hz);
        const int n = players(8), modes = std::min(p.modes, 640 / std::max(1, n)); const float each = 1 / std::sqrt((float)n * modes / 24);
        const auto piece = [&](float at_, float pan, float gain, float f, int many, float lasts, Dice& d) { // its notes lie closer together the higher they are, as a plate's do, and no two pieces share one
            Tone t[64]; int m = 0; for (int i = 0; i < many; ++i) { const float x = (i + (float)d.from(.05, .95)) / many, z = std::exp2(p.wide * std::pow(x, .75f)), tone = f * z; if (tone > 17000) break; t[m++] = {tone, db(p.steel + p.tilt * std::log2(z)) * gain * d.from(.45, 1.1), std::max(.03f, lasts * std::pow(z, -p.dull) * d.from(.6, 1.35)), d.from(0, 6.28)}; }
            s.bank(at_, pan, .004f, 20, t, m, 130, -1, p.melts, p.melted); };
        for (int i = 0; i < n; ++i) {
            const float at_ = i ? std::max(0.f, p.late * .001f * (float)std::pow(more.random(), 1.4) + wob(.004f)) : 0.f, pan = n == 1 ? 0.f : stand(i ? more.from(-1, 1) : -.15f), gain = each * (i ? dice.from(.6, 1) : 1.f) * db(wob(1.5f)), f = hz * p.steelHz * std::exp2(p.span * (n == 1 ? 0.f : (float)i / (n - 1) - .5f)) * (1 + wob(.012f));
            piece(at_, pan, gain, f, std::min(64, modes), p.steelT, dice); const float a = dice.from(1.2, 1.7), b = dice.from(.8, 1.2), c = 1 / std::sqrt((float)n);
            s.stroke(at_, h.size * 5200 * a, h.size * 3000 * b, 8, .6f, .05f, p.clankMs * b, db(p.clank) * c, pan, .3f * stand(1)); s.stroke(at_, hz * p.boxHz * a, hz * p.boxHz * b, 40, .7f, .6f, p.boxMs * b, db(p.box) * c, .6f * pan, .3f * stand(1)); s.stroke(at_, hz * p.boxHz * 2.7f * b, hz * p.boxHz * 2.2f * b, 40, .7f, .4f, .6f * p.boxMs * b, db(p.box - 4) * c, pan, .4f * stand(1));
        }
        if (p.falls > -40) for (int i = 0; i < 2; ++i) { const float at_ = .001f * p.fallsMs * (i ? 1.58f : 1.f) * (1 + wob(.1f)), pan = stand(i ? -.45f : .5f), gain = db(p.falls - 6 * i + wob(2));
            piece(at_, pan, gain * each * 1.4f, hz * p.steelHz * more.from(1.1, 1.6), 24, .6f * p.steelT, more); s.stroke(at_, h.size * 4200, h.size * 2600, 8, .6f, .1f, p.clankMs, db(p.clank) * gain, pan, .2f * stand(1)); s.stroke(at_, hz * p.boxHz * 1.3f, hz * p.boxHz, 30, .7f, .5f, .7f * p.boxMs, db(p.box) * gain, .6f * pan, .3f * stand(1)); }
        if (p.rattle > -40) for (int i = 0; i < 16; ++i) { const float x = (i + more.from(0, 1)) / 16, at_ = .02f + .001f * p.rattleMs * std::pow(x, 1.4f) + wob(.006f); s.stroke(std::max(.004f, at_), h.size * more.from(2200, 6500), h.size * more.from(1800, 4000), 6, 1.6f, .1f, more.from(12, 40), db(p.rattle - 13 * x + more.from(-4, 3)), stand(more.from(-1, 1)), 0); }
        if (p.boom > -40) sinkingBoom(hz * 1.9f, hz * 1.02f, .02f, hz * .95f, 5, .7f, p.rise, .04f, p.boomFast, p.boomT, .28f, p.boom, .3f * std::max(0.f, q.drive));
        hall(160, 24, 7500, 1700); tail(.4f); desk.low = 24;
    }

    // ---- Cymbal Crash and Swell
    void cymbal(CymbalHit p) {
        p.turn(q); p.soften(soft); const float up = std::exp2(at / 12), at_ = p.swell * q.slower(); melting(hz * h.thumpHz * 1.15f); if (p.swell <= 0) front(hz);
        const auto one = [&](float kind, float plate, float lasts, float level) { BronzeKind b = kBronzes[(int)kind]; b.name = k.name; b.rise = p.swell > 0 ? -at_ : 0; b.end = 0; if (p.swell > 0) b.stick = 0; b.melt = b.melt > 0 ? b.melt : .5f; const float high = -7 * soft + 3 * q.tone;
            for (int i = 0; i < b.bands; ++i) { auto& z = b.band[i]; const float o = std::log2(z.hz / 1000); z.hz *= plate * up; z.fall *= lasts; z.ring *= lasts; if (o > 0) z.level += high * .5f * o; } s.bronze(b, db(level), own_, stand(1)); };
        own_.s = luck.s ^ 0x55u; one(p.first, p.plate, p.lasts, p.level); one(p.second, p.plate2, p.lasts2, p.level2);
        if (p.splash > -40) { const float a = std::max(0.f, at_); s.stroke(a, h.size * 1500, h.size * 850, 60, .5f, 1, 260, db(p.splash), 0, .6f * stand(1)); s.stroke(a, h.size * 3200, h.size * 1900, 40, .5f, .5f, 180, db(p.splash - 3), 0, .8f * stand(1)); }
        if (p.boom > -40) sinkingBoom(hz * 1.5f, hz * 1.02f, .03f, hz * .95f, 4, .8f, p.rise, .05f, p.boomFast, p.boomT, .3f, p.boom, 0);
        hall(220); tail(.6f); desk.low = 24;
    }

    // ---- Low Piano String Slam, Snapped String Ensemble, Tubular Bell, Bowed Metal: one recipe over their whole range, like the bell's
    void strings(NoteHit p) {
        static constexpr struct { float times, level, ring; } kTube[9] = {{.224f, .1f, .8f}, {.617f, .3f, 1}, {1.21f, .55f, 1}, {2, 1, 1}, {2.99f, .85f, .85f}, {4.17f, .6f, .62f}, {5.54f, .4f, .42f}, {7.08f, .26f, .28f}, {8.8f, .16f, .2f}}, // a hung tube: the ear hears the note an octave under its fourth mode, which itself is not there
            kBow[9] = {{1, 1, 1}, {2, .3f, .9f}, {3, .3f, .75f}, {4, .5f, .85f}, {5, .16f, .6f}, {6, .13f, .5f}, {7, .08f, .42f}, {8, .1f, .45f}, {10, .05f, .35f}}; // a bow makes every partial a whole number of times the first
        p.turn(q); p.soften(soft); const float root = k.body.hz, x = std::log2(hz / root); auto grown = [x](float a) { return std::exp2(a * x); };
        h.size *= grown(.2f); if (p.speak < 20) h.land += std::max(0.f, .4f * (1 - x)); const float thump = 58 * grown(.25f) * std::exp2(-.3f * q.size); melting(thump * h.thumpHz * 1.15f, 80, .5f); front(thump);
        const int n = players(12); const float each = 1 / std::sqrt((float)n), ring = p.ring * grown(-.45f), speaks = p.speak * grown(-.25f);
        for (int i = 0; i < n; ++i) {
            const float side = n == 1 ? 0.f : i ? (i & 1 ? -1.f : 1.f) * (i < 3 ? .6f : (float)more.from(.2, 1)) : 0.f, at_ = i ? std::max(0.f, p.late * .001f * (float)more.from(.2, 1) + wob(.003f)) : 0.f, cents = i ? (i & 1 ? 1.f : -1.f) * p.cents * more.from(.5, 1.2) : 0.f, gain = each * (i ? .85f : 1.f) * db(wob(1.5f)), pan = stand(side);
            const float f = hz + root * (std::exp2(cents / 1200) - 1) * grown(.4f), spot = std::clamp(p.spot * (float)more.from(.85, 1.15), .02f, .5f), lines = p.beat * grown(p.set ? -.6f : .5f); Tone t[96]; int m = 0; const int most = p.set ? 9 : std::clamp(460 / (2 * n), 12, 46);
            for (int z = 1; z <= most; ++z) {
                float times = (float)z, a, r; if (p.set == 0) { times *= std::sqrt((1 + p.stretch * z * z) / (1 + p.stretch)); a = std::fabs(std::sin(3.14159265f * z * spot)) / (float)z; r = std::pow((float)z, -p.dull); } else { const auto& u = p.set == 1 ? kTube[z - 1] : kBow[z - 1]; times = u.times; a = u.level; r = std::pow(u.ring, p.dull); }
                const float tone = f * times; if (tone > 15000) break; a *= db(p.level + p.bright * std::log2(std::max(1.f, times))) * gain / std::sqrt(1 + (tone / p.top) * (tone / p.top)); const float t60 = std::max(.05f, ring * r * (float)more.from(.88, 1.12)); const double later = (double)tone * at_; const float turn = (float)(6.2832 * (later - std::floor(later)));
                const float by = lines * (float)more.from(.5, 1.3) * std::sqrt((float)times); t[m++] = {tone - by / 3, a, t60, turn}; t[m++] = {tone + 2 * by / 3, .5f * a, .8f * t60, turn}; } // two or three strings to a note, or an uneven tube: it beats, slowly
            s.bank(at_, pan, .001f, 60, t, m, 120, std::max(0.f, speaks));
            const float a = more.from(.85, 1.25); if (p.snap > -40) s.stroke(at_, p.snapHz * a * h.size, p.snapHz * .6f * h.size, 9, .7f, .05f, p.snapMs * a, db(p.snap) * each, pan, .2f * stand(1)); if (p.knock > -40) s.stroke(at_, p.knockHz * a * grown(.25f), p.knockHz * .7f * grown(.25f), 40, .6f, .6f, p.knockMs * a, db(p.knock) * each, .7f * pan, .2f * stand(1));
            if (p.breath > -40) { s.stroke(at_, 2600 * a * grown(.2f), 3400 * a * grown(.2f), 500, .8f, .35f * p.speak, 4 * p.speak, db(p.breath) * each, pan, .5f * stand(1)); s.stroke(at_, 6200 * a, 5200 * a, 300, .9f, .25f * p.speak, 3 * p.speak, db(p.breath - 7) * each, -pan, .5f * stand(1)); }
        }
        if (p.sub > -40) octaveSub(p.sub, p.sub2, p.subT * grown(-.12f), p.subHold, p.drive); hall(170); tail(.5f, grown(-.2f), grown(-.25f)); desk.low = 20;
    }

    template <class Recipe> void machine(HitSound::Horn& o, const Recipe& p, float note) { // what 1.2.0's machines add to the horn, and the beam and the chatter beside it
        o.pulse = p.pulse; o.pulseHz = p.pulseHz; o.ring = p.clang; o.ringHz = p.clangBy * note; o.crushHz = p.crush * note; o.bits = std::max(1.5f, p.bits); o.flange = p.flange; o.flangeHz = p.flangeHz; o.flangeMs = p.flangeMs; o.talk = p.talk; o.talkHz = p.talkHz; o.talkQ = p.talkQ; o.gate = p.gate; o.gateHz = p.gateHz; o.gateEnd = p.gateEnd; o.gateT = p.gateT; o.dive = p.dive; o.diveT = p.diveT;
        if (p.zap > -40) { const float t = .001f * p.zapMs; for (int i = 0; i < 2; ++i) s.boom(std::min(12000.f, note * p.zapFrom * (i ? 1.5f : 1.f)), note * p.zapTo, t * (i ? .8f : 1.f), note * p.zapTo, .2f, 1, .0006f, .3f * t, 2.2f * t, 3 * t, .3f, db(p.zap - 5 * i), .3f, false); }
        if (p.chat > -40) for (int i = 0; i < p.chats; ++i) { const float y = (i + .5f * (float)more.random()) / p.chats, times = std::max(1.f, std::floor(p.chatHz * std::exp2((float)more.from(-1.1, 1.1)) / note + .5f)), tone = std::min(11000.f, note * times), t60 = (float)more.from(.03, .09); const Tone t[2] = {{tone, db(p.chat - 14 * y + (float)more.from(-4, 2)), t60, 0}, {std::min(14000.f, 3 * tone), .3f * db(p.chat - 14 * y), .6f * t60, 0}};
            s.bank(.03f + p.chatT * y + wob(.01f), stand((float)more.from(-1, 1)), i % 3 ? 0.f : .5f, 20, t, 2, 110, 0); }
    }

    // ---- Sub Boom, and the four braams: one recipe over the whole range
    void braam(BraamHit p) {
        p.turn(q); p.soften(soft); const float root = k.body.hz, x = std::log2(hz / root); auto grown = [x](float a) { return std::exp2(a * x); };
        h.size *= grown(.2f); const float thump = 56 * grown(.25f) * std::exp2(-.3f * q.size); melting(thump * h.thumpHz * 1.15f, 80, .5f); front(thump);
        HitSound::Horn o; const float follow = root * std::exp2(p.track * x); // a smaller machine speaks sooner and stops sooner, and its mouth moves less than its note
        o.attack = std::max(.0015f, p.attack * grown(-.3f)); o.hold = p.hold * grown(-.15f); o.t60 = p.ring * grown(-.3f); o.shut = p.shut * follow; o.open = std::min(15000.f, p.open * follow); o.opens = p.opens * grown(-.3f); o.closes = p.closes * grown(-.2f); o.q = p.q;
        o.mouth1 = p.mouth1 * grown(.25f) * std::exp2(-.3f * q.size); o.gain1 = p.gain1; o.mouth2 = p.mouth2 * grown(.25f) * std::exp2(-.3f * q.size); o.gain2 = p.gain2; o.push = p.push; o.crook = p.crook; o.gap = p.gap; o.top = std::min(15000.f, p.top * grown(.2f)); o.flutter = p.flutter * grown(.2f); o.depth = p.depth; o.uneven = p.uneven;
        o.index = p.index * grown(-.35f); o.ratio = p.ratio; o.indexT = p.indexT * grown(-.2f); o.indexEnd = p.indexEnd * grown(-.35f); o.scoop = p.scoop; o.scoopT = p.scoopT; o.sway = p.sway; o.swayHz = p.swayHz * (1 + .3f * luck.next()); o.haze = p.haze; o.hazeHz = 5; o.buzz = p.buzz; o.bottom = p.kind == 4 ? std::max(80.f, 1.4f * hz) : 98; o.level = db(p.level); machine(o, p, hz); s.horn(o);
        const int n = players(16); const float each = .8f / std::sqrt((float)n);
        float off = 0;
        for (int i = 0; i < n; ++i) { // in pairs, one as sharp as the other is flat, so the note stays where it is. Every third pair plays an octave down, every fifth an octave up; the lower ones stand closer to the middle and to each other, or the bass would come and go
            const int pair = (i + 1) / 2, where = pair % 3 == 1 ? -1 : pair % 5 == 3 ? 1 : 0; if (i & 1) off = p.cents * (where < 0 ? .4f : 1.f) * (float)more.from(.3, 1); const float side = n == 1 ? 0.f : i ? (i & 1 ? -1.f : 1.f) * (float)more.from(.35, 1) : 0.f, cents = i ? (i & 1 ? off : -off) : 0.f, apart = root * (std::exp2(cents / 1200) - 1) * grown(.45f); // they beat in Hz, so every semitone swells alike
            s.reed((hz + apart + wob(.05f)) * std::exp2((float)where), each * db((where < 0 ? p.below : where > 0 ? p.above : 0.f) + wob(1)), stand(side * (where < 0 ? .5f : 1.f))); }
        if (p.bite > -40) { s.stroke(0, p.biteHz * h.size, .5f * p.biteHz * h.size, 40, .6f, .5f, p.biteMs, db(p.bite), 0, .5f * stand(1)); s.stroke(.004f, 2.6f * p.biteHz * h.size, 1.4f * p.biteHz * h.size, 25, .7f, .3f, .5f * p.biteMs, db(p.bite - 5), 0, .7f * stand(1)); }
        if (p.breath > -40) s.stroke(0, 900 * h.size, 2600 * h.size, 400, .6f, 700 * p.attack, 1300 * (p.hold + .3f * p.ring), db(p.breath), 0, .8f * stand(1));
        if (p.kind == 4) { // the boom is the note itself, as low as it is asked for. Under 37 Hz it hands over to the octave above
            const float share = std::sin(1.570796f * std::clamp(std::log(hz / 25) / std::log(37 / 25.f), 0.f, 1.f)), part[2] = {share, .9f * std::sqrt(std::max(0.f, 1 - share * share))}, long_ = p.subT * grown(-.35f);
            for (int i = 0; i < 2; ++i) { const float f = hz * (i + 1); if (part[i] > .02f) s.boom(2.6f * f, f, .016f, f, .5f, 1, .003f, p.subHold * grown(-.35f), .6f * long_, long_, .3f, part[i] * db(p.sub) * std::pow(std::max(f, 30.f) / 36.7f, -.25f), p.drive, false); }
        } else if (p.sub > -40) octaveSub(p.sub, p.sub2, p.subT * grown(-.12f), p.subHold, p.drive);
        hall(170); tail(.5f, grown(-.2f), grown(-.25f)); desk.low = 20;
    }

    // ---- Digital Slam to Reverse Suck: what a machine does when it breaks, and what leads to a hit or away from it
    void future(FutureHit p) {
        p.turn(q); p.soften(soft); const bool struck = p.boom > -40 || p.snap > -40; if (struck || !p.tuned) melting(std::min(60.f, hz) * 1.3f); if (struck) front(hz);
        const float times = onTheBeat(q.length); // longer or shorter, it stays on the beat
        const float pace = p.beats ? 2 * q.beat * times : 1.f, end = std::max(0.f, p.beats) * q.beat * times, fade = p.fadeT < .15f ? p.fadeT : p.fadeT * pace; p.airFallT *= pace; p.diveT *= pace; p.gateT *= pace; // written down at 120 beats a minute
        s.due = end + .05f; HitSound::Climb climb{end, p.from, p.shape}; HitSound::Cut cut{p.cut, q.beat, std::max(1, p.cuts), std::max(1, p.cutFast)};
        if (p.air > -40) { HitSound::Wind w; w.climb = climb; w.cut = cut; w.after = fade; w.level = db(p.air); w.hz0 = p.airFrom; w.hz1 = p.airTo; w.bend = p.airBend; w.q = p.airQ; w.fallTo = p.airFall; w.fallT = p.airFallT; w.pan0 = stand(-p.pan); w.pan1 = stand(p.pan); w.width = std::min(1.f, p.width * stand(1)); s.wind(w);
            if (p.hiss > -40) { w.level = db(p.hiss); w.hz0 = p.hissFrom; w.hz1 = p.hissTo; w.q = .6f; w.fallTo = 0; w.width = std::min(1.f, 1.5f * p.width); w.after = .7f * fade; s.wind(w); } }
        if (p.voice > -40) { HitSound::Horn o; machine(o, p, hz); o.looks = p.beats != 0; o.climb = climb; o.cut = cut; o.lift = p.lift; o.liftShape = p.liftShape; o.attack = .002f; o.hold = .02f; o.t60 = fade; o.shut = p.shut * hz; o.open = std::min(15000.f, p.open * hz); o.opens = .003f; o.closes = .4f * fade; o.q = .9f; o.push = p.push; o.crook = p.crook; o.gap = p.gap; o.buzz = p.buzz; o.haze = p.haze; o.hazeHz = p.tuned ? 5 : 45; o.top = 13000; o.bottom = p.bottom; o.level = db(p.voice); s.horn(o);
            const int n = players(16); const float each = .8f / std::sqrt((float)n); float off = 0; for (int i = 0; i < n; ++i) { if (i & 1) off = p.cents * (float)more.from(.3, 1); const float c = i ? (i & 1 ? off : -off) : 0.f; s.reed(hz * std::exp2(c / 1200 + ((i + 1) / 2 % 3 == 1 ? 1.f : 0.f)), each * db(wob(1)), stand((i & 1 ? -1.f : 1.f) * (i ? (float)more.from(.3, 1) : 0.f))); } }
        if (p.boom > -40) sinkingBoom(hz * p.start, hz * 1.05f, .025f, hz, p.sink, .7f, p.rise, p.hold, p.boomFast, p.boomT, .3f, p.boom, p.drive);
        if (p.knock > -40) s.stroke(0, p.knockHz * hz * 1.7f, p.knockHz * hz, 40, .6f, .4f, p.knockMs, db(p.knock), 0, .3f * stand(1)); if (p.snap > -40) s.stroke(0, 5200 * h.size, 3000 * h.size, 9, .7f, 0, 26, db(p.snap), 0, .3f * stand(1));
        if (p.arc > -40) { float at_ = 0, side = 0; int left = 0; for (int i = 0; i < p.arcs; ++i) { const float y = (float)i / p.arcs; if (left-- <= 0) { left = 2 + (int)(5 * more.random()); at_ = p.arcT * y * y + wob(.01f) + .02f * (float)more.random(); side = (float)more.from(-1, 1); } else at_ += (float)more.from(.002, .011); // they jump over in bundles, each bundle at one place
                const float a = p.arcHz * h.size * std::exp2((float)more.from(-1.2, .9)); s.stroke(std::max(0.f, at_), 1.6f * a, a, 4, i % 3 ? 1.1f : 3, .05f, (float)more.from(5, 26), db(p.arc - 17 * y + (float)more.from(-6, 3)), stand(side), .3f); } }
        if (p.shred > -40) { const float grid = q.beat / 8, last = 2 * q.beat * times; float at_ = 0; int made = 0; while (made < p.shreds && at_ < last) { const int again = 1 + (int)(3.99 * more.random()), wide_ = more.random() < .4 ? 1 : 2; const float a = p.shredHz * h.size * std::exp2((float)more.from(-2.2, 1.6)), pan = (float)more.from(-1, 1), g = db(p.shred - 6 * at_ / last + (float)more.from(-2, 2)); const int what = (int)(2.99 * more.random()); // one bit, stuck: it sounds the same each time
                for (int i = 0; i < again && made < p.shreds && at_ < last; ++i, ++made, at_ += grid * wide_ * .5f) { const float ms = std::min(90.f, 900 * grid * wide_ * .5f); if (what == 0) { const float f = std::min(a, 1400.f); const Tone t[3] = {{f, .4f * g, .003f * ms, 0}, {2.76f * f, .24f * g, .002f * ms, 0}, {5.4f * f, .16f * g, .0015f * ms, 0}}; s.bank(at_, stand(pan), 1.5f, 12, t, 3, 110, 0); } else s.stroke(at_, what == 1 ? 3 * a : .5f * a, a, .3f * ms, what == 1 ? 4.f : .8f, .1f, ms, (what == 1 ? 3.f : 2.f) * g, stand(pan), .3f); }
                if (more.random() < .35) at_ += grid; } }
        if (p.close > -40) { s.stroke(end, 420 * h.size, 130 * h.size, 25, .7f, .5f, 170, db(p.close), 0, .2f); s.stroke(end, 150 * h.size, 60 * h.size, 30, 1.2f, 1, 240, db(p.close + 3), 0, 0); }
        if (struck) { hall(150, 24, 7000, 1500); tail(.45f); } desk.low = 20;
    }

    // ---- Distorted Boom, Seismic Rumble Hit
    void quake(QuakeHit p) {
        p.turn(q); p.soften(soft); melting(hz * 1.3f); front(hz);
        s.boom(hz * p.start, hz * 1.05f, .025f, hz * std::exp2(-p.sink / 12), .7f, 1, p.rise, p.hold, p.boomFast, p.boomT, .3f, db(p.boom), p.drive, true);
        HitSound::Horn o; machine(o, p, hz);
        if (p.grit > -40) { o.attack = .002f; o.hold = .02f; o.t60 = p.gritT; o.shut = p.shut * hz; o.open = p.open * hz; o.opens = .003f; o.closes = .4f * p.gritT; o.q = .8f; o.push = p.push; o.crook = p.crook; o.gap = p.gap; o.top = std::min(15000.f, 11000 * h.size); o.scoop = 14; o.scoopT = .03f; o.haze = p.haze; o.hazeHz = 45; o.buzz = p.buzz; o.sway = .5f; o.swayHz = 3; o.level = db(p.grit); s.horn(o);
            for (int i = 0; i < 6; ++i) s.reed(hz * (i < 3 ? 1.f : 2.f) * (1 + (float)more.from(-.09, .09)), i < 3 ? .5f : .3f, stand((i & 1 ? -1.f : 1.f) * (float)more.from(.2, .9))); }
        if (p.earth > -40) for (int i = 0; i < p.waves; ++i) { const float y = p.waves > 1 ? (float)i / (p.waves - 1) : 0.f, at_ = i ? std::max(0.f, p.earthT * .55f * std::pow(y, 1.25f) * (1 + .25f * (float)more.from(-1, 1)) + wob(.02f)) : 0.f, a = hz * p.earthHz * (float)more.from(.65, 1.7), ms = 1000 * p.earthT * (float)more.from(.3, .55) * (1 - .35f * y), g = db(p.earth - 11 * y + more.from(-3, 2)); // aftershocks
            s.stroke(at_, a, a * .7f, 300, 1.1f, i ? 60 : 3, ms, g, stand((float)more.from(-.7, .7)), .5f * stand(1)); s.stroke(at_, 3.3f * a, 2.2f * a, 300, .8f, i ? 40 : 2, .6f * ms, db(-7) * g, stand((float)more.from(-1, 1)), .8f * stand(1)); }
        if (p.stones > -40) for (int i = 0; i < 24; ++i) { const float y = (i + more.from(0, 1)) / 24, at_ = .03f + p.stonesT * std::pow(y, 1.3f) + wob(.02f), a = p.stonesHz * h.size * (float)std::exp2(more.from(-1, 1)); s.stroke(std::max(.004f, at_), a, .7f * a, 12, 1.5f, .3f, more.from(18, 70), db(p.stones - 24 * y + more.from(-5, 3)), stand(more.from(-1, 1)), 0); }
        s.stroke(0, p.knockHz * hz * 1.7f, p.knockHz * hz, 40, .6f, .4f, p.knockMs, db(p.knock), 0, .3f * stand(1)); s.stroke(0, 4600 * h.size, 2600 * h.size, 9, .7f, 0, 26, db(p.snap), 0, .3f * stand(1));
        hall(150, 24, 7000, 1500); tail(.5f); desk.low = 20;
    }

    // ---- 1.3.0, Drums in the Deep to Deep Voices
    void myth(MythHit p) {
        p.turn(q); p.soften(soft); const float root = k.body.hz, x = p.tuned ? std::log2(hz / root) : 0.f; auto grown = [x](float a) { return std::exp2(a * x); }; const float low = p.tuned ? 58 * grown(.25f) * std::exp2(-.3f * q.size) : hz;
        if (p.tuned) { h.size *= grown(.2f); melting(low * h.thumpHz * 1.15f, 80, .5f); } else melting(hz * h.thumpHz * 1.15f);
        const float end = p.beats > 0 ? p.beats * q.beat * onTheBeat(q.length) : 0.f; if (end > 0) { p.airUp = end; p.grainAt += end; } else front(low); // longer or shorter, it stays on the beat
        const int asked = q.players;
        if (p.drums) { const int n = asked ? players(16) : p.drums; const float each = 1 / std::sqrt((float)n); // the largest one first
            for (int i = 0; i < n; ++i) { const float at_ = end + (i ? std::max(0.f, p.late * .001f * (float)more.random() + wob(.004f)) : 0.f), pan = n == 1 ? 0.f : stand(i ? (i & 1 ? -1.f : 1.f) * (float)more.from(.2, 1) : 0.f), y = n == 1 ? 0.f : (float)i / (n - 1), f = low * p.drumHz * std::exp2(p.span * y) * (1 + .03f * (float)more.from(-1, 1) + wob(.012f)), gain = each * (float)more.from(.85, 1.15) * db(wob(2));
                drum(f, gain * db(p.drum), p.drumT * std::exp2(-.5f * p.span * y), p.damp, p.hard, at_, pan, .16f, 45, .3f); if (p.skin > -40) s.stroke(at_, h.size * (float)more.from(300, 700), h.size * 250, 40, .55f, .5f, p.skinMs * (float)more.from(.8, 1.2), db(p.skin) * gain, .8f * pan, .12f); if (p.stick > -40) s.stroke(at_, h.size * (float)more.from(2200, 3800), h.size * 2000, 10, .7f, 0, 26, db(p.stick) * gain, pan, 0); } }
        if (p.pieces) { const int n = p.pieces, modes = 40; const float each = 1 / std::sqrt((float)n * modes / 24); // plates and anvils: noise before a note can settle
            for (int i = 0; i < n; ++i) { const float at_ = end + (i ? std::max(0.f, p.late * .001f * (float)more.random() + wob(.004f)) : 0.f), pan = n == 1 ? 0.f : stand((i & 1 ? 1.f : -1.f) * (float)more.from(.2, .9)), f = hz * p.plateHz * std::exp2(.6f * ((float)i / n)) * (1 + wob(.012f)); Tone t[40]; int m = 0;
                for (int j = 0; j < modes; ++j) { const float y = (j + (float)more.from(.05, .95)) / modes, z = std::exp2(p.wide * std::pow(y, .75f)), tone = f * z; if (tone > 16000) break; t[m++] = {tone, each * db(p.plate - z / 9) * (float)more.from(.45, 1.1), std::max(.03f, p.plateT * std::pow(z, -p.dull) * (float)more.from(.6, 1.35)), (float)more.from(0, 6.28)}; }
                s.bank(at_, pan, .004f, 20, t, m, 130, -1, p.melts, p.melted); if (p.clank > -40) s.stroke(at_, h.size * 5200, h.size * 3000, 8, .6f, .05f, p.clankMs, db(p.clank) / std::sqrt((float)n), pan, .3f); } }
        for (int i = 0; p.grain > -40 && i < p.grains; ++i) { const float y = (i + (float)more.random()) / p.grains, at_ = p.grainAt + p.grainT * std::pow(y, 1.35f) + wob(.012f), a = std::min(14000.f, p.grainHz * h.size * grown(.2f) * std::exp2(p.grainWide * (float)more.from(-1, 1)));
            s.stroke(std::max(.002f, at_), 1.3f * a, a, 6, p.grainQ, .1f, p.grainMs * (float)more.from(.5, 1.6), db(p.grain - p.grainFall * y + (float)more.from(-7, 3)), stand((float)more.from(-1, 1)), 0); }
        const HitSound::Climb climb{p.airUp, p.airLow, p.airShape}; if (p.airUp > .02f) s.due = p.airUp + .05f;
        if (p.air > -40) { HitSound::Wind w; w.climb = climb; w.after = p.airT; w.level = db(p.air); w.hz0 = p.air1; w.hz1 = p.air2; w.bend = p.airBend; w.q = p.airQ; w.fallTo = p.airFall; w.fallT = p.airFallT; w.width = std::min(1.f, p.width * stand(1)); s.wind(w);
            if (p.hiss > -40) { w.level = db(p.hiss); w.hz0 = p.hiss1; w.hz1 = p.hiss2; w.q = .6f; w.fallTo = p.airFall > 0 ? .4f * p.hiss2 : 0; w.after = .7f * p.airT; w.width = std::min(1.f, 1.4f * p.width); s.wind(w); } }
        if (p.voice > -40) { HitSound::Horn o; o.attack = std::max(.0015f, p.attack * grown(-.3f)); o.hold = p.hold * grown(-.15f); o.t60 = p.ring * grown(-.3f); const float f = hz * p.voiceHz, follow = p.tuned ? root * std::exp2(.5f * x) : f; o.shut = p.shut * follow; o.open = std::min(15000.f, p.open * follow); o.opens = p.opens; o.closes = p.closes; o.q = p.q;
            o.mouth1 = p.mouth1 * grown(.2f); o.gain1 = p.gain1; o.mouth2 = p.mouth2 * grown(.2f); o.gain2 = p.gain2; o.push = p.push; o.crook = p.crook; o.gap = p.gap; o.buzz = p.buzz; o.top = 14000; o.haze = p.haze; o.hazeHz = p.hazeHz; o.flutter = p.flutter; o.depth = p.depth; o.uneven = p.uneven; o.scoop = p.scoop; o.scoopT = p.scoopT; o.dive = p.dive; o.diveT = p.diveT; o.sway = .3f; o.swayHz = .5f * (1 + .3f * luck.next()); o.bottom = p.bottom; o.level = db(p.voice);
            if (p.climb != 0) { o.climb = climb; o.lift = p.climb; o.liftShape = .8f; } s.horn(o);
            const int n = asked ? players(16) : p.voices; const float each = .8f / std::sqrt((float)n); float off = 0; for (int i = 0; i < n; ++i) { if (i & 1) off = p.cents * (float)more.from(.3, 1); const float c = i ? (i & 1 ? off : -off) : 0.f, apart = p.tuned ? root * (std::exp2(c / 1200) - 1) * grown(.45f) : f * (std::exp2(c / 1200) - 1); s.reed(f + apart, each * db(wob(1)), stand((i & 1 ? -1.f : 1.f) * (i ? (float)more.from(.3, 1) : 0.f))); } }
        for (int i = 0; p.glass > -40 && i < p.tones; ++i) { // glasses: each almost a sine, with a little of its octave and its twelfth; every one of them beats slowly with itself
            static constexpr struct { float times, less; } kGlass[3][8] = {{{1, 0}, {2, -4}, {3, -9}, {4, -7}, {1, -5}, {2, -10}, {6, -16}, {5, -18}}, {{1, 0}, {1.5f, -2}, {2, -2}, {3, -4}, {4, -6}, {4.5f, -8}, {6, -10}, {8, -12}}, {{1, 0}, {2, -1}, {4, -3}, {.5f, -5}, {3, -8}, {6, -10}, {8, -9}, {12, -17}}}; // a glass, an open chord that fits a major and a minor song, the pipes of an organ
            if (!p.tuned) { const float f = std::min(13000.f, p.grainHz * h.size * std::exp2(p.grainWide * (float)more.from(-1, 1))), t60 = p.glassT * (float)more.from(.6, 1.3); const Tone t[2] = {{f, db(p.glass + (float)more.from(-6, 2)), t60, 0}, {f * (float)more.from(1.003, 1.02), db(p.glass - 4), .8f * t60, 0}}; s.bank(end + .02f * (float)more.random(), stand((float)more.from(-1, 1)), 0, 50, t, 2, 110, p.speak * (float)more.from(.3, 1.4)); continue; } // so many, and so far from any chord, that they are a shimmer
            const auto& g = kGlass[p.chord][i % 8]; const float f = hz * g.times, a = db(p.glass + g.less + p.bright * std::log2(g.times) + wob(1.5f)) / std::sqrt(1 + std::pow(f / 5200, 2.f)), by = p.beat * (float)more.from(.5, 1.4), t60 = p.glassT * std::pow(g.times, -.45f) * grown(-.3f); if (f > 14000) continue;
            const Tone t[2] = {{f - by / 3, a, t60, 0}, {f + 2 * by / 3, .5f * a, .85f * t60, 0}}; s.bank(end + .012f * (i % 4), stand(i ? (i & 1 ? -1.f : 1.f) * (float)more.from(.3, 1) : 0.f), 0, 50, t, 2, 110, p.speak * std::exp2((float)more.from(-.5, .5))); }
        if (p.boom > -40) for (int i = 0; i <= std::min(3, p.again); ++i) { const float at_ = i * p.againS, less = i * p.againLess; if (i == 0) sinkingBoom(low * p.start, low * 1.05f, .025f, low, p.sink, .7f, p.rise, p.drop, p.boomFast, p.boomT, .3f, p.boom, p.drive); else drum(low * 1.05f, db(p.boom - less) * 1.2f, .5f * p.boomT, 1.6f, 500, at_, 0, .3f, 40, 0); // a stroke that comes later is a skin
            if (p.knock > -40) s.stroke(at_, p.knockHz * low * 1.7f, p.knockHz * low, 40, .6f, .4f, p.knockMs, db(p.knock - less), 0, .3f * stand(1)); }
        if (p.snap > -40) s.stroke(end, 5200 * h.size, 3000 * h.size, 9, .7f, 0, 26, db(p.snap), 0, .3f * stand(1));
        if (p.sub > -40) octaveSub(p.sub, p.sub2, p.subT * grown(-.12f), p.subHold, p.drive);
        hall(150, 24, 7500, 1500); tail(.5f, grown(-.2f), grown(-.25f)); desk.low = 20;
    }
};

} // namespace nb
