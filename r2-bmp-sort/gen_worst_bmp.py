import argparse
import struct


def generate_worst_case(width: int, height: int, bmp_out: str, keys_out: str) -> None:
    # Вычисляем общее число пикселей и длину строки с учётом выравнивания до 4 байт
    n = width * height
    row_stride = ((width * 3 + 3) // 4) * 4
    pixel_bytes = row_stride * height
    file_size = 54 + pixel_bytes

    # Собираем стандартные заголовки 24-битного BMP (14 байт FILEHEADER + 40 байт INFOHEADER)
    file_header = struct.pack("<2sIHHI", b"BM", file_size, 0, 0, 54)
    info_header = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 24, 0, pixel_bytes, 0, 0, 0, 0)

    # Записываем заголовки и пустой пиксельный массив нужного размера
    with open(bmp_out, "wb") as f_bmp:
        f_bmp.write(file_header)
        f_bmp.write(info_header)
        f_bmp.write(b"\x00" * pixel_bytes)

    # Записываем ключи строго по возрастанию (0, 1, ..., n-1):
    # для QuickSort с первым опорным элементом это худший случай — каждый шаг отсекает
    # всего по 1 элементу, и время работы деградирует с O(N log N) до O(N^2)
    with open(keys_out, "w", encoding="utf-8") as f_keys:
        f_keys.write(f"{n}\n" + "\n".join(str(i) for i in range(n)) + "\n")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("width", type=int)
    p.add_argument("height", type=int)
    p.add_argument("bmp_out")
    p.add_argument("keys_out")
    a = p.parse_args()
    generate_worst_case(a.width, a.height, a.bmp_out, a.keys_out)
