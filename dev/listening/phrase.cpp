// One phrase of Axechops as notes, for movement.py: `phrase "Subzero Bass"`; without a name, a list of all plain phrases.
// g++ -std=c++17 -w -I. dev/listening/phrase.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread
#include "engine/Instrument.h"
#include <cstdio>
#include <string>
using namespace engine;
int main(int c,char**v){ChopNote n[4000];for(int i=0;i<1800;++i){auto&k=kChops[i];std::string g=kChopGenreNames[k.genre],s=kChopSubNames[k.genre][k.sub],r=kChopRoleNames[k.role];int m=decodeChop(i,n,4000);
 if(c>1&&std::string(v[1])==k.name){printf("%s bars %d bpm? root %d scale %d role %s\n",k.name,k.bars,chopRootNote(k.role,k.root),k.scale,r.c_str());for(int j=0;j<m;++j){printf("%g %g %d %.2f\n",n[j].at/12.,n[j].len/12.,chopRootNote(k.role,k.root)+chopSemis(n[j].deg,k.scale,n[j].alt),n[j].vel);}return 0;}
 if(c==1){int u=0,lo=200;unsigned long long seen[2]={};for(int j=0;j<m;++j){int key=chopRootNote(k.role,k.root)+chopSemis(n[j].deg,k.scale,n[j].alt);if(key<lo)lo=key;if(!(seen[key>>6]>>(key&63)&1)){seen[key>>6]|=1ull<<(key&63);++u;}}if(!k.play)printf("%s|%s|%s|%s|%d bars|%d bpm|%d notes|%d keys|low %d\n",k.name,g.c_str(),s.c_str(),r.c_str(),k.bars,k.bpm,m,u,lo);};}}
