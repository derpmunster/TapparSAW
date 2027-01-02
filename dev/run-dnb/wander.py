# how far the strongest partials wander, in cents, on a held note
import sys,numpy as np; sys.path[:0]=['dev/bench']; import dnb
names=sys.argv[1:]; X=dnb.play([(n,31,1,[]) for n in names])
for n,x in zip(names,X):
    m=x.mean(1)[dnb.SR//8:]; t=np.arange(len(m))/dnb.SR; r=[]; f0=440*2**((31-69)/12)
    for k in (4,5,6,8,10):
        z=m*np.exp(-2j*np.pi*f0*k*t); w=np.hanning(4801); z=np.convolve(z,w/w.sum(),'same')[2400:-2400]; d=np.diff(np.unwrap(np.angle(z)))*dnb.SR/2/np.pi; a=abs(z[1:]); g=a>a.max()*.2; r.append(1200*np.std(np.log2(1+d[g]/(f0*k))))
    print('%-26s wander %5.1f cents'%(n,np.median(r)))
