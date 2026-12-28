import sys

def generate_worst_case(filename: str, n: int, k: int = 500):
    with open(filename, "wb") as f:
        f.write(b"SIGNATURES\n")
        for length in range(1, k + 1):
            f.write(b"a" * length + b"\n")
        f.write(b"DATA\n")
        f.write(b"a" * n)

if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 640000
    k = int(sys.argv[2]) if len(sys.argv) > 2 else 500
    out = sys.argv[3] if len(sys.argv) > 3 else "worst_case.txt"
    generate_worst_case(out, n, k)
