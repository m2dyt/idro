#include "FileTape.hpp"
#include <chrono>
#include <thread>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Вспомогательная функция задержки
// ---------------------------------------------------------------------------
static void delay(int ms)
{
    if (ms > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// ---------------------------------------------------------------------------
// Конструктор
// ---------------------------------------------------------------------------
FileTape::FileTape(const std::string& filename, TapeMode mode,
                   const TapeConfig& config)
    : filename_(filename)
    , config_(config)
    , currentPos_(0)
    , totalElements_(0)
{
    std::ios::openmode flags = std::ios::binary;

    switch (mode) {
    case TapeMode::Read:
        flags |= std::ios::in;
        break;
    case TapeMode::Write:
        flags |= std::ios::out | std::ios::trunc;
        break;
    case TapeMode::ReadWrite:
        // Создаём файл если не существует, затем открываем r/w
        {
            std::fstream create(filename,
                                std::ios::binary | std::ios::out | std::ios::app);
            create.close();
        }
        flags |= std::ios::in | std::ios::out | std::ios::trunc;
        break;
    }

    file_.open(filename, flags);
    if (!file_.is_open())
        throw std::runtime_error("FileTape: cannot open file: " + filename);

    // Для Read и ReadWrite определяем количество существующих элементов
    if (mode == TapeMode::Read) {
        file_.seekg(0, std::ios::end);
        totalElements_ = static_cast<std::size_t>(file_.tellg()) / sizeof(int32_t);
        file_.seekg(0, std::ios::beg);
    }
    // Write и ReadWrite стартуют с пустой ленты (totalElements_ = 0)
}

// ---------------------------------------------------------------------------
// Деструктор
// ---------------------------------------------------------------------------
FileTape::~FileTape()
{
    if (file_.is_open()) file_.close();
}

// ---------------------------------------------------------------------------
// Чтение
// ---------------------------------------------------------------------------
int32_t FileTape::read()
{
    delay(config_.read_delay_ms);
    file_.seekg(static_cast<std::streamoff>(currentPos_ * sizeof(int32_t)));
    int32_t value = 0;
    file_.read(reinterpret_cast<char*>(&value), sizeof(int32_t));
    return value;
}

// ---------------------------------------------------------------------------
// Запись
// ---------------------------------------------------------------------------
void FileTape::write(int32_t value)
{
    delay(config_.write_delay_ms);
    file_.seekp(static_cast<std::streamoff>(currentPos_ * sizeof(int32_t)));
    file_.write(reinterpret_cast<const char*>(&value), sizeof(int32_t));
    file_.flush();
    if (currentPos_ >= totalElements_)
        totalElements_ = currentPos_ + 1;
}

// ---------------------------------------------------------------------------
// Навигация
// ---------------------------------------------------------------------------
void FileTape::shiftForward()
{
    delay(config_.shift_delay_ms);
    ++currentPos_;
}

void FileTape::shiftBackward()
{
    delay(config_.shift_delay_ms);
    if (currentPos_ > 0) --currentPos_;
}

void FileTape::rewind()
{
    delay(config_.rewind_delay_ms);
    currentPos_ = 0;
    file_.seekg(0);
    file_.seekp(0);
    file_.clear(); // сброс флагов ошибок (EOF и пр.)
}

bool FileTape::isEnd() const
{
    return currentPos_ >= totalElements_;
}

std::size_t FileTape::size() const
{
    return totalElements_;
}
