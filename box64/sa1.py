"""Private Winlator experiment on top of the unmodified Box64 0.4.4 tag."""
from pathlib import Path
import sys
p = Path(sys.argv[1])
src = p.read_text()
needle = """                } else
                    MOV32w(ret, tmp);
                if(!rex.seg)
                    switch(lock) {"""
assert src.count(needle) == 1
body = """                } else if (!rex.seg && !lock && !s && unscaled && tmp > 0xffff
                        && (mask == 0 || mask == 1 || mask == 3 || mask == 7 || mask == 15)
                        && absmax == 4095 * (mask + 1)
                        && (tmp & 0xffff) != 0 && (tmp & 0xffff) <= absmax && !(tmp & mask)) {
                    // SA1: x86-32 direct disp32. Let the following scaled
                    // memory instruction carry the low half of the address.
                    // Exclude segmented, locked, paired and address-only uses.
                    MOVZw_LSL(ret, ((uint32_t)tmp >> 16), 16);
                    *fixaddress = tmp & 0xffff;
                } else
                    MOV32w(ret, tmp);
                if(!rex.seg)
                    switch(lock) {"""
p.write_text(src.replace(needle, body))
