import sys

def generate_collisions(n: int) -> list[str]:
    blocks_count = 1
    while (1 << blocks_count) < n:
        blocks_count += 1

    keys = []
    for mask in range(n):
        parts = ["B@" if (mask >> bit) & 1 else "Aa" for bit in range(blocks_count)]
        keys.append("".join(parts))
    return keys

if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1000
    for k in generate_collisions(n):
        print(k)
