import csv,sys,statistics as st
rows=list(csv.DictReader(open(sys.argv[1]))); C=['Bass','Synth','Lead','Pad','Plucks']; num=[k for k in rows[0] if k not in('name','cat','seq')]
for r in rows:
    for k in num: r[k]=float(r[k])
def pct(v,q): v=sorted(v); return v[min(len(v)-1,int(q*len(v)))]
print('%-9s'%'metric',' '.join('%-27s'%c for c in C)); 
for k in num: print('%-9s'%k,' '.join('%7.1f %6.1f %6.1f %6.1f'%tuple(pct([r[k] for r in rows if int(r['cat'])==c],q) for q in(.05,.5,.9,.99)) for c in range(5)))
