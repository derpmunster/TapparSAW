# The 1.0 demo reel, step 1: cut a bar-aligned excerpt of each kit from tools/demo.py's output in /tmp/d6 (writes /tmp/reel/s*.wav).
import subprocess, json, re, os
SR=48000
bpm=[124,130,138,174,165,90,140,118,128,112,84,100,100,110,96,90,80,96,92,126]
names=["House","Techno","Trance","Drum and Bass","Jungle","Hip-Hop","Trap","Synthwave","Electro","Breakbeat","Lo-fi Chill","Pop Rock","Latin","Afro","Middle Eastern","Indian","Orchestral","Foley","Metal and Bells","Synthetic"]
files=sorted(f for f in os.listdir("/tmp/d6") if re.match(r"\d\d ",f))
TAIL=1.2; XF=TAIL; TARGET=-14.0
segs=[]
for k,f in enumerate(files):
    bar=240/bpm[k]; bars=4 if bpm[k]<150 else 8
    if bpm[k]<=84: bars=4
    t0=0 if bars==8 else 4*bar; dur=bars*bar
    out="/tmp/reel/s%02d.wav"%k
    subprocess.run(["ffmpeg","-y","-v","error","-ss","%.5f"%t0,"-t","%.5f"%(dur+TAIL),"-i","/tmp/d6/"+f,"-af","afade=t=out:st=%.5f:d=%.3f"%(dur+TAIL-TAIL-0.0+0.0,TAIL),out],check=True)
    m=subprocess.run(["ffmpeg","-v","info","-i",out,"-af","ebur128","-f","null","-"],capture_output=True,text=True).stderr
    lufs=float(re.findall(r"I:\s+(-?[\d.]+) LUFS",m)[-1])
    segs.append(dict(kit=names[k],kind="Drum kit" if k<12 else "Percussion kit",bpm=bpm[k],bars=bars,len=dur,file=out,gain=TARGET-lufs))
# chain with crossfades: next starts XF before the previous segment's end (its fade-out tail)
inputs=[]; flt=[]
for i,s in enumerate(segs):
    inputs+=["-i",s["file"]]; flt.append("[%d]volume=%.2fdB[g%d]"%(i,s["gain"],i))
prev="g0"
for i in range(1,len(segs)):
    flt.append("[%s][g%d]acrossfade=d=%.3f:c1=tri:c2=nofade[c%d]"%(prev,i,XF,i)); prev="c%d"%i
flt.append("[%s]alimiter=limit=0.70:level=disabled,aresample=48000[out]"%prev)
subprocess.run(["ffmpeg","-y","-v","error"]+inputs+["-filter_complex",";".join(flt),"-map","[out]","-c:a","pcm_s24le","/tmp/reel/reel.wav"],check=True)
t=0.0; rows=[]
for i,s in enumerate(segs):
    rows.append(dict(start=round(t,2),kit=s["kit"],kind=s["kind"],bpm=s["bpm"]))
    t+=s["len"]+TAIL-XF
json.dump(rows,open("/tmp/reel/rows.json","w"),indent=1)
print(json.dumps(rows))
