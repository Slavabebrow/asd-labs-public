import argparse

def generate_worst_log(n: int, out_path: str) -> None:
    # Вся первая половина файла (n // 2 строк) — это вход одного и того же пользователя singleuser,
    # а вторая половина — его выход. Все активные узлы попадают в один бакет unordered_multimap
    # под одним ключом, поэтому каждый LOGOUT вынужден линейно сканировать всю цепочку equal_range,
    # превращая линейную сложность O(N) в квадратичную O(N^2).
    half = n // 2
    lines = [f"LOGIN singleuser {100 + i}" for i in range(half)]
    lines.extend(f"LOGOUT singleuser {100 + half + i}" for i in range(half))

    with open(out_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description="Генератор худшего случая для MyFindList (коллизия одного ключа)")
    p.add_argument("n", type=int, help="Общее количество событий (чётное число)")
    p.add_argument("out_path", help="Путь к выходному файлу журнала")
    args = p.parse_args()
    generate_worst_log(args.n, args.out_path)
