from PIL import Image
import os

def to_rgb15(r, g, b, a):
    if a < 128:
        return 0  # transparent
    r5 = r >> 3
    g5 = g >> 3
    b5 = b >> 3
    return (1 << 15) | (b5 << 10) | (g5 << 5) | r5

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
            f.write("    " + ", ".join(vals[i:i+12]) + ",\n")
        f.write("};\n")

os.makedirs("source", exist_ok=True)
if os.path.exists("assets/logo.png"):
    export_header("assets/logo.png", "source/logo.h", "logo", 220, 100)
# Convert the background
if os.path.exists("assets/bg.png"):
    export_header("assets/bg.png", "source/bg.h", "bg", 256, 192)
elif os.path.exists("assets/bg.jpg"):
    export_header("assets/bg.jpg", "source/bg.h", "bg", 256, 192)

    
