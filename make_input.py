# Создаём входную ленту с случайными числами
import struct, random

random.seed(777)
numbers = [random.randint(-100, 100) for _ in range(12)]

print("=== ВХОДНАЯ ЛЕНТА ===")
print(f"Чисел: {len(numbers)}")
print(f"Числа: {numbers}")
print(f"Ожидаемый результат: {sorted(numbers)}")

# Записываем в бинарный файл (каждое число = 4 байта)
with open("input.bin", "wb") as f:
    f.write(struct.pack(f"{len(numbers)}i", *numbers))

print(f"\nФайл input.bin создан ({len(numbers) * 4} байт)")
