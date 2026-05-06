#pragma once

#include "ITape.hpp"
#include "Config.hpp"
#include <fstream>
#include <string>

enum class TapeMode {
    Read,
    Write,
    ReadWrite
};

class FileTape : public ITape {
public:
    FileTape(const std::string& filename, TapeMode mode, const TapeConfig& config);
    ~FileTape() override;

    int32_t read() override;
    void write(int32_t) override;
    void shiftForward() override;
    void shiftBackward() override;
    void rewind() override;
    bool isEnd() const override;
    std::size_t size() const override;

private:
    std::fstream file_;
    std::string filename_;
    TapeConfig config_;
    std::size_t currentPos_;
    std::size_t totalElements_;
};
