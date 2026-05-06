#pragma once

#include <cstddef>
#include <string>

struct TapeConfig {
    int read_delay_ms = 0;
    int write_delay_ms = 0;
    int shift_delay_ms = 0;
    int rewind_delay_ms = 0;
    std::size_t memory_limit_bytes = 4096;
};

TapeConfig loadConfig(const std::string& path);
