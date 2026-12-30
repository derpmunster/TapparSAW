"""1.25: styles, and what each Keys sound is most like, for tools/tags_15.py. All 46 wait for the owner's ear and are used once they are presets."""
_T = """
Smoke Room|Chillout, Hip Hop; Organ
Sunday Lift|Pop, Rock; Organ
Burning Cabinet|Rock, Metal; Organ
Drive-In Combo|Pop, New Wave; Organ
Garage Pedals|House, Disco & Funk; Organ
Midnight Organ|House, Chillout; Organ
Chapel Morning|Cinematic, Ambient; Organ
Corner Trio|Chillout, Hip Hop; Organ
Slow Procession|Rock, Pop; Organ
Island Bubble|Chillout, Pop; Organ
Iron Pipes|Rock, Metal; Organ
Checkered Combo|Pop, New Wave; Organ
Rink Lights|Cinematic, Pop; Organ
Neon Harmonium|New Wave, Synthwave; Organ
Pressure Organ|House, Techno; Organ
Knuckle Organ|House, Disco & Funk; Organ
Strobe Organ|House, Techno; Organ
Terrace Organ|House, Chillout; Organ
Two Step Stopper|House, Drum & Bass; Organ
Liquid Pipes|Drum & Bass, Chillout; Organ
Halo Pipes|Trance, Progressive; Organ
Gated Nave|Trance, Progressive; Organ
Corner Strut|Disco & Funk, Hip Hop; Piano & Keys
Quack Alley|Disco & Funk, Hip Hop; Piano & Keys
Tin Lace|New Wave, Pop; Piano & Keys
Slow Copper|Chillout, Hip Hop; Piano & Keys
Mirror Strut|House, Disco & Funk; Piano & Keys
Basement Strut|Disco & Funk, Hip Hop; Piano & Keys
Sideways Strut|Disco & Funk, Rock; Piano & Keys
Glitter Razor|House, Disco & Funk; Piano & Keys
Powdered Wig|New Wave, Synthwave; Piano & Keys
Paper Wires|Trance, Progressive; Plucked
Jungle Strut|Drum & Bass, Jungle; Piano & Keys
Copper Sequence|Trance, Techno; Plucked
Road Case Grand|Rock, Pop; Piano & Keys
Arena Chorus|Pop, Synthwave; Piano & Keys
Trembling Wire|Pop, Chillout; Piano & Keys
Club Case Piano|House, Trance; Piano & Keys
Postcard Grand|New Wave, Synthwave; Piano & Keys
Sunrise Case|Trance, Progressive; Piano & Keys
Liquid Case|Drum & Bass, Chillout; Piano & Keys
Night Ferry Keys|House, Chillout; Piano & Keys
Paisley Riff|Rock, Pop; Guitar
Velvet Thread|Pop, Chillout; Guitar
Desert Terminal|Trance, Cinematic; Guitar
Silk Rooftop|House, Progressive; Guitar
"""
TAGS = dict(l.split('|') for l in _T.strip().splitlines())
