#include "Hardware/LcdI2C.hpp"

#include <stdexcept>
#include <string>

#ifdef HARDWARE_ENABLED
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

// PCF8574 pin mapping for the LCD backpack
static constexpr uint8_t RS = 0x01;
static constexpr uint8_t EN = 0x04;
static constexpr uint8_t BL = 0x08;
static constexpr uint8_t D4 = 0x10;
static constexpr uint8_t D5 = 0x20;
static constexpr uint8_t D6 = 0x40;
static constexpr uint8_t D7 = 0x80;

LcdI2C::LcdI2C(int bus, uint8_t addr) : fd(-1), addr(addr) {
    std::string devPath = "/dev/i2c-" + std::to_string(bus);
    fd = open(devPath.c_str(), O_RDWR);
    if (fd < 0)
        throw std::runtime_error("Failed to open I2C bus: " + devPath);
    if (ioctl(fd, I2C_SLAVE, addr) < 0)
        throw std::runtime_error("Failed to set I2C slave address");
}

LcdI2C::~LcdI2C() {
    if (fd >= 0) close(fd);
}

void LcdI2C::pulseEnable(uint8_t data) {
    uint8_t buf;
    buf = data | EN | BL;
    (void)write(fd, &buf, 1);
    usleep(1);
    buf = (data & ~EN) | BL;
    (void)write(fd, &buf, 1);
    usleep(50);
}

void LcdI2C::write4bits(uint8_t data) {
    // data já deve chegar com o nibble nos bits 7-4
    uint8_t nibble = 0;
    if (data & 0x80) nibble |= D7;
    if (data & 0x40) nibble |= D6;
    if (data & 0x20) nibble |= D5;
    if (data & 0x10) nibble |= D4;
    pulseEnable(nibble);
}

void LcdI2C::sendByte(uint8_t data, bool isCommand) {
    uint8_t rs = isCommand ? 0x00 : RS;

    // nibble alto (bits 7-4) enviado primeiro
    uint8_t high = rs;
    if (data & 0x80) high |= D7;
    if (data & 0x40) high |= D6;
    if (data & 0x20) high |= D5;
    if (data & 0x10) high |= D4;
    pulseEnable(high);

    // nibble baixo (bits 3-0) enviado depois
    uint8_t low = rs;
    if (data & 0x08) low |= D7;
    if (data & 0x04) low |= D6;
    if (data & 0x02) low |= D5;
    if (data & 0x01) low |= D4;
    pulseEnable(low);
}

void LcdI2C::init() {
    usleep(50000);
    // HD44780 reset sequence: envia 0x3 três vezes (nibble alto = 0x3 → bits 7-4 = 0x30)
    write4bits(0x30); usleep(4500);
    write4bits(0x30); usleep(4500);
    write4bits(0x30); usleep(150);
    // entra em modo 4-bit (nibble 0x2 → bits 7-4 = 0x20)
    write4bits(0x20);
    sendByte(0x28, true);  // function set: 4-bit, 2 linhas, 5x8
    sendByte(0x08, true);  // display off
    sendByte(0x01, true);  // clear display
    usleep(2000);
    sendByte(0x06, true);  // entry mode: incrementa cursor, sem shift
    sendByte(0x0C, true);  // display on, cursor off, blink off
}

void LcdI2C::clear() {
    sendByte(0x01, true);
    usleep(2000);
}

void LcdI2C::setCursor(int col, int row) {
    uint8_t rowOffset = (row == 0) ? 0x00 : 0x40;
    sendByte(0x80 | (rowOffset + col), true);
}

void LcdI2C::print(const std::string& text) {
    for (char c : text)
        sendByte(static_cast<uint8_t>(c), false);
}

#else

// Stubs para build sem hardware (cross-compile / desenvolvimento)
LcdI2C::LcdI2C(int, uint8_t) : fd(-1), addr(0) {}
LcdI2C::~LcdI2C() {}
void LcdI2C::init() {}
void LcdI2C::clear() {}
void LcdI2C::setCursor(int, int) {}
void LcdI2C::print(const std::string&) {}
void LcdI2C::pulseEnable(uint8_t) {}
void LcdI2C::write4bits(uint8_t) {}
void LcdI2C::sendByte(uint8_t, bool) {}

#endif
