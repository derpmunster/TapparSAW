#!/usr/bin/env python3
"""Tags for the built-in presets (1.5): music styles and the instrument each one sounds most like, for the preset browser.
Rules from the names, the Morph instrument and the oscillators, then a table of hand-made answers that win over the rules.
Writes engine/PresetTags.h. Run again after adding presets; the table at the bottom (HAND) keeps the choices made by ear."""
import re, sys

STYLES = ["Trance", "Progressive", "Drum & Bass", "Jungle", "Dubstep", "House", "Techno", "Hardstyle",
          "Synthwave", "New Wave", "Disco & Funk", "Chillout", "Ambient", "Cinematic", "Pop", "Hip Hop", "Rock", "Metal", "Acid", "Chiptune"]  # Rock and Metal since 1.16, Acid since 1.17, Chiptune since 1.20
LIKES = ["Supersaw", "Brass", "Strings", "Piano & Keys", "Organ", "Bells & Mallets", "Voice & Choir", "Woodwind", "Plucked", "Pure Synth", "Guitar"]  # Guitar since 1.12

STYLE_WORDS = {
    "Trance": r"trance|uplift|euro|anthem|hands up|sunrise|gate|gated|psy|stadium|festival|mainstage|big room|supersaw|hyper saw|colossus|skyline|aurora|peak time",
    "Progressive": r"progressive|melodic|prog|deep chord|horizon|dream|prism|glass|ocean drive|harbor|seventh heaven|chord droplets|northern",
    "Drum & Bass": r"reese|neuro|liquid|jump up|roller|talking|halftime|dnb|amen|steel girder|velvet hammer|broken sub",
    "Jungle": r"jungle|dub siren|ragga|hoover|stab 91|rave|one finger|drifting dub",
    "Dubstep": r"wobble|growl|dub stepper|metal drop|octave monster|massive|crushed|twin pulse grind|tribal growl",
    "House": r"house|garage|slap|french|donk|piano house|filter house|log drum|afro|club|organ shuffle|offbeat|bounce|speed garage|round house|deep tech|chord gate|chord machine|future floor",
    "Techno": r"techno|detroit|minimal|rumble|warehouse|acid|tech roller|dub chord|dub echoes|machine|engine|thud|metal comb|deep steps",
    "Hardstyle": r"hard|raw style|screech|hardcore|kick bass|distorted|squeezed",
    "Synthwave": r"synthwave|retro|1984|night drive|neon|arcade|ocean drive|midnight|sunset|night|motorway|italo|summer|tape|vintage|boulevard|pulse of the city",
    "New Wave": r"new wave|polysynth|pwm|electro|robot|plastic|minor memory|square|sync|nasal|chip|laser|five against four|parallel",
    "Disco & Funk": r"disco|funk|italo|wah|clav|chops|talk box|slap groove|guitar|fretless|neo soul",
    "Chillout": r"chill|liquid|calm|cloud sub|river|swim|moss|amber|honey|pool|lo-fi|lofi|tropical|warm|vinyl|soft|velvet|mellow|neo soul|golden hour|kalimba|steel pan|water|bubble|nylon|paper planes|first snow|gentle|morning",
    "Ambient": r"ambient|drone|cloud|mist|fog|breath|breathing|glacier|frozen|snow|nebula|satellite|halo|bloom|tide|frost|ocean|submerged|noise ocean|star map|drift|garden|polar|glitter|veil",
    "Cinematic": r"cinema|cinematic|dark|epic|titan|colossus|giant|cathedral|choir|strings|horn|brass|parade|thunder|riser|sweep|gong|temple|hope|pressure|sunken|bowed",
    "Pop": r"pop|hyper|future|happy|chip|bounce|tropical|whistle|music box|toybox|power grid",
    "Hip Hop": r"808|trap|boom|knuckle|lo-fi chord|broken keys",
    "Acid": r"acid",
    "Chiptune": r"chip champion|retro arcade|arcade run",
}
LIKE_WORDS = [  # first match wins
    ("Piano & Keys", r"piano|keys|clav|rhodes|electric|harpsichord|wooden keys"),
    ("Organ", r"organ|drawbar|harmonium|pipe"),
    ("Brass", r"brass|horn|trumpet"),
    ("Voice & Choir", r"choir|vocal|vox|voice|human|vowel|talk|angel|morse choir"),
    ("Strings", r"string|violin|cello|bowed"),
    ("Woodwind", r"flute|reed|clarinet|whistle|harmonica|breath|sax|tenor|didge"),
    ("Bells & Mallets", r"bell|chime|mallet|marimba|glock|kalimba|gamelan|gong|steel pan|music box|vibes|wood bar|wood block|log drum|steel tongue|toybox|glass drop|struck glass|water drop"),
    ("Plucked", r"harp|guitar|koto|zither|nylon|upright|finger|fretless|thumb piano|pizz"),
]
MORPH_LIKE = {  # built-in Morph instrument -> what it sounds like
    "Grand Piano": "Piano & Keys", "Harpsichord": "Piano & Keys", "Concert Harp": "Plucked", "Zither Bend": "Plucked", "Pizzicato": "Strings",
    "Upright Bass": "Plucked", "Thumb Piano": "Bells & Mallets", "Marimba": "Bells & Mallets", "Vibraphone": "Bells & Mallets", "Glockenspiel": "Bells & Mallets",
    "Tubular Bell": "Bells & Mallets", "Hand Chime": "Bells & Mallets", "Wood Bars": "Bells & Mallets", "Log Drum": "Bells & Mallets", "Temple Gong": "Bells & Mallets",
    "Wine Glass": "Bells & Mallets", "Violins": "Strings", "Cellos": "Strings", "Bowed Shiver": "Strings", "Bowed Vibes": "Bells & Mallets", "Flute": "Woodwind",
    "Clarinet": "Woodwind", "Reed Breath": "Woodwind", "Hand Wah": "Woodwind", "French Horn": "Brass", "Trumpet": "Brass", "Muted Brass": "Brass", "Falling Brass": "Brass",
    "Cathedral Pipe": "Organ",
    "Choir Aah": "Voice & Choir", "Choir Ooh": "Voice & Choir", "Angel Eeh": "Voice & Choir", "Solo Aah": "Voice & Choir", "Vowel Walk": "Voice & Choir", "Breathy Aah": "Voice & Choir", "Hum": "Voice & Choir", "Bass Ooh": "Voice & Choir", # 1.10
}
SUB_STYLE = {"DNB": ["Drum & Bass"], "Trance": ["Trance", "Progressive"], "Acid": ["Acid", "Techno"], "Chiptune": ["Chiptune"], "Gritty Saws": ["House", "Techno"]}
DEFAULT_STYLE = {0: ["House"], 1: ["Synthwave"], 2: ["Trance"], 3: ["Ambient"], 4: ["Progressive"], 5: ["Cinematic"], 6: ["Cinematic"], 7: ["Pop"]}
MODEL_LIKE = ["", *["Piano & Keys"] * 6, *["Plucked"] * 4, "Strings", *["Brass"] * 5, *["Strings"] * 4, *["Woodwind"] * 4, *["Guitar"] * 8]  # 1.11: the real instrument in place of Osc 1; 1.12 the guitars (their rows are in HAND)

