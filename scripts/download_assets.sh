#!/usr/bin/env bash
set -euo pipefail

CACHE_DIR="${ASSETS_CACHE:-/www/Ue5/assets_cache}"
mkdir -p "${CACHE_DIR}/weapons" "${CACHE_DIR}/audio" "${CACHE_DIR}/env" "${CACHE_DIR}/textures"

dl() {
  local url="$1"
  local out="$2"
  if [ ! -s "${out}" ]; then
    echo "Downloading $(basename "${out}")..."
    curl -fL --retry 3 --retry-delay 2 -sS "${url}" -o "${out}.tmp" && mv "${out}.tmp" "${out}"
  fi
}

# 1. Real 3D Gun Models (CC0 from Touhid-HZ/shooter-asset-library)
BASE_LIB="https://raw.githubusercontent.com/Touhid-HZ/shooter-asset-library/main"
dl "${BASE_LIB}/assets/weapons/q-guns50-assaultrifle-1.glb"    "${CACHE_DIR}/weapons/SM_M416.glb"
dl "${BASE_LIB}/assets/weapons/q-guns50-assaultrifle2-1.glb"   "${CACHE_DIR}/weapons/SM_AKM.glb"
dl "${BASE_LIB}/assets/weapons/q-guns50-submachinegun-1.glb"   "${CACHE_DIR}/weapons/SM_UMP45.glb"
dl "${BASE_LIB}/assets/weapons/q-guns50-sniperrifle-1.glb"     "${CACHE_DIR}/weapons/SM_K98k.glb"
dl "${BASE_LIB}/assets/weapons/q-guns50-shotgun-1.glb"         "${CACHE_DIR}/weapons/SM_S1897.glb"

# 2. Real Recorded Firearm & Footstep SFX (CC0)
BASE_SFX="https://raw.githubusercontent.com/buddingmonkey/FreeFirearmsSFXLibrary/main"
dl "${BASE_SFX}/Prepared%20SFX/AR-15/D_24P.wav"               "${CACHE_DIR}/audio/SFX_M416.wav"
dl "${BASE_SFX}/Prepared%20SFX/AK-47/C_27P.wav"               "${CACHE_DIR}/audio/SFX_AKM.wav"
dl "${BASE_SFX}/Prepared%20SFX/Carl%20Gustav%20M45/G_20P.wav" "${CACHE_DIR}/audio/SFX_UMP45.wav"
dl "${BASE_SFX}/Prepared%20SFX/Mosin%20Nagant/M_21P.wav"      "${CACHE_DIR}/audio/SFX_K98k.wav"
dl "${BASE_SFX}/Prepared%20SFX/Mossberg/N_26P.wav"            "${CACHE_DIR}/audio/SFX_S1897.wav"
dl "${BASE_SFX}/Prepared%20SFX/AR-15/D_32P.wav"               "${CACHE_DIR}/audio/SFX_Reload.wav"

BASE_STEP="https://raw.githubusercontent.com/petroulacl/fps-asset-kit/main/sfx/footsteps/Fantozzi-footsteps/ogg"
dl "${BASE_STEP}/Fantozzi-SandL1.ogg"                          "${CACHE_DIR}/audio/SFX_StepSand.ogg"
dl "${BASE_STEP}/Fantozzi-StoneL1.ogg"                         "${CACHE_DIR}/audio/SFX_StepStone.ogg"

# 3. Lightweight 60-FPS Mobile Environment Models (CC0 Shooter Asset Library)
dl "${BASE_LIB}/assets/nature/k-nature-tree-detailed.glb"          "${CACHE_DIR}/env/SM_PineTree.glb"
dl "${BASE_LIB}/assets/nature/k-nature-tree-oak.glb"               "${CACHE_DIR}/env/SM_OakTree.glb"
dl "${BASE_LIB}/assets/nature/k-nature-tree-palmdetailedtall.glb"  "${CACHE_DIR}/env/SM_PalmTree.glb"
dl "${BASE_LIB}/assets/nature/k-mini-forest-rocks-low.glb"         "${CACHE_DIR}/env/SM_IslandRock.glb"
dl "${BASE_LIB}/assets/props/k-prototype-crate.glb"                "${CACHE_DIR}/env/SM_WoodenCrate.glb" || dl "https://dl.polyhaven.org/file/ph-assets/Models/fbx/1k/wooden_crate_01/wooden_crate_01_1k.fbx" "${CACHE_DIR}/env/SM_WoodenCrate.fbx"
dl "${BASE_LIB}/assets/vehicles/k-car-suv.glb"                     "${CACHE_DIR}/env/SM_SUV.glb"
dl "${BASE_LIB}/assets/vehicles/k-car-truck.glb"                   "${CACHE_DIR}/env/SM_Truck.glb"

