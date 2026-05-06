#include "Config.hpp"
#include "FileTape.hpp"
#include "TapeSorter.hpp"

#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

// ---------------------------------------------------------------------------
// Точка входа
// ---------------------------------------------------------------------------
int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr << "Usage: idro <input_file> <output_file>\n"
                  << "Example: idro input.bin output.bin\n";
        return 1;
    }

    const std::string inputPath  = argv[1];
    const std::string outputPath = argv[2];

    // ── Загрузка конфигурации ──────────────────────────────────────────────
    const std::string configPath = "config.json";
    TapeConfig cfg = loadConfig(configPath);

    std::cout << "[config] memory_limit = " << cfg.memory_limit_bytes << " bytes\n"
              << "[config] read_delay   = " << cfg.read_delay_ms      << " ms\n"
              << "[config] write_delay  = " << cfg.write_delay_ms     << " ms\n"
              << "[config] shift_delay  = " << cfg.shift_delay_ms     << " ms\n"
              << "[config] rewind_delay = " << cfg.rewind_delay_ms    << " ms\n";

    // ── Создание директории tmp ────────────────────────────────────────────
    const std::string tmpDir = "tmp";
    std::filesystem::create_directories(tmpDir);

    // ── Открытие лент ─────────────────────────────────────────────────────
    std::unique_ptr<ITape> inputTape;
    std::unique_ptr<ITape> outputTape;

    try {
        inputTape  = std::make_unique<FileTape>(inputPath,  TapeMode::Read,  cfg);
        outputTape = std::make_unique<FileTape>(outputPath, TapeMode::Write, cfg);
    } catch (const std::exception& e) {
        std::cerr << "[error] " << e.what() << '\n';
        return 2;
    }

    std::cout << "[info] Input elements: " << inputTape->size() << '\n';

    // ── Фабрика временных лент ────────────────────────────────────────────
    auto factory = [&cfg](const std::string& path) -> std::unique_ptr<ITape> {
        return std::make_unique<FileTape>(path, TapeMode::ReadWrite, cfg);
    };

    // ── Расчёт chunkSize ──────────────────────────────────────────────────
    const std::size_t chunkSize =
        std::max(std::size_t{1}, cfg.memory_limit_bytes / sizeof(int32_t));

    // ── Сортировка ────────────────────────────────────────────────────────
    try {
        TapeSorter sorter(*inputTape, *outputTape, chunkSize, tmpDir, factory);
        sorter.sort();
    } catch (const std::exception& e) {
        std::cerr << "[error] Sort failed: " << e.what() << '\n';
        return 3;
    }

    std::cout << "[done] Output written to: " << outputPath << '\n';
    return 0;
}
