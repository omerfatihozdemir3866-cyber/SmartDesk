// AutoLcdI2C - HD44780 character LCD through a PCF8574 I2C backpack.
// Copyright (c) 2026 omerfatihozdemir3866-cyber, MIT License
// https://github.com/omerfatihozdemir3866-cyber/AutoLCD-I2C
#pragma once

#include <Arduino.h>
#include <Wire.h>

class AutoLcdI2C : public Print {
 public:
  explicit AutoLcdI2C(uint8_t columns = 16, uint8_t rows = 2, TwoWire &bus = Wire)
      : wire_(bus), columns_(columns), rows_(rows) {}

  // Call after Wire.begin(). Address 0 tries 0x27, then 0x3F. Returns false if nothing answers.
  // Can be called again at any time, for example after the display was unplugged.
  bool begin(uint8_t address = 0) {
    if (address) address_ = address;
    else address_ = (!answers(0x27) && answers(0x3F)) ? 0x3F : 0x27;
    ok_ = answers(address_);
    if (!ok_) return false;

    delay(50);                       // supply settling time
    // The controller may be in 8-bit mode, 4-bit mode or halfway through a byte.
    // Three "8-bit" nibbles bring every case to the same state.
    nibble(0x30); delay(5);
    nibble(0x30); delay(1);
    nibble(0x30); delay(1);
    nibble(0x20); delay(1);
    command(rows_ > 1 ? 0x28 : 0x20);  // 4-bit bus, 5x8 font
    command(0x08);                   // display off while clearing
    clear();
    command(0x06);                   // cursor moves right, no shift
    control_ = 0x04;
    command(0x08 | control_);        // display on, cursor hidden
    return ok_;
  }

  void clear() { command(0x01); delay(2); column_ = row_ = 0; }
  void home()  { command(0x02); delay(2); column_ = row_ = 0; }

  void setCursor(uint8_t column, uint8_t row) {
    if (row >= rows_) row = rows_ - 1;
    if (column >= columns_) column = columns_ - 1;
    column_ = column;
    row_ = row;
    command(0x80 | (((row & 1) ? 0x40 : 0x00) + ((row & 2) ? columns_ : 0) + column));
  }

  void backlight(bool on) { light_ = on ? (uint8_t)kLight : (uint8_t)0; Frame f(*this); f.raw(light_); }
  void display(bool on)   { control(0x04, on); }
  void cursor(bool on)    { control(0x02, on); }
  void blink(bool on)     { control(0x01, on); }

  // Stores a 5x8 character in slot 0-7. Show it with write(slot). The cursor stays where it was.
  void createChar(uint8_t slot, const uint8_t (&bitmap)[8]) {
    command(0x40 | ((slot & 7) << 3));
    send(bitmap, 8, kData);
    // The controller's cursor may sit past the last column; keep that position too
    command(0x80 | (((row_ & 1) ? 0x40 : 0x00) + ((row_ & 2) ? columns_ : 0) + column_));
  }

  // Text beyond the last column is dropped. '\r' and '\n' are ignored, so println() is harmless.
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *text, size_t size) override {
    uint8_t part[kChunk], n = 0;
    for (size_t i = 0; i < size; i++) {
      if (text[i] == '\r' || text[i] == '\n' || column_ >= columns_) continue;
      part[n++] = text[i];
      column_++;
      if (n == kChunk) { send(part, n, kData); n = 0; }
    }
    if (n) send(part, n, kData);
    return size;
  }
  using Print::write;

  uint8_t address() const { return address_; }
  bool ok() const { return ok_; }         // did the last transfer succeed?
  bool connected() { return answers(address_); }

 private:
  // Backpack wiring: P0=RS, P1=RW (always 0), P2=E, P3=backlight, P4-P7=D4-D7
  enum : uint8_t { kData = 0x01, kEnable = 0x04, kLight = 0x08 };
  enum : uint8_t { kChunk = 7 };          // 1 + 7 * 4 bytes fits the 32-byte AVR Wire buffer

  struct Frame {
    AutoLcdI2C &lcd;
    explicit Frame(AutoLcdI2C &l) : lcd(l) { lcd.wire_.beginTransmission(lcd.address_); }
    ~Frame() { lcd.ok_ = lcd.wire_.endTransmission() == 0; }
    void raw(uint8_t b) { lcd.wire_.write(b); }
    // The controller latches four bits when E falls
    void half(uint8_t high, uint8_t flags) { raw(high | flags | kEnable); raw(high | flags); }
  };

  void nibble(uint8_t high) { Frame f(*this); f.raw(light_); f.half(high, light_); }

  void send(const uint8_t *bytes, uint8_t count, uint8_t rs) {
    while (count) {
      uint8_t n = count < kChunk ? count : (uint8_t)kChunk;
      count -= n;
      Frame f(*this);
      const uint8_t flags = rs | light_;
      f.raw(flags);                       // RS must be stable before E rises
      while (n--) {
        f.half(*bytes & 0xF0, flags);
        f.half((uint8_t)(*bytes << 4), flags);
        bytes++;
      }
    }
  }

  void command(uint8_t c) { send(&c, 1, 0); delayMicroseconds(50); }

  void control(uint8_t bit, bool on) {
    control_ = on ? (control_ | bit) : (control_ & ~bit);
    command(0x08 | control_);
  }

  bool answers(uint8_t address) { wire_.beginTransmission(address); return wire_.endTransmission() == 0; }

  TwoWire &wire_;
  uint8_t columns_, rows_;
  uint8_t address_ = 0x27, light_ = kLight, control_ = 0x04;
  uint8_t column_ = 0, row_ = 0;
  bool ok_ = false;
};
