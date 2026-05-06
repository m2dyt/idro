# Читаем выходную ленту и проверяем результат
import struct

try:
    with open("output.bin", "rb") as f:
        raw = f.read()

    count = len(raw) // 4
    numbers = list(struct.unpack(f"{count}i", raw))

    print("=== ВЫХОДНАЯ ЛЕНТА ===")
    print(f"Чисел: {count}")
    print(f"Числа: {numbers}")
    print()

    if numbers == sorted(numbers):
        print("УСПЕХ! Числа отсортированы правильно!")
    else:
        print("ОШИБКА! Числа не отсортированы.")
        print(f"Ожидалось: {sorted(numbers)}")

except FileNotFoundError:
    print("❌ Файл output.bin не найден. Сначала запустите программу!")
