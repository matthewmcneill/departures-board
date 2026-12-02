<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# Images: copies of the legacy bitmaps

`gadeclogo.xbm` is Gadec's logo, copied from `gadeclogo_bits` in
`modules/displayManager/gfx/xbmgfx.h`, which stays the source of truth (`<xbm src>` reads
only files inside the project). **Refresh** it after the logo changes, from the repository
root:

```bash
python3 - <<'PY'
import re
s = open('modules/displayManager/gfx/xbmgfx.h').read()
v = re.findall(r'0x[0-9A-Fa-f]{2}', re.search(r'gadeclogo_bits\[\]\s*PROGMEM\s*=\s*\{(.*?)\};', s, re.S).group(1))
rows = [', '.join(v[i:i + 12]) for i in range(0, len(v), 12)]
open('uidesign/u8g2gl/assets/gadeclogo.xbm', 'w').write(
    '#define gadeclogo_width 94\n#define gadeclogo_height 40\nstatic unsigned char gadeclogo_bits[] = {\n   '
    + ',\n   '.join(rows) + ' };\n')
PY
```