# Choices by ear: name -> "Style, Style; Sounds like". Wins over the rules.
HAND = {
    "Chainsaw": "House, Hardstyle; Pure Synth", "Sawmill": "House, Hardstyle; Supersaw", "Power Tool": "House, Trance; Supersaw", "Turbine Hall": "Techno, Trance; Supersaw", "Meltdown": "Techno, House; Pure Synth",  # the gritty saws and acid sounds of 1.17
    "Cooling Tower": "Techno, New Wave; Pure Synth", "Chain Reaction": "Techno, New Wave; Pure Synth", "Control Room": "Techno, New Wave; Pure Synth",
    "Round Box": "Acid, House; Pure Synth", "Acid Stab": "Acid, House; Supersaw", "Acid Soloist": "Acid, Trance; Pure Synth", "Acid Pad": "Acid, Ambient, Chillout; Pure Synth", "Acid Strings": "Acid, Trance; Strings",
    "Rubber Line": "Acid, House, Techno; Pure Synth", "Night Bus": "Acid, House, Techno; Pure Synth", "Sunday Acid": "Acid, House, Chillout; Pure Synth", "Acid Fifths": "Acid, Trance; Pure Synth",
    "Silver Strings": "Acid, Trance, Cinematic; Strings", "Hollow Strings": "Acid, Cinematic, Ambient; Strings",
    "Rave Box": "Acid, House, Techno; Supersaw", "Mirror Ball Acid": "Acid, House, Disco & Funk; Pure Synth", "Breakbeat Box": "Acid, Jungle, Drum & Bass; Pure Synth", "Ghost Notes": "Acid, House, Techno; Pure Synth",
    "Octave Box": "Acid, House, Disco & Funk; Pure Synth", "Biting Acid": "Acid, Techno, House; Pure Synth", "Wide Acid Lead": "Acid, Trance; Supersaw", "Glass Squelch": "Acid, Chillout, Ambient; Pure Synth",
    "House Acid Stab": "Acid, House; Pure Synth", "Moving Strings": "Acid, Trance, Chillout; Strings", "Corner Pluck": "Acid, House, Trance; Plucked",
    "Goa Spiral": "Acid, Trance; Pure Synth", "Deep Box": "Acid, House, Techno; Pure Synth", "Two Machines": "Acid, House, Techno; Pure Synth", "Acid Reese": "Acid, Drum & Bass; Pure Synth", "Square Acid Stab": "Acid, House, Techno; Supersaw",
    "Basement Chord": "Acid, House, Techno; Pure Synth", "Screaming Box": "Acid, Techno, Trance; Pure Synth", "Slow Squelch": "Acid, Ambient, Chillout; Supersaw", "Acid Sunrise": "Acid, Trance, Ambient; Supersaw", "Acid Rain": "Acid, Ambient, Chillout; Supersaw",
    # drafts that wait for the owner (dev/run-117/acid-four.txt, risers-one.txt): used once they are presets
    "Fifteen Steps": "Acid, House, Techno; Pure Synth", "Triplet Trip": "Acid, Trance, Techno; Pure Synth", "Wooden Box": "Acid, House, Disco & Funk; Pure Synth", "Drip Bass": "Acid, House, Chillout; Pure Synth", "Phased Box": "Acid, House, Techno; Pure Synth",
    "Goa Soloist": "Acid, Trance; Pure Synth", "Slow Burn": "Acid, Trance, Chillout; Pure Synth", "Acid Siren": "Acid, Techno, Hardstyle; Pure Synth", "Hard Acid Stab": "Acid, Techno, Hardstyle; Supersaw",
    "Stepped Field": "Acid, Ambient, Chillout; Supersaw", "Liquid Acid": "Acid, Ambient, Chillout; Pure Synth", "Deep Field": "Acid, Ambient, Chillout; Supersaw", "Drip": "Acid, House, Chillout; Plucked", "Pinball": "Acid, House, Techno; Plucked", "Bubble Box": "Acid, House, Chillout; Plucked",
    "Acid Riser": "Acid, Techno, Trance; Pure Synth", "Squelch Drop": "Acid, House, Techno; Pure Synth", "Box Alarm": "Acid, House, Techno; Pure Synth", "Acid Build": "Acid, Techno, Trance; Pure Synth", "Gate Build": "Trance, Progressive, House; Supersaw",
    "Shaker Build": "Trance, House, Techno; Pure Synth", "Snare Build": "Trance, House, Hardstyle; Pure Synth", "Siren Build": "Disco & Funk, House, Techno; Pure Synth",
    "Theremin": "Cinematic, Synthwave; Pure Synth",
    "G Whistle": "Hip Hop, Disco & Funk; Pure Synth",
    "Growl Morph": "Dubstep, Drum & Bass; Pure Synth",
    "Neuro Growl": "Drum & Bass, Dubstep; Pure Synth",
    "Tribal Growl": "Dubstep, Techno; Pure Synth",
    "Didge Floor": "Techno, Ambient; Woodwind",
    "Happy Hardcore": "Hardstyle, Pop; Piano & Keys",
    "Talk Box": "Disco & Funk, Hip Hop; Voice & Choir",
    "Donk": "House, Hardstyle; Pure Synth",
    "Parlor Guitar": "Chillout, Pop; Guitar", "Parlor Fingerstyle": "Chillout, Pop; Guitar", "Parlor Blues": "Hip Hop, Chillout; Guitar",  # until 1.18 Parlour, as in guitars_112.py
    # the seventy new sounds of 1.19
    "Rooftop Sunset": "House, Chillout; Supersaw", "Smoke Machine": "House, Chillout; Voice & Choir", "Disco Curtain": "House, Disco & Funk; Strings", "Drawbar Stab": "House, Disco & Funk; Organ",
    "Warehouse Keys": "House, Trance; Piano & Keys", "Mirror Room": "House, Disco & Funk; Supersaw", "Basement Minor": "House, Techno; Pure Synth", "Soda Glass": "House, Chillout; Piano & Keys",
    "Two Step Chord": "House, Pop; Pure Synth", "Sung Hook": "House, Pop; Voice & Choir", "Diva Chop": "House, Disco & Funk; Voice & Choir", "After Hours Whistle": "House, Chillout; Pure Synth",
    "Boulevard Lead": "House, Disco & Funk; Pure Synth", "Low Ceiling": "House, Techno; Pure Synth", "Elastic Bass": "House, Disco & Funk; Pure Synth", "Speed Garage Organ": "House, Drum & Bass; Organ",
    "Filter Cellar": "House, Disco & Funk; Pure Synth", "Tunnel Gallop": "Trance, Techno; Supersaw", "Night Rail": "Trance, Progressive; Supersaw", "Undertow Roll": "Trance, Progressive; Pure Synth", "Offbeat Anchor": "Trance, House; Pure Synth",
    "Lighthouse Gate": "Trance, Progressive; Supersaw", "Snowblind Gate": "Trance, Techno; Supersaw", "Slow Pulse Gate": "Trance, Chillout; Supersaw", "Breakdown Strings": "Trance, Progressive; Strings",
    "First Frost": "Trance, Ambient; Pure Synth", "Last Tram Home": "House, Chillout; Pure Synth", "Winter Harbor": "Trance, Ambient; Supersaw", "Floodlight Chord": "Trance, Hardstyle; Supersaw", "Open Air Saws": "Trance, Progressive; Supersaw",
    "Sunrise Stab": "Trance, House; Supersaw", "Coast Road Lead": "Trance, Progressive; Supersaw", "Berlin Winter": "New Wave, Synthwave; Strings", "Gray Coat Strings": "New Wave, Cinematic; Strings",
    "Cathedral Machine": "New Wave, Cinematic; Voice & Choir", "Sequins": "New Wave, Pop; Pure Synth", "Video Arcade Poly": "New Wave, Synthwave, Chiptune; Pure Synth", "Patent Leather": "New Wave, Pop; Brass",
    "Glass Telephone": "New Wave, Pop; Piano & Keys", "Last Dance Synth": "New Wave, Pop; Pure Synth", "Chorus Line Bass": "New Wave, Pop; Pure Synth", "Black Lipstick Bass": "New Wave, Rock; Pure Synth",
    "Factory Shift": "New Wave, Techno; Pure Synth", "Paper Moon Lead": "New Wave, Pop; Pure Synth", "Night Train Lead": "New Wave, Rock; Pure Synth", "Cold Neon": "New Wave, Synthwave; Pure Synth",
    "Behind The Wall": "Rock, Metal, Pop; Supersaw", "Amp Room Strings": "Rock, Metal, Pop; Strings", "Backline Organ": "Rock, Pop; Organ", "Black Chapel": "Metal, Cinematic; Voice & Choir",
    "Iron Fog": "Metal, Cinematic; Supersaw", "Frozen Choirloft": "Metal, Cinematic; Voice & Choir", "Arena Synth Lead": "Rock, Metal; Supersaw", "Prog Hero": "Rock, Metal; Pure Synth",
    "Tour Bus Solo": "Rock, Pop; Pure Synth", "Radio Hook": "Pop, House; Pure Synth", "Lipgloss Chords": "Pop, House; Supersaw", "Chorus Lift": "Pop, Rock; Supersaw",
    "Bedroom Tape Keys": "Pop, Hip Hop; Piano & Keys", "Verse Glow": "Pop, Chillout; Pure Synth", "Bridge Swell": "Pop, Rock; Supersaw", "Pop Pulse Pluck": "Pop, House; Pure Synth",
    "Stadium Sub Drive": "Rock, Metal; Pure Synth", "Handclap Bass": "Pop, Disco & Funk; Pure Synth", "Concrete Fog": "Techno, Ambient; Supersaw", "Tunnel Vision Stab": "Techno, House; Pure Synth",
    "Copper Wire Stab": "Techno, House; Pure Synth", "Socket Bass": "Techno, New Wave; Pure Synth", "Circuit Lead": "Techno, New Wave; Pure Synth", "Palm Coast Lead": "Synthwave, Pop; Supersaw",
    "Chrome Horizon": "Synthwave, Pop; Brass", "Night Drive In": "Synthwave, New Wave; Supersaw",
    # FX & Risers (1.5)
    "White Lift": "Trance, House; Pure Synth", "Saw Ascent": "Trance, Progressive; Supersaw", "Tension Spiral": "Trance, Cinematic; Supersaw",
    "Gated Climb": "Trance, Hardstyle; Supersaw", "Reverse Swell": "Synthwave, Cinematic; Pure Synth", "Storm Front": "Drum & Bass, Cinematic; Pure Synth",
    "Laser Climb": "Techno, New Wave; Pure Synth", "Air Uplifter": "Progressive, House; Pure Synth", "Down Shifter": "Trance, Cinematic; Supersaw",
    "Noise Fall": "House, Techno; Pure Synth", "Sub Drop": "Dubstep, Hip Hop; Pure Synth", "Power Down": "Drum & Bass, Dubstep; Pure Synth",
    "Dive Bomb": "Drum & Bass, Jungle; Pure Synth", "Falling Floor": "Dubstep, Cinematic; Supersaw", "Boom Hit": "Cinematic, Hip Hop; Pure Synth",
    "Cinema Impact": "Trance, Cinematic; Supersaw", "Hall Slap": "Cinematic, Pop; Pure Synth", "Steel Strike": "Techno, Cinematic; Bells & Mallets",
    "Shard Burst": "Ambient, Cinematic; Bells & Mallets", "Thunder Roll": "Ambient, Cinematic; Pure Synth", "Laser Zap": "Synthwave, New Wave; Pure Synth",
    "Photon Shot": "Synthwave, Pop; Pure Synth", "Night Siren": "Drum & Bass, Jungle; Pure Synth", "Night Wind": "Ambient, Cinematic; Pure Synth",
    "Orbit Hum": "Ambient, Cinematic; Pure Synth", "Shortwave": "Techno, Ambient; Pure Synth", "Tape Warp FX": "Chillout, Hip Hop; Supersaw",
    "Gate Wash": "Trance, House; Supersaw", "Robot Chatter": "Techno, New Wave; Pure Synth", "Laser Burst": "Synthwave, Techno; Pure Synth",
    "Alarm Pulse": "Jungle, Techno; Pure Synth",
    # Voices (1.10): every one sounds like a voice
    "Cathedral Aahs": "Cinematic, Ambient; Voice & Choir", "Midnight Choir": "Cinematic, Synthwave; Voice & Choir", "Velvet Oohs": "Chillout, Ambient; Voice & Choir", "Heaven Gate": "Trance, Cinematic; Voice & Choir",
    "Chamber Voices": "Cinematic, Pop; Voice & Choir", "Gospel Swell": "House, Pop; Voice & Choir", "Frozen Choir": "Ambient, Cinematic; Voice & Choir", "Requiem": "Cinematic, Ambient; Voice & Choir",
    "Dark Hymn": "Cinematic, Drum & Bass; Voice & Choir", "Boys Choir": "Cinematic, Pop; Voice & Choir", "Ghost Choir": "Ambient, Cinematic; Voice & Choir", "Saw Choir": "Trance, Progressive; Voice & Choir",
    "Evensong": "Cinematic, Chillout; Voice & Choir", "Monastery": "Cinematic, Ambient; Voice & Choir", "Space Choir": "Trance, Ambient; Voice & Choir", "Mmm Pad": "Chillout, Ambient; Voice & Choir",
    "Vowel Pad": "Progressive, Chillout; Voice & Choir", "Diva Lead": "Trance, Pop; Voice & Choir", "Tenor Lead": "Cinematic, Pop; Voice & Choir", "Aria": "Cinematic, Trance; Voice & Choir",
    "Ooh Lead": "Chillout, Synthwave; Voice & Choir", "Euphoria Vox": "Trance, Progressive; Voice & Choir", "Soul Hum": "Chillout, Hip Hop; Voice & Choir", "Siren Song": "Ambient, Cinematic; Voice & Choir",
    "Falsetto": "Disco & Funk, Pop; Voice & Choir", "Vocal Hook": "House, Pop; Voice & Choir", "Vowel Sweep": "Progressive, Techno; Voice & Choir", "Yoi Bass": "Drum & Bass, Dubstep; Voice & Choir",
    "Talking Synth": "Disco & Funk, New Wave; Voice & Choir", "Wah Wah Voice": "Disco & Funk, House; Voice & Choir", "Jaw Harp": "Hip Hop, Disco & Funk; Voice & Choir", "Formant Wobble": "Dubstep, Drum & Bass; Voice & Choir",
    "Overtone Chant": "Ambient, Cinematic; Voice & Choir", "Yeah Stab": "House, Hip Hop; Voice & Choir", "Vox Chop": "House, Pop; Voice & Choir", "Oh Chop": "House, Techno; Voice & Choir",
    "Hey Pluck": "Pop, House; Voice & Choir", "Vocal Keys": "Chillout, Pop; Voice & Choir", "Scat Pluck": "Disco & Funk, Hip Hop; Voice & Choir", "House Vox": "House; Voice & Choir",
    "Choir Hit": "Cinematic, Hardstyle; Voice & Choir", "Bass Choir": "Cinematic, Techno; Voice & Choir", "Ooh Bass": "Disco & Funk, Synthwave; Voice & Choir", "Deep Chant": "Cinematic, Techno; Voice & Choir",
    "Breath Pad": "Ambient, Chillout; Voice & Choir", "Whisper Wind": "Ambient, Cinematic; Voice & Choir", "Choir Riser": "Trance, Cinematic; Voice & Choir", "Ghost Voices": "Ambient, Cinematic; Voice & Choir",
    "Angel Rise": "Trance, Cinematic; Voice & Choir", "Hum Drone": "Ambient, Techno; Voice & Choir", "Vocal Steps": "House, Pop; Voice & Choir", "Chop Sequence": "House, Techno; Voice & Choir",
    "Choir Gate": "Trance, Hardstyle; Voice & Choir", "Ooh Pulse": "Progressive, Synthwave; Voice & Choir", "Vowel Run": "Techno, Progressive; Voice & Choir", "Ah Arp": "Trance, Progressive; Voice & Choir",
}

