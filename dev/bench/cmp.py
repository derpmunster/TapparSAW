import numpy as np,re
a=np.fromfile('old.f32','f4').reshape(381,-1);b=np.fromfile('new.f32','f4').reshape(381,-1)
names=re.findall(r'^    \{\d, \d, "([^"]+)"',open('engine/Presets.h').read(),re.M)
d=20*np.log10(np.sqrt(((a-b)**2).mean(1))/np.sqrt((a**2).mean(1))+1e-12); l=20*np.log10(np.sqrt((b**2).mean(1))/np.sqrt((a**2).mean(1)))
print('difference dB: median %.0f worst %.0f; below -60 dB: %d/381; level change max %.3f dB'%(np.median(d),d.max(),(d<-60).sum(),abs(l).max()))
for i in np.argsort(-d)[:12]: print(names[i],round(d[i]),round(l[i],3))