# 4. Real 1K PBR Textures (CC0 Poly Haven)
BASE_TEX="https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k"
dl "${BASE_TEX}/aerial_grass_rock/aerial_grass_rock_diff_1k.jpg"   "${CACHE_DIR}/textures/T_Grass_D.jpg"
dl "${BASE_TEX}/aerial_grass_rock/aerial_grass_rock_nor_gl_1k.jpg" "${CACHE_DIR}/textures/T_Grass_N.jpg"
dl "${BASE_TEX}/aerial_grass_rock/aerial_grass_rock_rough_1k.jpg"  "${CACHE_DIR}/textures/T_Grass_R.jpg"

dl "${BASE_TEX}/asphalt_03/asphalt_03_diff_1k.jpg"                 "${CACHE_DIR}/textures/T_Asphalt_D.jpg"
dl "${BASE_TEX}/asphalt_03/asphalt_03_nor_gl_1k.jpg"               "${CACHE_DIR}/textures/T_Asphalt_N.jpg"
dl "${BASE_TEX}/asphalt_03/asphalt_03_rough_1k.jpg"                "${CACHE_DIR}/textures/T_Asphalt_R.jpg"

dl "${BASE_TEX}/concrete_wall_001/concrete_wall_001_diff_1k.jpg"   "${CACHE_DIR}/textures/T_Concrete_D.jpg"
dl "${BASE_TEX}/concrete_wall_001/concrete_wall_001_nor_gl_1k.jpg" "${CACHE_DIR}/textures/T_Concrete_N.jpg"
dl "${BASE_TEX}/concrete_wall_001/concrete_wall_001_rough_1k.jpg"  "${CACHE_DIR}/textures/T_Concrete_R.jpg"

dl "${BASE_TEX}/wood_planks/wood_planks_diff_1k.jpg"               "${CACHE_DIR}/textures/T_Wood_D.jpg"
dl "${BASE_TEX}/wood_planks/wood_planks_nor_gl_1k.jpg"             "${CACHE_DIR}/textures/T_Wood_N.jpg"
dl "${BASE_TEX}/wood_planks/wood_planks_rough_1k.jpg"              "${CACHE_DIR}/textures/T_Wood_R.jpg"

# 5. Generate Tactical Camo & Muzzle Flash Starburst PNGs
python3 - "${CACHE_DIR}/textures" <<'PYEOF'
import os, sys, struct, zlib, math, random

def write_png(path, w, h, rgba_bytes):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        raw.extend(rgba_bytes[y*w*4:(y+1)*w*4])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 6)))
        f.write(chunk(b"IEND", b""))

out_dir = sys.argv[1]

# Camo 256x256
camo_path = os.path.join(out_dir, "T_Camo_D.png")
if not os.path.exists(camo_path):
    W = 256
    buf = bytearray(W * W * 4)
    palette = [(48, 56, 38), (74, 82, 54), (34, 38, 28), (96, 90, 66)]
    random.seed(42)
    blobs = [(random.randint(0, W), random.randint(0, W), random.randint(14, 42), palette[i % 4]) for i in range(95)]
    for y in range(W):
        for x in range(W):
            col = palette[0]
            for bx, by, br, bc in blobs:
                dx = min(abs(x - bx), W - abs(x - bx))
                dy = min(abs(y - by), W - abs(y - by))
                if dx*dx + dy*dy < br*br:
                    col = bc
            idx = (y * W + x) * 4
            buf[idx], buf[idx+1], buf[idx+2], buf[idx+3] = col[0], col[1], col[2], 255
    write_png(camo_path, W, W, buf)

# Muzzle flash starburst 128x128
flash_path = os.path.join(out_dir, "T_MuzzleFlash.png")
if not os.path.exists(flash_path):
    W = 128
    buf = bytearray(W * W * 4)
    for y in range(W):
        for x in range(W):
            nx = (x - W * 0.5) / (W * 0.5)
            ny = (y - W * 0.5) / (W * 0.5)
            r = math.sqrt(nx*nx + ny*ny)
            ang = math.atan2(ny, nx)
            rays = 0.55 + 0.45 * abs(math.cos(ang * 4.0))
            a = max(0.0, 1.0 - r / rays) ** 1.8
            idx = (y * W + x) * 4
            buf[idx]   = int(min(255, 255 * a))
            buf[idx+1] = int(min(255, 190 * (a ** 0.8)))
            buf[idx+2] = int(min(255, 70 * (a ** 1.4)))
            buf[idx+3] = int(min(255, 255 * a))
    write_png(flash_path, W, W, buf)
PYEOF

echo "=== All CC0 assets cached in ${CACHE_DIR} ==="
