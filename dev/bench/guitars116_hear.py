"""The listening program for guitars116.py: YAMNet (521 kinds of sound, learned from real recordings) on every wav of a folder, four processes.
Writes {name: {"top": [[class, score] x 5], "own": score of the instrument in the preset's name, "rank": its place among the instruments}}."""
import json, os, sys
from multiprocessing import Pool
import numpy as np, soundfile as sf
from realsolo import classifier, scores

# what a listener should say, by the instrument's place in the plugin's list
OWN = {7: ['Acoustic guitar', 'Guitar'], 8: ['Acoustic guitar', 'Guitar', 'Steel guitar, slide guitar'], 25: ['Acoustic guitar', 'Guitar'], 26: ['Acoustic guitar', 'Guitar'], 27: ['Electric guitar', 'Guitar'],
       28: ['Electric guitar', 'Guitar'], 29: ['Electric guitar', 'Guitar'], 30: ['Ukulele'], 31: ['Mandolin'], 32: ['Banjo'], 33: ['Bass guitar', 'Double bass']}
PLAYED = ['Guitar', 'Electric guitar', 'Bass guitar', 'Acoustic guitar', 'Steel guitar, slide guitar', 'Tapping (guitar technique)', 'Strum', 'Banjo', 'Sitar', 'Mandolin', 'Zither', 'Ukulele', 'Piano', 'Electric piano', 'Organ', 'Electronic organ', 'Synthesizer',
          'Sampler', 'Harpsichord', 'Double bass', 'Harp', 'Marimba, xylophone', 'Vibraphone', 'Glockenspiel', 'Steelpan', 'Plucked string instrument', 'Bowed string instrument', 'Violin, fiddle', 'Cello', 'Brass instrument', 'Trumpet', 'Saxophone', 'Flute', 'Clarinet', 'Bell', 'Chime', 'Drum', 'Bass drum', 'Timpani', 'Musical instrument']
_net = None
FLOOR = not os.environ.get('NOFLOOR')  # NOFLOOR=1 for recordings, which have their own
def floor(x, sr, db=-50):
    """Under every recording lies a little noise, 45 to 60 dB down; a synth ends in dead silence, and that alone made half the basses \"Synthesizer\". So ours gets the same floor (pink, `db` under the loud moments) before it is judged."""
    n = np.fft.rfft(np.random.default_rng(1).standard_normal(len(x))) / np.sqrt(np.maximum(np.fft.rfftfreq(len(x), 1 / sr), 40)); n = np.fft.irfft(n, len(x)); e = np.convolve(x * x, np.ones(480) / 480, 'same')[::240]
    return x + n / np.sqrt((n * n).mean()) * np.sqrt(np.percentile(e, 95)) * 10 ** (db / 20)
def one(p):
    global _net
    if _net is None: _net = classifier()
    names, net = _net; x, sr = sf.read(p); x = x if x.ndim == 1 else x.mean(1); return os.path.basename(p)[:-4], scores(net, floor(x, sr) if FLOOR else x, sr)
def hear(files, own):
    names = classifier()[0]; with_ = {}
    with Pool(4) as pool: R = pool.map(one, files, chunksize=4)
    ix = {n: i for i, n in enumerate(names)}
    for n, m in R:
        o = own.get(n, []); s = max([float(m[ix[c]]) for c in o] or [0]); inst = sorted(((float(m[ix[c]]), c) for c in PLAYED if c in ix), reverse=True)
        rank = 1 + sum(v > s for v, c in inst if c not in ('Musical instrument', 'Plucked string instrument', 'Guitar')); k = np.argsort(-m)[:8]
        with_[n] = {'top': [[names[i], round(float(m[i]), 3)] for i in k if names[i] not in ('Music', 'Musical instrument')][:4], 'own': round(s, 3), 'rank': rank}
    return with_
def main(folder, out, table=None):
    import csv
    own = {}
    if table:
        for r in csv.DictReader(open(table), delimiter='\t'):
            m = int(r['model']); own[r['name'].replace(' ', '_').replace('/', '_')] = ['Bass guitar', 'Double bass'] if r['cat'] == 'Bass' else OWN.get(m, [])
    R = hear([os.path.join(folder, f) for f in sorted(os.listdir(folder)) if f.endswith('.wav')], own); json.dump(R, open(out, 'w'), indent=0); print(out, len(R))
