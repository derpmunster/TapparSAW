"""1.24: styles, and what each digital sound is most like, for tools/tags_15.py. The first 23 are the ones that the owner picked on 2026-12-29; the 48 after them wait for the owner's ear and are used once they are presets."""
_T = """
Hollow Point Bass|Synthwave, Pop; Pure Synth
Solid State Bass|House, Pop; Pure Synth
Rubber Hammer|Disco & Funk, Synthwave; Plucked
Snowlight Bells|Pop, Cinematic; Bells & Mallets
Pocket Carillon|Chillout, Cinematic; Bells & Mallets
Frost Window|Ambient, Chillout; Bells & Mallets
Slow Prism|Ambient, New Wave; Pure Synth
Stair Runner|New Wave, Techno; Pure Synth
Talking Stairs|New Wave, House; Voice & Choir
Mosaic Stab|House, Techno; Pure Synth
Tearaway|Trance, Techno; Pure Synth
Glass Escalator|Trance, Progressive; Plucked
Breathing Harbor|Ambient, Cinematic; Woodwind
Blown Lantern|New Wave, Chillout; Woodwind
Harp Before Strings|Pop, Cinematic; Strings
Cold Chapel|Cinematic, Ambient; Voice & Choir
Timber Keys|House, Chillout; Bells & Mallets
Window Frost|Chillout, Ambient; Bells & Mallets
Minor Palace Hit|House, Techno; Strings
Major Palace Hit|House, Pop; Strings
Open Palace Hit|Hip Hop, Techno; Strings
Eight Bit Maestro|Hip Hop, House; Strings
Hit and Hold|New Wave, Cinematic; Strings
Boardwalk Bass|Pop, Synthwave; Pure Synth
Glass Floor Bass|House, Progressive; Pure Synth
Late Train Bass|New Wave, Synthwave; Pure Synth
Reed Engine|Techno, House; Pure Synth
Tin Soldier Bass|Synthwave, New Wave; Pure Synth
Clockwork Donk|House, Techno; Plucked
Growl Cabinet|Dubstep, Drum & Bass; Pure Synth
Knuckle Funk|Disco & Funk, Pop; Plucked
Diver Sequence|Trance, Techno; Pure Synth
Ice Cream Van|Pop, Chillout; Bells & Mallets
Temple Steps|Ambient, Cinematic; Bells & Mallets
Morning Tubes|New Wave, Chillout; Bells & Mallets
Crystal House Keys|House, Pop; Piano & Keys
Sleigh Path|Trance, Chillout; Bells & Mallets
Marble Run|Trance, Progressive; Plucked
Neon Chime Pad|Ambient, Synthwave; Bells & Mallets
Bell Tower Stab|Techno, House; Bells & Mallets
Satellite Song|Trance, Progressive; Bells & Mallets
Paper Fleet|Ambient, New Wave; Pure Synth
Traveling Light|Trance, Ambient; Pure Synth
Ghost Elevator|New Wave, Techno; Pure Synth
Folded Steel Bass|Drum & Bass, Techno; Pure Synth
Cathedral Circuit|Cinematic, Ambient; Organ
Data Rain|Techno, Trance; Plucked
Almost Speaking|Trance, House; Voice & Choir
Scanner Pluck|Trance, Progressive; Plucked
Broken Escalator|House, Techno; Pure Synth
Blue Motion Bass|Pop, House; Pure Synth
Prism Choir|Ambient, Cinematic; Voice & Choir
Night Scan|Ambient, Techno; Pure Synth
Crystal Avenue|House, Pop; Piano & Keys
Chrome Piano Club|House, Trance; Piano & Keys
Polar Choir|Ambient, Cinematic; Voice & Choir
Mirror Strings|Trance, New Wave; Strings
Silver Shuttle|Trance, Progressive; Plucked
Hot Ice Stab|House, Hardstyle; Pure Synth
Radiant Field|Trance, Progressive; Pure Synth
Sugar Glass Lead|Trance, Pop; Pure Synth
Prismatic Pluck|Trance, Progressive; Plucked
Heavy Weather Front|Cinematic, Ambient; Pure Synth
Reed Shore|Chillout, New Wave; Woodwind
Winter Palace|Cinematic, Ambient; Bells & Mallets
Choir Behind Glass|Cinematic, New Wave; Voice & Choir
Metal Rain Dance|Techno, Trance; Bells & Mallets
Breath of the Valley|Ambient, Cinematic; Voice & Choir
Driftwood Keys|Chillout, Ambient; Bells & Mallets
First Light Film|Cinematic, Ambient; Strings
Bowed Ice|Cinematic, Ambient; Strings
"""
TAGS = dict(l.split('|') for l in _T.strip().splitlines())
