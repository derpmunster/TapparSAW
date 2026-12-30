# dev/level.py <tool> <changes file>: measures draft sounds (dev/bench/volumes122.cpp, built as /tmp/volumes122) against the usual loudness of their category and writes their volumes into the tool's VOL (1.25)
import subprocess,sys,re,os
tool,ch=sys.argv[1:]; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); env=dict(os.environ,SYNTHS117=ch)
N=[l.split('|')[0] for l in open(ch,encoding='utf8') if '|Kind=' in l and not l.startswith('#')]; vol={l.split('|')[0]:float(re.search(r'\|Volume=(-?[\d.]+)',l)[1]) for l in open(ch,encoding='utf8') if '|Kind=' in l}
T={0:(-13.8,None),1:(None,-12.0),2:(-14.2,None),3:(None,-11.6),4:(None,-12.5),7:(None,-11.4)}; out={}; PEAK={'Strobe Organ':-.6,'Two Step Stopper':-.3,'Paper Wires':-.3,'Copper Sequence':1,'Glitter Razor':.2,'Postcard Grand':.4,'Silk Rooftop':1.2}
for l in subprocess.run(['/tmp/volumes122',*N],env=env,capture_output=True,text=True).stdout.split('\n'):
    f=l.split('|')
    if len(f)<12: continue
    k=int(f[0]); key,chord,peak=float(f[6]),float(f[9]),float(f[11]); a,b=T[k]; by=(a-key) if a is not None else (b-chord); room=PEAK.get(f[1][5:],2.0)-peak; d=min(by,room); out[f[1][5:]]=round(vol[f[1]]+d,1); print(f'{f[1][5:]:20} kind {k} key {key} chord {chord} peak {peak} -> {out[f[1][5:]]:+.1f}'+('  held back by its peak, %.1f dB short'%(by-room) if room<by else ''))
s=open(tool,encoding='utf8').read(); s=re.sub(r'^VOL = \{.*\}$','VOL = '+repr(out),s,flags=re.M); open(tool,'w',encoding='utf8').write(s)
