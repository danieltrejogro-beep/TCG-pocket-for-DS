import glob
import os
from PIL import Image


def to_rgb15(r, g, b, a):
    if a < 128:
        return 0
    return (1 << 15) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)


def export_header(img_path, out_path, name, max_w, max_h):
    img = Image.open(img_path).convert("RGBA")
    img.thumbnail((max_w, max_h), Image.NEAREST)
    w, h = img.size
    pixels = list(img.getdata())

    with open(out_path, "w") as f:
        f.write("#pragma once\n#include <nds.h>\n\n")
        f.write(f"#define {name.upper()}_W {w}\n")
        f.write(f"#define {name.upper()}_H {h}\n\n")
        f.write(f"static const u16 {name}_data[{w * h}] = {{\n")
        vals = [f"0x{to_rgb15(r, g, b, a):04X}" for (r, g, b, a) in pixels]
        for i in range(0, len(vals), 12):
            f.write("    " + ", ".join(vals[i : i + 12]) + ",\n")
        f.write("};\n")


os.makedirs("source", exist_ok=True)

# Convert the logo
if os.path.exists("assets/logo.png"):
    export_header("assets/logo.png", "source/logo.h", "logo", 220, 100)

# Convert the background
if os.path.exists("assets/bg.png"):
    export_header("assets/bg.png", "source/bg.h", "bg", 256, 192)
elif os.path.exists("assets/bg.jpg"):
    export_header("assets/bg.jpg", "source/bg.h", "bg", 256, 192)

# Auto-convert every card inside assets/cards/
card_files = sorted(
    glob.glob("assets/cards/*.png") + glob.glob("assets/cards/*.jpg")
)
includes = []
entries = []

for path in card_files:
    base = os.path.splitext(os.path.basename(path))[0]
    safe = "card_" + base.replace("-", "_").replace(" ", "_")
    export_header(path, f"source/{safe}.h", safe, 110, 154)
    includes.append(f'#include "{safe}.h"')
    entries.append(
        f'    {{ "{base}", {safe}_data, {safe.upper()}_W, {safe.upper()}_H }}'
    )

with open("source/cards.h", "w") as f:
    f.write("#pragma once\n#include <nds.h>\n")
    for inc in includes:
        f.write(inc + "\n")
    f.write("\ntypedef struct {\n")
    f.write("    const char* name;\n")
    f.write("    const u16* data;\n")
    f.write("    int w;\n")
    f.write("    int h;\n")
    f.write("} CardInfo;\n\n")
    f.write(f"#define NUM_CARDS {len(entries)}\n\n")
    f.write("static const CardInfo CARDS[NUM_CARDS] = {\n")
    for e in entries:
        f.write(e + ",\n")
    f.write("};\n")
