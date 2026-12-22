"""Writes ui/FontData.h from the two font files in ui/fonts/, as they come from IBM (SIL Open Font License, ui/fonts/OFL.txt).

    python3 tools/font_113.py

The bytes are kept as 64-bit numbers, low byte first, which every system the plugins run on reads back in order.
"""
import struct
out = ['// The window\'s typeface, IBM Plex Sans Condensed, inside the plugin (tools/font_113.py; SIL Open Font License, ui/fonts/OFL.txt).', '#pragma once', '#include <cstddef>', '#include <cstdint>', '']
for name in ('Medium', 'SemiBold'):
    d = open(f'ui/fonts/IBMPlexSansCondensed-{name}.ttf', 'rb').read(); n = len(d); d += b'\0' * (-n % 8); v = struct.unpack(f'<{len(d) // 8}Q', d)
    out.append(f'inline constexpr size_t kFont{name}Size = {n};\ninline const uint64_t kFont{name}[] = {{')
    out += [','.join(f'0x{x:x}' for x in v[i:i + 12]) + ',' for i in range(0, len(v), 12)]; out.append('};')
open('ui/FontData.h', 'w').write('\n'.join(out) + '\n')