import instruments_111  # 1.11: the real instrument presets carry their own tags, chosen when they were written
for name, t in instruments_111.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND.setdefault(name, t)
import pianos_1112  # 1.11.2: the pianos by microphone place and lid
for name, t in pianos_1112.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND.setdefault(name, t)
import guitars_112  # 1.12: the guitars (its rows replace 33 guitar sounds of 1.11, so its tags win over theirs)
for name, t in guitars_112.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t
import named_113  # 1.13: the eight named guitar sounds
for name, t in named_113.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t
import tunings_113  # 1.13: the two tuning sounds (drop D, DADGAD)
for name, t in tunings_113.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t

import riffs_116  # 1.16: the driven guitars with a riff of their own, and Rock and Metal for the older ones
for name, t in riffs_116.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t
for name, new in riffs_116.OLDER.items():
    st, like = HAND[name].split(";"); new = [x.strip() for x in new.split(",")]; HAND[name] = ", ".join((new + [x.strip() for x in st.split(",") if x.strip() not in new])[:3]) + ";" + like

import tags_123  # 1.23: the analog sounds
for name, t in tags_123.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t
import tags_124  # 1.24: the digital sounds
for name, t in tags_124.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t
import tags_125  # 1.25: the Keys sounds
for name, t in tags_125.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t
import tags_126  # January 2027: the drum and bass basses
for name, t in tags_126.TAGS.items():
    st, like = t.split(";"); assert all(x.strip() in STYLES for x in st.split(",")) and like.strip() in LIKES, (name, t); HAND[name] = t

