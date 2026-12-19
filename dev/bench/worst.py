import csv,sys
rows=list(csv.DictReader(open(sys.argv[1]))); C=['Bass','Synth','Lead','Pad','Pluck','FX']; num=[k for k in rows[0] if k not in('name','cat','seq')]
for r in rows:
    for k in num: r[k]=float(r[k])
spec=[('tune',lambda r:-abs(r['tune'])),('hits',lambda r:-r['hits']),('keys',lambda r:-r['keys']),('reso',lambda r:-r['reso']),('onclick',lambda r:-r['onclick']),('offclick',lambda r:-r['offclick']),('flutter',lambda r:-r['flutter']),('harsh',lambda r:-r['harsh']),('fizz',lambda r:-r['fizz']),('low',lambda r:-r['low']),('mud',lambda r:-r['mud']),('tail40',lambda r:-r['tail40']),('wet',lambda r:-r['wet']),('lowside',lambda r:-r['lowside']),('mono',lambda r:r['mono']),('loud1',lambda r:r['loud1']),('attack',lambda r:-r['attack'])]
n=int(sys.argv[2]) if len(sys.argv)>2 else 12
for k,f in spec:
    print('%-8s'%k,'; '.join('%s[%s%s] %g'%(r['name'],C[int(r['cat'])][0:2],'*' if r['seq']=='1' else '',r[k]) for r in sorted(rows,key=f)[:n]))
