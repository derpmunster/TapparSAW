// How much Cutoff opens each preset without an instrument: high against low at .4, 1 and 2.5 times its own, and how the level goes along. Where the envelope opens the filter, Cutoff alone is hardly heard.
#include "engine/Instrument.h"
#include <cstdio>
#include <thread>
#include <atomic>
using namespace engine;
// how far Cutoff opens a preset: centroid and level at x.4, 1, 2.5 of its own
static void f(int p,float m,double&cen,double&lev){auto in=std::make_unique<Instrument>();auto&s=in->synth;s.setSampleRate(48000);s.setMulticore(false);in->loadPreset(p);s.set(DlMix,0);s.set(RvMix,0);s.set(Cutoff,toNorm(Cutoff,toReal(Cutoff,s.get(Cutoff))*m));std::vector<float>L(48000),R(48000);int key=kPresets[p].category==0?33:57;for(int k=0;k<4;++k){VoiceInput v;v.velocity=.8f;v.gainL=v.gainR=.8f;v.pitchCents=100.f*key;int h=s.noteOn(v);s.render(&L[k*12000],&R[k*12000],6000);s.noteOff(h);s.render(&L[k*12000+6000],&R[k*12000+6000],6000);}
 double lo=0,hi=0,a=0,e=0;for(float x:L){a+=(x-a)*(key==33?.05:.13);lo+=a*a;hi+=(x-a)*(x-a);e+=x*x;}cen=10*log10(hi/lo+1e-9);lev=10*log10(e/48000+1e-9);}
int main(){std::vector<int>c;for(int i=1;i<kNumPresets;++i){auto&k=kPresets[i];bool ins=false;for(auto&q:k.set)if(q.first==InsModel||(q.first==FType&&q.second>2&&q.second!=19))ins=true;if(!ins&&!k.sequence&&(k.category==0||k.category==1||k.category==2||k.category==4))c.push_back(i);}std::vector<std::string>o(c.size());std::atomic<size_t>n{0};std::vector<std::thread>t;for(int j=0;j<4;++j)t.emplace_back([&]{for(size_t i;(i=n++)<c.size();){double a[3],l[3];const float m[3]={.4f,1,2.5f};for(int k=0;k<3;++k)f(c[i],m[k],a[k],l[k]);char b[200];snprintf(b,200,"%d|%s|%s|%.1f %.1f %.1f|%.1f %.1f %.1f|%.1f",kPresets[c[i]].category,kPresets[c[i]].name,kPresets[c[i]].sub?kPresets[c[i]].sub:"",a[0],a[1],a[2],l[0]-l[1],l[1],l[2]-l[1],a[2]-a[0]);o[i]=b;}});for(auto&x:t)x.join();for(auto&x:o)puts(x.c_str());}