def presets(path):
    s = open(path, encoding="utf-8").read()
    morphs = re.findall(r'\{"([^"]+)", \d+, "', open("engine/Imprints.cpp", encoding="utf-8").read())
    for m in re.finditer(r'^\s*\{(\d+), (\d), "([^"]+)", \{(.*?)\}, "([^"]*)", (\d+), (\d+), [-\d.]+f?(?:, (?:"[^"]*"|nullptr))?(?:, "([^"]*)")?\},', s, re.M):
        cat, seq, name, sets, _, wave, morph, sub = m.groups()
        p = dict((k, float(v.rstrip("f"))) for k, v in re.findall(r"\{(\w+), (-?[\d.]+f?)\}", sets))
        yield dict(cat=int(cat), seq=seq == "1", name=name, p=p, morph=morphs[int(morph) - 1] if int(morph) else None, sub=sub)

def tag(x):
    n = x["name"].lower(); p = x["p"]
    if x["name"] in HAND:
        st, like = HAND[x["name"]].split(";"); return [t.strip() for t in st.split(",") if t.strip()], like.strip()
    styles = [k for k, w in STYLE_WORDS.items() if re.search(r"\b(" + w + r")", n)]
    like = next((l for l, w in LIKE_WORDS if re.search(r"\b(" + w + r")", n)), None)
    if x["cat"] == 6: like = "Voice & Choir"  # the Voices category (1.10)
    if not like and p.get("InsModel", 0) >= 1 and p.get("O1Level", .8) > 0: like = MODEL_LIKE[int(p["InsModel"])]
    if not like and x["morph"] and p.get("MAmount", 0) >= .3: like = MORPH_LIKE.get(x["morph"])
    if not like:
        voices = p.get("O1Voices", 7); detune = p.get("O1Detune", .35); level = p.get("O1Level", .8); wave = p.get("O1Wave", 0)
        like = "Supersaw" if wave == 0 and voices >= 5 and detune >= .12 and level >= .4 else "Pure Synth"
    if x.get("sub") in SUB_STYLE: styles = SUB_STYLE[x["sub"]] + [s for s in styles if s not in SUB_STYLE[x["sub"]]][:1]  # a subcategory is its style
    if not styles: styles = list(DEFAULT_STYLE[x["cat"]])
    order = {s: i for i, s in enumerate(STYLES)}
    return sorted(set(styles), key=order.get)[:3], like

