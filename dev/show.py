import re,sys
t=open('engine/Presets.h',encoding='utf-8').read().split('inline const Preset kPresets[]')[1]
rows=re.findall(r'^    \{(\d), (\d), "([^"]+)", \{(.*)\}, "([^"]*)", (\d+), (\d+), ([-\d.]+)f?(?:, (?:"(\w*)"|nullptr))?(?:, "[^"]*")?\},',t,re.M)
R={r[2]:r for r in rows}
for n in sys.argv[1:]:
    c,q,name,s,pat,w,m,tr,o=R[n]; print('%s%s %-20s vol %s wave %s im %s | %s | %s %s'%('BSLPKFUK'[int(c)],'*' if q=='1' else '',name,tr,w,m,' '.join(a+'='+b for a,b in re.findall(r'\{(\w+), ([-\d.]+)f?\}',s)),pat,o))
