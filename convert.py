import os
from collections import deque
from PIL import Image

ASSETS_DIR = "assets"
CARDS_DIR = os.path.join(ASSETS_DIR, "cards")
PLAYER_DIR = os.path.join(ASSETS_DIR, "player")
OUT_DIR = "source"

BG_SIZE = (256, 192)
LOGO_MAX_W = 200
CARD_TARGET_H = 128
TRAINER_TARGET_H = 64
PLAYER_FRAME_W = 36
PLAYER_FRAME_H = 36
TREE_TARGET_H = 44
SHOP_TARGET_W = 128


def rgb_to_ds_u16(r, g, b):
    r5 = r >> 3
    g5 = g >> 3
    b5 = b >> 3
    return r5 | (g5 << 5) | (b5 << 10) | (1 << 15)


def load_with_clean_corners(path, size, threshold=28):
    img = Image.open(path).convert("RGBA")
    img = img.resize(size, Image.NEAREST)
    pixels = img.load()
    w, h = img.size

    def is_bg_black(x, y):
        r, g, b, a = pixels[x, y]
        return a < 128 or (r <= threshold and g <= threshold and b <= threshold)

    visited = set()
    queue = deque()
    for sx, sy in ((0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)):
        if is_bg_black(sx, sy):
            queue.append((sx, sy))
            visited.add((sx, sy))

    while queue:
        x, y = queue.popleft()
        pixels[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in visited:
                if is_bg_black(nx, ny):
                    visited.add((nx, ny))
                    queue.append((nx, ny))

    return img


def image_to_u16_list(img, allow_transparency=True):
    pixels = img.load()
    w, h = img.size
    data = []
    for y in range(h):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            if allow_transparency and a < 128:
                data.append(0)
            else:
                data.append(rgb_to_ds_u16(r, g, b))
    return data


def format_array(values, per_line=16):
    lines = []
    for i in range(0, len(values), per_line):
        chunk = values[i:i + per_line]
        lines.append("    " + ", ".join(f"0x{v:04X}" for v in chunk))
    return ",\n".join(lines)


def find_image(folder, base_name):
    for ext in (".png", ".jpg", ".jpeg", ".PNG", ".JPG", ".JPEG"):
        p = os.path.join(folder, base_name + ext)
        if os.path.exists(p):
            return p
    return None


def write_bg():
    path = find_image(ASSETS_DIR, "bg")
    if not path:
        raise FileNotFoundError("Missing assets/bg.png (or .jpg)")

    img = Image.open(path).convert("RGBA").resize(BG_SIZE, Image.NEAREST)
    data = image_to_u16_list(img, allow_transparency=False)

    out_path = os.path.join(OUT_DIR, "bg.h")
    with open(out_path, "w") as f:
        f.write("#ifndef BG_HEADER_GUARD\n#define BG_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"static const u16 bg_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({img.size[0]}x{img.size[1]})")


def write_sub_bg():
    path = find_image(ASSETS_DIR, "sub_bg")
    if not path:
        print("No assets/sub_bg found — skipping sub_bg.h")
        return

    img = Image.open(path).convert("RGBA").resize(BG_SIZE, Image.NEAREST)
    data = image_to_u16_list(img, allow_transparency=False)

    out_path = os.path.join(OUT_DIR, "sub_bg.h")
    with open(out_path, "w") as f:
        f.write("#ifndef SUB_BG_HEADER_GUARD\n#define SUB_BG_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"static const u16 sub_bg_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({img.size[0]}x{img.size[1]})")


def write_logo():
    path = find_image(ASSETS_DIR, "logo")
    if not path:
        raise FileNotFoundError("Missing assets/logo.png (or .jpg)")

    img = Image.open(path).convert("RGBA")
    w, h = img.size
    if w > LOGO_MAX_W:
        scale = LOGO_MAX_W / w
        w = LOGO_MAX_W
        h = max(1, int(round(h * scale)))
    img = load_with_clean_corners(path, (w, h))
    data = image_to_u16_list(img, allow_transparency=True)

    out_path = os.path.join(OUT_DIR, "logo.h")
    with open(out_path, "w") as f:
        f.write("#ifndef LOGO_HEADER_GUARD\n#define LOGO_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"#define LOGO_W {w}\n")
        f.write(f"#define LOGO_H {h}\n\n")
        f.write(f"static const u16 logo_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({w}x{h})")
def write_cards():
    cards = []
    if os.path.isdir(CARDS_DIR):
        files = sorted(
            f for f in os.listdir(CARDS_DIR)
            if f.lower().endswith((".png", ".jpg", ".jpeg"))
        )
        for fname in files:
            path = os.path.join(CARDS_DIR, fname)
            raw = Image.open(path)
            ow, oh = raw.size
            scale = CARD_TARGET_H / oh
            nw = max(1, int(round(ow * scale)))
            nh = CARD_TARGET_H
            img = load_with_clean_corners(path, (nw, nh))
            data = image_to_u16_list(img, allow_transparency=True)
            cards.append((fname, nw, nh, data))

    out_path = os.path.join(OUT_DIR, "cards.h")
    with open(out_path, "w") as f:
        f.write("#ifndef CARDS_HEADER_GUARD\n#define CARDS_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write("typedef struct {\n")
        f.write("    int w;\n")
        f.write("    int h;\n")
        f.write("    const u16* data;\n")
        f.write("} CardInfo;\n\n")

        for i, (fname, nw, nh, data) in enumerate(cards):
            f.write(f"// {fname} ({nw}x{nh})\n")
            f.write(f"static const u16 card_{i}_data[{len(data)}] = {{\n")
            f.write(format_array(data))
            f.write("\n};\n\n")

        f.write(f"#define NUM_CARDS {len(cards)}\n\n")
        f.write("static const CardInfo CARDS[NUM_CARDS > 0 ? NUM_CARDS : 1] = {\n")
        if cards:
            for i, (fname, nw, nh, _) in enumerate(cards):
                f.write(f"    {{ {nw}, {nh}, card_{i}_data }},\n")
        else:
            f.write("    { 0, 0, 0 }\n")
        f.write("};\n\n#endif\n")
    print(f"Wrote {out_path} ({len(cards)} card(s))")


def write_card_back():
    path = find_image(ASSETS_DIR, "card_back")
    if not path:
        print("No assets/card_back found — skipping card_back.h")
        return

    raw = Image.open(path)
    ow, oh = raw.size
    scale = CARD_TARGET_H / oh
    nw = max(1, int(round(ow * scale)))
    nh = CARD_TARGET_H
    img = load_with_clean_corners(path, (nw, nh))
    data = image_to_u16_list(img, allow_transparency=True)

    out_path = os.path.join(OUT_DIR, "card_back.h")
    with open(out_path, "w") as f:
        f.write("#ifndef CARD_BACK_HEADER_GUARD\n#define CARD_BACK_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"#define CARD_BACK_W {nw}\n")
        f.write(f"#define CARD_BACK_H {nh}\n\n")
        f.write(f"static const u16 card_back_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({nw}x{nh})")


def write_trainer():
    path = find_image(ASSETS_DIR, "trainer")
    if not path:
        print("No assets/trainer found — skipping trainer.h")
        return

    raw = Image.open(path)
    ow, oh = raw.size
    scale = TRAINER_TARGET_H / oh
    nw = max(1, int(round(ow * scale)))
    nh = TRAINER_TARGET_H
    img = load_with_clean_corners(path, (nw, nh))
    data = image_to_u16_list(img, allow_transparency=True)

    out_path = os.path.join(OUT_DIR, "trainer.h")
    with open(out_path, "w") as f:
        f.write("#ifndef TRAINER_HEADER_GUARD\n#define TRAINER_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"#define TRAINER_W {nw}\n")
        f.write(f"#define TRAINER_H {nh}\n\n")
        f.write(f"static const u16 trainer_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({nw}x{nh})")


def load_cropped_sprite(path, canvas_w=PLAYER_FRAME_W, canvas_h=PLAYER_FRAME_H):
    img = Image.open(path).convert("RGBA")
    w, h = img.size

    # No resizing or black flood-fill — keep native pixels and center at bottom of 36x36
    canvas = Image.new("RGBA", (canvas_w, canvas_h), (0, 0, 0, 0))
    ox = (canvas_w - w) // 2
    oy = canvas_h - h
    canvas.paste(img, (ox, oy))
    return image_to_u16_list(canvas, allow_transparency=True)

def write_player():
    if not os.path.isdir(PLAYER_DIR):
        print("No assets/player folder found — skipping player.h")
        return

    # 0=down, 1=up, 2=left, 3=right
    dirs = ["down", "up", "left", "right"]
    # (folder_name, file_prefix) -> 0=idle, 1=walk, 2=run
    modes = [("idle", "idle"), ("walking", "walk"), ("running", "run")]

    all_arrays = []
    anim_meta = {}  # (mode_idx, dir_idx) -> list of array names

    for m_idx, (folder_name, prefix_name) in enumerate(modes):
        mode_dir = os.path.join(PLAYER_DIR, folder_name)
        for d_idx, d_name in enumerate(dirs):
            names = []
            if os.path.isdir(mode_dir):
                prefix = f"{prefix_name}_{d_name}"
                matches = sorted(
                    f for f in os.listdir(mode_dir)
                    if f.lower().endswith(".png") and f.lower().startswith(prefix)
                )
                for fname in matches:
                    full_path = os.path.join(mode_dir, fname)
                    arr_name = f"pl_{prefix_name}_{d_name}_{len(names)}"
                    data = load_cropped_sprite(full_path, PLAYER_FRAME_W, PLAYER_FRAME_H)
                    all_arrays.append((arr_name, data))
                    names.append(arr_name)
            anim_meta[(m_idx, d_idx)] = names

    out_path = os.path.join(OUT_DIR, "player.h")
    with open(out_path, "w") as f:
        f.write("#ifndef PLAYER_HEADER_GUARD\n#define PLAYER_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"#define PLAYER_W {PLAYER_FRAME_W}\n")
        f.write(f"#define PLAYER_H {PLAYER_FRAME_H}\n")
        f.write(f"#define PLAYER_MODES {len(modes)}\n")
        f.write("#define PLAYER_DIRS 4\n\n")

        for arr_name, data in all_arrays:
            f.write(f"static const u16 {arr_name}[{len(data)}] = {{\n")
            f.write(format_array(data))
            f.write("\n};\n\n")

        for m_idx, (_, prefix_name) in enumerate(modes):
            for d_idx, d_name in enumerate(dirs):
                names = anim_meta[(m_idx, d_idx)]
                if not names:
                    fallback = anim_meta[(0, d_idx)]
                    names = fallback if fallback else ["0"]
                f.write(f"static const u16* pl_list_{prefix_name}_{d_name}[] = {{ {', '.join(names)} }};\n")
        f.write("\n")

        f.write("typedef struct {\n")
        f.write("    const u16** frames;\n")
        f.write("    int count;\n")
        f.write("} PlayerAnim;\n\n")

        f.write("static const PlayerAnim PLAYER_ANIMS[PLAYER_MODES][PLAYER_DIRS] = {\n")
        for m_idx, (_, prefix_name) in enumerate(modes):
            f.write("    {\n")
            for d_idx, d_name in enumerate(dirs):
                names = anim_meta[(m_idx, d_idx)]
                count = len(names) if names else max(1, len(anim_meta[(0, d_idx)]))
                f.write(f"        {{ pl_list_{prefix_name}_{d_name}, {count} }},\n")
            f.write("    },\n")
        f.write("};\n\n#endif\n")

    print(f"Wrote {out_path} ({len(all_arrays)} sprites loaded; canvas {PLAYER_FRAME_W}x{PLAYER_FRAME_H})")

def write_tree():
    path = find_image(ASSETS_DIR, "tree")
    if not path:
        print("No assets/tree found — skipping tree.h")
        return

    raw = Image.open(path)
    ow, oh = raw.size
    scale = TREE_TARGET_H / oh
    nw = max(1, int(round(ow * scale)))
    nh = TREE_TARGET_H
    img = load_with_clean_corners(path, (nw, nh))
    data = image_to_u16_list(img, allow_transparency=True)

    out_path = os.path.join(OUT_DIR, "tree.h")
    with open(out_path, "w") as f:
        f.write("#ifndef TREE_HEADER_GUARD\n#define TREE_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"#define TREE_W {nw}\n")
        f.write(f"#define TREE_H {nh}\n\n")
        f.write(f"static const u16 tree_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({nw}x{nh})")


def write_shop():
    path = find_image(ASSETS_DIR, "shop")
    if not path:
        print("No assets/shop found — skipping shop.h")
        return

    raw = Image.open(path)
    ow, oh = raw.size
    scale = SHOP_TARGET_W / ow
    nw = SHOP_TARGET_W
    nh = max(1, int(round(oh * scale)))
    img = load_with_clean_corners(path, (nw, nh))
    data = image_to_u16_list(img, allow_transparency=True)

    out_path = os.path.join(OUT_DIR, "shop.h")
    with open(out_path, "w") as f:
        f.write("#ifndef SHOP_HEADER_GUARD\n#define SHOP_HEADER_GUARD\n\n")
        f.write("#include <nds.h>\n\n")
        f.write(f"#define SHOP_W {nw}\n")
        f.write(f"#define SHOP_H {nh}\n\n")
        f.write(f"static const u16 shop_data[{len(data)}] = {{\n")
        f.write(format_array(data))
        f.write("\n};\n\n#endif\n")
    print(f"Wrote {out_path} ({nw}x{nh})")


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    write_bg()
    write_sub_bg()
    write_logo()
    write_cards()
    write_card_back()
    write_trainer()
    write_player()
    write_tree()
    write_shop()


if __name__ == "__main__":
    main()
# --- Terrain Tiles Converter (assets/terrain/*.png -> source/terrain.h) ---
import os
from PIL import Image

TERRAIN_DIR = "assets/terrain"
TERRAIN_NAMES = [
    "grass_1", "grass_2", "flower_1",
    "sand_1", "sand_2", "sand_3", "sand_4", "sand_5", "sand_6", "sand_7", "sand_8", "sand_9",
    "water_1", "shore_top", "shore_bottom", "shore_left", "shore_right",
    "rock_ground", "boulder", "cliff_top", "cliff_face",
    "ledge_left", "ledge_mid", "ledge_right",
    "fence_h", "fence_v", "fence_post",
]

def _t_rgb15(r, g, b):
    return (1 << 15) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)

def convert_terrain():
    out = [
        "#ifndef TERRAIN_HEADER_H",
        "#define TERRAIN_HEADER_H",
        "#include <nds.h>",
        "",
        "#define TERRAIN_W 16",
        "#define TERRAIN_H 16",
        f"#define NUM_TERRAIN {len(TERRAIN_NAMES)}",
        "",
    ]

    for name in TERRAIN_NAMES:
        path = os.path.join(TERRAIN_DIR, f"{name}.png")
        img = Image.open(path).convert("RGBA").resize((16, 16), Image.NEAREST)
        pixels = list(img.getdata())
        out.append(f"static const u16 terrain_{name}[256] = {{")
        row = []
        for r, g, b, a in pixels:
            row.append("0x0000" if a < 128 else f"0x{_t_rgb15(r, g, b):04X}")
            if len(row) == 16:
                out.append("    " + ", ".join(row) + ",")
                row = []
        out.append("};")
        out.append("")

    out.append("static const u16* const TERRAIN_TILES[NUM_TERRAIN] = {")
    for name in TERRAIN_NAMES:
        out.append(f"    terrain_{name},")
    out.append("};")
    out.append("")
    out.append("#endif")

    os.makedirs("source", exist_ok=True)
    with open("source/terrain.h", "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"Generated source/terrain.h ({len(TERRAIN_NAMES)} tiles)")

convert_terrain()
