import numpy as np,sys
from math import erfc,sqrt
a=np.fromfile(sys.argv[1],'f4').reshape(-1,2,48000*4)
for k,x in enumerate(a):
    h=x[0].copy(); h[0]=0; w=np.hanning(960); out=[]
    for t in (20,40,80,120,200,400,800):
        i=t*48; s=h[i:i+960]; sd=np.sqrt((w*s*s).sum()/w.sum()); out.append((w*(abs(s)>sd)).sum()/w.sum()/erfc(1/sqrt(2)))
    e=np.cumsum(h[::-1]**2)[::-1]; e=10*np.log10(e/e[0]+1e-12); t60=(np.argmax(e<-35)-np.argmax(e<-5))/48000*2
    # coloration: level of the late field in 1/6 octaves and the height of single peaks above their surroundings
    s=abs(np.fft.rfft(h[4800:4800+65536]*np.hanning(65536)))**2; f=np.fft.rfftfreq(65536,1/48000); m=(f>150)&(f<6000); l=10*np.log10(s[m]+1e-15); sm=np.convolve(10**(l/10),np.ones(301)/301,'same'); pk=l-10*np.log10(sm); c=np.corrcoef(x[0][2400:48000],x[1][2400:48000])[0,1]
    print(k,'echo density at 20 40 80 120 200 400 800 ms:',' '.join('%.2f'%o for o in out),'| t60 %.2f | peaks above the local mean: 99.9%% %.1f dB, max %.1f dB | L/R correlation %.2f | start %.1f ms'%(t60,np.percentile(pk,99.9),pk.max(),c,np.argmax(abs(h)>1e-4)/48))
