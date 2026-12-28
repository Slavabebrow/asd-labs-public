import sys
# Гоняем по кругу 
def generate_worst_maze(filename: str, size: int):
    with open(filename, "w", encoding="utf-8") as f:
        f.write("ORDER RDLU\n")
        for r in range(size):
            row = []
            for c in range(size):
                if r == 0 and c == 0:
                    row.append("10")
                elif r == size - 1 and c == size - 1:
                    row.append("9")
                elif (r == size - 2 and c == size - 1) or (r == size - 1 and c == size - 2):
                    # Окружаем финиш стенами, чтобы оба алгоритма обошли 100% свободных клеток
                    row.append("4")
                else:
                    row.append("2")
            f.write(" ".join(row) + "\n")

if __name__ == "__main__":
    size = int(sys.argv[1]) if len(sys.argv) > 1 else 257
    out = sys.argv[2] if len(sys.argv) > 2 else f"worst_{size}.txt"
    generate_worst_maze(out, size)
