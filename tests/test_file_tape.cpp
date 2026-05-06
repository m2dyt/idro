#include <gtest/gtest.h>
#include "FileTape.hpp"
#include <filesystem>
#include <cstdio>

namespace fs = std::filesystem;

// ── Вспомогательные утилиты ──────────────────────────────────────────────

static TapeConfig noDelayCfg() { return TapeConfig{}; }

static std::string tmpPath(const std::string& name) {
    fs::create_directories("tmp_test");
    return "tmp_test/" + name;
}

// Создать файл с заданными данными и открыть как Read-ленту
static std::unique_ptr<FileTape> makeTapeFromData(
    const std::string& path,
    const std::vector<int32_t>& data,
    const TapeConfig& cfg = {})
{
    // Записываем сырые байты
    {
        FileTape t(path, TapeMode::Write, cfg);
        for (auto v : data) {
            t.write(v);
            t.shiftForward();
        }
    }
    return std::make_unique<FileTape>(path, TapeMode::Read, cfg);
}

// ── Тесты FileTape ────────────────────────────────────────────────────────

TEST(FileTapeTest, WriteAndRead)
{
    auto path = tmpPath("write_read.bin");
    const std::vector<int32_t> data = {10, 20, 30, -5, 0};

    FileTape wt(path, TapeMode::Write, noDelayCfg());
    for (auto v : data) { wt.write(v); wt.shiftForward(); }

    FileTape rt(path, TapeMode::Read, noDelayCfg());
    EXPECT_EQ(rt.size(), data.size());

    for (std::size_t i = 0; i < data.size(); ++i) {
        EXPECT_EQ(rt.read(), data[i]) << "at index " << i;
        rt.shiftForward();
    }
    EXPECT_TRUE(rt.isEnd());
}

TEST(FileTapeTest, RewindAndReread)
{
    auto path = tmpPath("rewind.bin");
    const std::vector<int32_t> data = {7, 3, 1};
    auto tape = makeTapeFromData(path, data);

    // Первое чтение
    std::vector<int32_t> first;
    while (!tape->isEnd()) { first.push_back(tape->read()); tape->shiftForward(); }

    // Перемотка и повторное чтение
    tape->rewind();
    std::vector<int32_t> second;
    while (!tape->isEnd()) { second.push_back(tape->read()); tape->shiftForward(); }

    EXPECT_EQ(first, data);
    EXPECT_EQ(second, data);
}

TEST(FileTapeTest, ShiftBackward)
{
    auto path = tmpPath("shift_back.bin");
    const std::vector<int32_t> data = {100, 200, 300};
    auto tape = makeTapeFromData(path, data);

    tape->shiftForward(); // позиция 1
    tape->shiftForward(); // позиция 2
    EXPECT_EQ(tape->read(), 300);

    tape->shiftBackward(); // позиция 1
    EXPECT_EQ(tape->read(), 200);

    tape->shiftBackward(); // позиция 0
    EXPECT_EQ(tape->read(), 100);

    // Попытка уйти перед началом — остаёмся на 0
    tape->shiftBackward();
    EXPECT_EQ(tape->read(), 100);
}

TEST(FileTapeTest, IsEndEmptyTape)
{
    auto path = tmpPath("empty.bin");
    FileTape t(path, TapeMode::Write, noDelayCfg());
    // Ничего не записывали — лента пуста
    EXPECT_EQ(t.size(), 0u);
    EXPECT_TRUE(t.isEnd());
}

TEST(FileTapeTest, SingleElement)
{
    auto path = tmpPath("single.bin");
    FileTape wt(path, TapeMode::Write, noDelayCfg());
    wt.write(42);
    wt.shiftForward();

    FileTape rt(path, TapeMode::Read, noDelayCfg());
    EXPECT_EQ(rt.size(), 1u);
    EXPECT_FALSE(rt.isEnd());
    EXPECT_EQ(rt.read(), 42);
    rt.shiftForward();
    EXPECT_TRUE(rt.isEnd());
}

TEST(FileTapeTest, NegativeValues)
{
    auto path = tmpPath("negative.bin");
    const std::vector<int32_t> data = {-1, -100, INT32_MIN, INT32_MAX, 0};
    auto tape = makeTapeFromData(path, data);

    for (auto expected : data) {
        EXPECT_EQ(tape->read(), expected);
        tape->shiftForward();
    }
}

TEST(FileTapeTest, ReadWriteMode)
{
    auto path = tmpPath("rw.bin");
    FileTape t(path, TapeMode::ReadWrite, noDelayCfg());

    t.write(1); t.shiftForward();
    t.write(2); t.shiftForward();
    t.write(3); t.shiftForward();

    t.rewind();
    EXPECT_EQ(t.size(), 3u);
    EXPECT_EQ(t.read(), 1); t.shiftForward();
    EXPECT_EQ(t.read(), 2); t.shiftForward();
    EXPECT_EQ(t.read(), 3);
}
