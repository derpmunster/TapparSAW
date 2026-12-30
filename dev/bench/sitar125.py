import sys,subprocess,numpy as np
def load(f): return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-f','f32le','-ac','1','-ar','48000','-'],capture_output=True).stdout,np.float32).astype(float)
sr=48000
def pitch(x,lo=60,hi=700):
    n=len(x); X=np.fft.rfft(x*np.hanning(n),2*n); a=np.fft.irfft(np.abs(X)**2); a=a[:n]/a[0]; i0,i1=int(sr/hi),int(sr/lo); seg=a[i0:i1]; m=seg.max(); c=[i for i in range(1,len(seg)-1) if seg[i]>seg[i-1] and seg[i]>=seg[i+1] and seg[i]>.85*m]; return sr/(i0+c[0]) if c else 0
def partials(x,at,f0,N=8192,H=40):
    s=x[int(at*sr):int(at*sr)+N]
    if len(s)<N: return None
    P=np.abs(np.fft.rfft(s*np.blackman(N),4*N))**2; out=[]
    for h in range(1,H+1):
        f=f0*h
        if f>11000: break
        a,b=int((f*(1-.004)-.35*f0*.6)*4*N/sr),int((f*(1.012)+.35*f0*.6)*4*N/sr)+2; out.append(10*np.log10(P[a:b].max()+1e-12))
    return np.array(out)
def centre(x,at,N=8192):
    s=x[int(at*sr):int(at*sr)+N]; P=np.abs(np.fft.rfft(s*np.hanning(len(s))))**2; f=np.fft.rfftfreq(len(s),1/sr); return (P*f).sum()/P.sum()
if __name__=='__main__':
    for a in sys.argv[1:]:
        f,on,*rest=a.split('@'); x=load(f); on=float(on); f0=float(rest[0]) if rest else pitch(x[int((on+.1)*sr):int((on+.35)*sr)])
        print(f.split('/')[-1],'f0 %.1f'%f0)
        ref=None
        for t in (.02,.1,.25,.5,.9,1.5,2.5):
            p=partials(x,on+t,f0,8192)
            if p is None: break
            if ref is None: ref=p.max()
            print('  %4.2f s centre %5.0f |'%(t,centre(x,on+t)),' '.join('%3.0f'%(v-ref) for v in p[:32]))