def main():
    rows = [(x, *tag(x)) for x in presets("engine/Presets.h") if x["name"] != "Init"]
    for s in STYLES: assert all(s in STYLES for s in s.split(","))
    out = ["// Styles and what each built-in preset sounds like, for the preset browser. Written by tools/tags_15.py: edit HAND there, not here.",
           "#pragma once", "namespace engine {",
           "inline const char* const kStyles[] = {" + ", ".join('"%s"' % s for s in STYLES) + "};",
           "inline const char* const kLikes[] = {" + ", ".join('"%s"' % s for s in LIKES) + "};",
           "constexpr int kNumStyles = %d, kNumLikes = %d;" % (len(STYLES), len(LIKES)),
           "struct PresetTagText { const char* name; const char* tags; }; // tags: names from kStyles and kLikes, \", \" between",
           "inline const PresetTagText kPresetTags[] = {"]
    for x, st, like in rows: out.append('    {"%s", "%s"},' % (x["name"], ", ".join(st + [like])))
    out += ["};", "} // namespace engine", ""]
    open("engine/PresetTags.h", "w", encoding="utf-8").write("\n".join(out))
    if "-v" in sys.argv:
        for x, st, like in rows: print("%-2d %d %-26s %-45s %s%s" % (x["cat"], x["seq"], x["name"], ", ".join(st), like, "  [" + x["morph"] + "]" if x["morph"] else ""))
    from collections import Counter
    print(Counter(s for _, st, _ in rows for s in st).most_common()); print(Counter(l for _, _, l in rows).most_common())

main()
