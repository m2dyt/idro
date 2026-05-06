#include <gtest/gtest.h>
#include "FileTape.hpp"
#include "TapeSorter.hpp"
#include <filesystem>
#include <algorithm>
#include <random>

namespace fs = std::filesystem;

// ── Вспомогательные утилиты ──────────────────────────────────────────────

static TapeConfig noDelayCfg() { return TapeConfig{}; }

static std::string tmpPath(const std::string& name) {
    fs::create_directories("tmp_sort_test");
    return "tmp_sort_test/" + name;
}

// Записать вектор в бинарный файл и вернуть открытую Read-ленту
static std::unique_ptr<FileTape> writeInputTape(
    const std::string& path,
    const std::vector<int32_t>& data)
{
    {
        FileTape t(path, TapeMode::Write, noDelayCfg());
        for (auto v : data) { t.write(v); t.shiftForward(); }
    }
    return std::make_unique<FileTape>(path, TapeMode::Read, noDelayCfg());
}

// Прочитать все элементы из ленты в вектор
static std::vector<int32_t> readAllFromTape(ITape& tape) {
    tape.rewind();
    std::vector<int32_t> result;
    while (!tape.isEnd()) {
        result.push_back(tape.read());
        tape.shiftForward();
    }
    return result;
}

// Фабрика временных лент
static auto makeFactory(const TapeConfig& cfg = noDelayCfg()) {
    return [cfg](const std::string& path) -> std::unique_ptr<ITape> {
        return std::make_unique<FileTape>(path, TapeMode::ReadWrite, cfg);
    };
}

// Запустить сортировку и вернуть результат
static std::vector<int32_t> runSort(
    const std::string& testId,
    const std::vector<int32_t>& input,
    std::size_t chunkSize)
{
    auto inPath  = tmpPath(testId + "_in.bin");
    auto outPath = tmpPath(testId + "_out.bin");
    auto tmpDir  = "tmp_sort_test/" + testId;
    fs::create_directories(tmpDir);

    auto inTape  = writeInputTape(inPath, input);
    FileTape outTape(outPath, TapeMode::Write, noDelayCfg());

    TapeSorter sorter(*inTape, outTape, chunkSize, tmpDir, makeFactory());
    sorter.sort();

    FileTape readOut(outPath, TapeMode::Read, noDelayCfg());
    return readAllFromTape(readOut);
}

// ── Тесты TapeSorter ─────────────────────────────────────────────────────

// Входные данные меньше chunkSize — сортировка целиком в памяти
TEST(TapeSorterTest, SmallArray_FitsInMemory)
{
    std::vector<int32_t> input = {5, 3, 1, 4, 2};
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    auto result = runSort("small_fits", input, /*chunkSize=*/10);
    EXPECT_EQ(result, expected);
}

// Входные данные больше chunkSize — требуется внешняя сортировка
TEST(TapeSorterTest, LargeArray_RequiresMerge)
{
    std::vector<int32_t> input = {9, 7, 5, 3, 1, 8, 6, 4, 2, 0};
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    // chunkSize=3: потребуется несколько проходов слияния
    auto result = runSort("large_merge", input, /*chunkSize=*/3);
    EXPECT_EQ(result, expected);
}

// Уже отсортированный массив
TEST(TapeSorterTest, AlreadySorted)
{
    std::vector<int32_t> input = {1, 2, 3, 4, 5, 6};
    auto result = runSort("sorted", input, /*chunkSize=*/2);
    EXPECT_EQ(result, input);
}

// Обратный порядок
TEST(TapeSorterTest, ReverseOrder)
{
    std::vector<int32_t> input = {6, 5, 4, 3, 2, 1};
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    auto result = runSort("reverse", input, /*chunkSize=*/2);
    EXPECT_EQ(result, expected);
}

// Массив с дублирующимися элементами
TEST(TapeSorterTest, DuplicateValues)
{
    std::vector<int32_t> input = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5};
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    auto result = runSort("duplicates", input, /*chunkSize=*/4);
    EXPECT_EQ(result, expected);
}

// Один элемент
TEST(TapeSorterTest, SingleElement)
{
    std::vector<int32_t> input = {42};
    auto result = runSort("single", input, /*chunkSize=*/1);
    EXPECT_EQ(result, input);
}

// Пустая лента
TEST(TapeSorterTest, EmptyTape)
{
    std::vector<int32_t> input = {};
    auto result = runSort("empty", input, /*chunkSize=*/4);
    EXPECT_EQ(result, input);
}

// Отрицательные значения
TEST(TapeSorterTest, NegativeValues)
{
    std::vector<int32_t> input = {-3, -1, -4, -1, -5, -9, 2, 6};
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    auto result = runSort("negative", input, /*chunkSize=*/3);
    EXPECT_EQ(result, expected);
}

// chunkSize == 1 — максимальный стресс для внешней сортировки
TEST(TapeSorterTest, ChunkSizeOne)
{
    std::vector<int32_t> input = {4, 2, 7, 1, 9, 3};
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    auto result = runSort("chunk1", input, /*chunkSize=*/1);
    EXPECT_EQ(result, expected);
}

// Большой случайный массив
TEST(TapeSorterTest, LargeRandom)
{
    const std::size_t N = 1000;
    const std::size_t CHUNK = 64;

    std::mt19937 rng(12345);
    std::uniform_int_distribution<int32_t> dist(INT32_MIN, INT32_MAX);

    std::vector<int32_t> input(N);
    std::generate(input.begin(), input.end(), [&]{ return dist(rng); });

    auto expected = input;
    std::sort(expected.begin(), expected.end());

    auto result = runSort("large_random", input, CHUNK);
    EXPECT_EQ(result, expected);
}
