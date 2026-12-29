"""Free recordings to learn from (CC0 only): finds short sounds on freesound.org by words and saves their previews. Nothing of them ships; what many have in common sets a model's numbers.

    python3 -I dev/bench/freesound124.py <folder> <seconds at most> <how many> <words...>"""
import html, os, re, sys, urllib.parse, urllib.request
out, most, many, words = sys.argv[1], float(sys.argv[2]), int(sys.argv[3]), ' '.join(sys.argv[4:]); os.makedirs(out, exist_ok=True)
def get(u): return urllib.request.urlopen(urllib.request.Request(u, headers={'User-Agent': 'Mozilla/5.0 (sound study)'}), timeout=40).read()
seen = {}; page = 1
while len(seen) < many and page < 6:
    f = f'license:"Creative Commons 0" duration:[0 TO {most:g}]'; t = get('https://freesound.org/search/?' + urllib.parse.urlencode(dict(q=words, f=f, page=page))).decode('utf8', 'replace'); n = len(seen)
    for m in re.finditer(r'data-sound-id="(\d+)"(.*?)>', t, re.S):
        a = m[2]; u = re.search(r'data-mp3="([^"]+)"', a); d = re.search(r'data-duration="([\d.]+)"', a); name = re.search(r'data-title="([^"]*)"', a)
        if u and m[1] not in seen: seen[m[1]] = (html.unescape(u[1]), float(d[1]) if d else 0, html.unescape(name[1]) if name else '')
    if len(seen) == n: break
    page += 1
for i, (u, d, n) in list(seen.items())[:many]:
    p = f'{out}/{i}.mp3'
    if not os.path.exists(p): open(p, 'wb').write(get(u if u.startswith('http') else 'https://freesound.org' + u))
    print(i, f'{d:.1f}s', n[:60])
