import sys
 #Генерирует входной файл для воспроизведения худшего случая бинарной max-кучи (heap).
  #  Принцип работы:
   # 1. Задаётся большое окно соседей (k = 500), чтобы глубина просеивания кучи log2(k) была ощутимой.
    #2. Обучающие письма (TRAIN) разбиваются на 50 последовательных групп (уровней).
    #3. В каждом письме есть целевое слово 'target' и набор уникальных слов-шумов 'noise...'.
     #  Количество лишних слов плавно убывает от 49 в начале файла до 0 в конце.
    #4. Запросы (QUERY) состоят только из одного слова 'target'.
    
    #В результате при расчёте симметрической разности первые письма в файле оказываются
    #самыми далёкими от запроса (расстояние 49), а ближе к концу файла расстояние монотонно
    #падает до 0. Массив кандидатов поступает в кучу от худших к лучшим, заставляя алгоритм
    #на каждом шаге заменять вершину кучи (replace_top) и просеивать элемент вниз (sift_down).
def generate_worst_knn(filename: str, n_train: int, n_queries: int = 20, k: int = 500):
    with open(filename, "w", encoding="utf-8") as f:
        f.write(f"K {k}\n")
        f.write("TRAIN\n")
        levels = 50
        per_level = max(1, n_train // levels)
        for idx in range(n_train):
            extra_words = max(0, levels - 1 - (idx // per_level))
            words = ["target"] + [f"noise{idx}_{w}" for w in range(extra_words)]
            f.write(f"ham || {' '.join(words)}\n")

        f.write("QUERY\n")
        for _ in range(n_queries):
            f.write("target\n")

if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    out = sys.argv[2] if len(sys.argv) > 2 else f"worst_{n}.txt"
    generate_worst_knn(out, n)
