// How loud Morph's Strike and Grain hiss above 5 kHz in each preset, beside the same preset without them (they pass by the filter). Argument: which quarter of the presets, 0 to 3. Prints number|category|name|level|treble with|treble without, dB
//   g++ -std=c++17 -O3 -march=native -ffast-math -w -I. dev/bench/hiss117.cpp engine/{Imprints,Bodies,AudioFile}.cpp -lpthread -o /tmp/hiss117
#include "engine/Instrument.h"
#include <cstdio>
#include <cmath>
#include <memory>
#include <vector>
using namespace engine;
// treble (above 5 kHz) and all of one held note, with Morph's strike and grain and without
static void run(int p,bool off,double&hi,double&all,int key){
  auto ins=std::make_unique<Instrument>(); ins->loadPreset(p); Synth&s=ins->synth; s.setSampleRate(48000); s.set(SeqOn,0); s.set(RvMix,0); s.set(DlMix,0);
  if(off){s.set(MStrike,0);s.set(MGrain,0);}
  std::vector<float>L(256),R(256); {VoiceInput v; v.pitchCents=key*100.f; v.gainL=v.gainR=.15f+.65f*.64f; v.velocity=.8f; s.noteOn(v);} double b[4]={0},h=0,a=0; long n=0; double x1=0,y1=0,x2=0,y2=0,x3=0,y3=0; const double c=std::exp(-2*M_PI*5000/48000);
  for(int k=0;k<48000*2/256;++k){ std::fill(L.begin(),L.end(),0.f);std::fill(R.begin(),R.end(),0.f); s.render(L.data(),R.data(),256);
    for(int i=0;i<256;++i){double x=.5*(L[i]+R[i]); y1=c*(y1+x-x1);x1=x; y2=c*(y2+y1-x2);x2=y1; y3=c*(y3+y2-x3);x3=y2; if(k>90){h+=y3*y3;a+=x*x;++n;}}}
  hi=10*std::log10(h/n+1e-14); all=10*std::log10(a/n+1e-14);
}
int main(int c,char**v){int part=atoi(v[1]);for(int p=0;p<kNumPresets;++p){ if(p%4!=part)continue; auto i=std::make_unique<Instrument>(); i->loadPreset(p); if(i->synth.get(MMode)<.9f||(i->synth.get(MStrike)<=0&&i->synth.get(MGrain)<=0)||i->synth.get(MAmount)<=0)continue;
  int key=kPresets[p].category==0?33:57; double h,a,h0,a0; run(p,false,h,a,key); run(p,true,h0,a0,key); printf("%d|%d|%s|%.1f|%.1f|%.1f\n",p,kPresets[p].category,kPresets[p].name,a,h-a,h0-a0);}}
