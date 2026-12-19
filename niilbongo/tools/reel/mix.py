# Step 2: place the excerpts at exact bar positions, each at -14 LUFS; then: ffmpeg -f f32le -ar 48000 -ac 2 -i /tmp/reel/mix.f32 -af alimiter=limit=0.70:level=disabled reel.wav
import json,subprocess,numpy as np,re
segs=[]; r=json.load(open('/tmp/reel/rows.json'))
bpm=[x['bpm'] for x in r]
ld=lambda p: np.frombuffer(subprocess.run(["ffmpeg","-v","error","-i",p,"-f","f32le","-"],capture_output=True).stdout,dtype=np.float32).reshape(-1,2).astype(np.float64)
gains=[]
for k in range(len(r)):
    m=subprocess.run(["ffmpeg","-v","info","-i","/tmp/reel/s%02d.wav"%k,"-af","ebur128","-f","null","-"],capture_output=True,text=True).stderr
    gains.append(10**((-14-float(re.findall(r"I:\s+(-?[\d.]+) LUFS",m)[-1]))/20))
pos=0; out=np.zeros((48000*200,2)); rows=[]
for k,row in enumerate(r):
    s=ld("/tmp/reel/s%02d.wav"%k)*gains[k]
    bars=4 if bpm[k]<150 else 8; dur=int(round(bars*240/bpm[k]*48000))
    out[pos:pos+len(s)]+=s
    rows.append(dict(start=round(pos/48000,2),kit=row['kit'],kind=row['kind'],bpm=bpm[k]))
    pos+=dur
end=pos+int(1.2*48000); out=out[:end]
out.astype(np.float32).tofile("/tmp/reel/mix.f32"); json.dump(rows,open("/tmp/reel/rows.json","w"),indent=1)
print(end/48000)
