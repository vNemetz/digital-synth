#pragma once
#include <string>
#include <cstdint>

class LcdI2C {
public:
    LcdI2C(int bus = 1, uint8_t addr = 0x27);
    ~LcdI2C();
    void init();
    void clear();
    void setCursor(int col, int row);
    void print(const std::string& text);

private:
    int     fd;
    uint8_t addr;
    void sendByte(uint8_t data, bool isCommand);
    void pulseEnable(uint8_t data);
    void write4bits(uint8_t data);
};
