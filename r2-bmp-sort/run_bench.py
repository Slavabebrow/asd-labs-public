import subprocess, random, struct, statistics, math, os

sizes = [
    (128, 128),    # 16 384
    (256, 128),    # 32 768
    (256, 256),    # 65 536
    (512, 256),    # 131 072
    (512, 512),    # 262 144
    (1024, 512),   # 524 288
]

os.makedirs("bench_tmp", exist_ok=True)

def make_bmp(path, w, h):
    row_stride = ((w * 3 + 3) // 4) * 4
    pixel_size = row_stride * h
    file_size = 54 + pixel_size
    header = struct.pack('<2sIHHI', b'BM', file_size, 0, 0, 54)
    info = struct.pack('<IiiHHIIiiII', 40, w, h, 1, 24, 0, pixel_size, 0, 0, 0, 0)
    with open(path, 'wb') as f:
        f.write(header + info + os.urandom(pixel_size))

print(f"{'N':>10} | {'Медиана (мс)':>12} | {'Мин–Макс (мс)':>16} | {'t / (N log2 N)':>15}")
print("-" * 62)

for w, h in sizes:
    n = w * h
    bmp_path = f"bench_tmp/img_{n}.bmp"
    keys_path = f"bench_tmp/keys_{n}.txt"
    out_path = f"bench_tmp/out_{n}.bmp"
    
    make_bmp(bmp_path, w, h)
    keys = [str(random.randint(0, n // 8)) for _ in range(n)]
    with open(keys_path, 'w') as f:
        f.write(f"{n}\n" + "\n".join(keys) + "\n")
    
    runs = []
    for _ in range(7):
        res = subprocess.check_output([
            r".\my-stak\restore.exe", "--bmp", bmp_path, "--keys", keys_path, "--out", out_path, "--bench", "1"
        ], text=True).strip()
        runs.append(float(res))
    
    med = statistics.median(runs)
    norm = (med * 1e6) / (n * math.log2(n)) # наносекунды на N log2 N
    print(f"{n:10d} | {med:12.3f} | {min(runs):6.3f} - {max(runs):6.3f} | {norm:15.3f}")
