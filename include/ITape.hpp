#pragma once

#include <cstdint>
#include <cstddef>

class ITape {
public:
    virtual ~ITape() = default;

    virtual int32_t read() = 0;
    virtual void write(int32_t value) = 0;
    virtual void shiftForward() = 0;
    virtual void shiftBackward() = 0;
    virtual void rewind() = 0;
    virtual bool isEnd() const = 0;
    virtual std::size_t size() const = 0;
};
