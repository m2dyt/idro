#include "Config.hpp"
#include <fstream>
#include <string>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Минималистичный парсер JSON-подобного конфига.
// Поддерживает плоские объекты вида:  "ключ": значение
// ---------------------------------------------------------------------------

static std::string trim(const std::string& s,
                         const std::string& chars = " \t\r\n\"")
{
    std::size_t start = s.find_first_not_of(chars);
    if (start == std::string::npos) return {};
    std::size_t end = s.find_last_not_of(chars);
    return s.substr(start, end - start + 1);
}

TapeConfig loadConfig(const std::string& path)
{
    TapeConfig cfg; // значения по умолчанию
    std::ifstream file(path);
    if (!file.is_open()) return cfg; // файл не найден — используем defaults

    std::string line;
    while (std::getline(file, line)) {
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;

        std::string key   = trim(line.substr(0, colon));
        // Удаляем завершающую запятую из значения
        std::string value = trim(line.substr(colon + 1), " \t\r\n\",");

        if (value.empty()) continue;

        try {
            if      (key == "read_delay_ms")       cfg.read_delay_ms       = std::stoi(value);
            else if (key == "write_delay_ms")      cfg.write_delay_ms      = std::stoi(value);
            else if (key == "shift_delay_ms")      cfg.shift_delay_ms      = std::stoi(value);
            else if (key == "rewind_delay_ms")     cfg.rewind_delay_ms     = std::stoi(value);
            else if (key == "memory_limit_bytes")  cfg.memory_limit_bytes  = std::stoull(value);
        } catch (...) {
            // Пропускаем строки с некорректными значениями
        }
    }
    return cfg;
}
