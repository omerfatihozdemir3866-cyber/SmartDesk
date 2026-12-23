// DhtEdge - DHT22 (AM2302) and DHT11 reader for ESP32 that never disables interrupts.
// Copyright (c) 2026 omerfatihozdemir3866-cyber, MIT License
// https://github.com/omerfatihozdemir3866-cyber/DHT-Edge
//
// Each of the 40 bits is ~50 us low, then ~27 us high (0) or ~70 us high (1), so the distance
// between falling edges is ~77 us or ~120 us. An interrupt stores the time of every falling edge
// and the bits are decoded afterwards.
#pragma once

#include <math.h>
#include <stdint.h>

enum class DhtModel : uint8_t { DHT11, DHT22 };

enum class DhtStatus : uint8_t {
  Ok,
  TooSoon,       // the sensor needs a pause (2 s, DHT11: 1 s); try again later
  NoResponse,    // no signal: check wiring and power
  BadTiming,     // signal incomplete or disturbed
  BadChecksum,
  OutOfRange     // checksum matches but the value is impossible for this sensor
};

struct DhtReading {
  float temperature = NAN;   // degrees Celsius
  float humidity = NAN;      // percent relative humidity
};

inline const char *dhtStatusText(DhtStatus s) {
  switch (s) {
    case DhtStatus::Ok:          return "ok";
    case DhtStatus::TooSoon:     return "too soon";
    case DhtStatus::NoResponse:  return "no response";
    case DhtStatus::BadTiming:   return "bad timing";
    case DhtStatus::BadChecksum: return "bad checksum";
    default:                     return "out of range";
  }
}

namespace dhtedge {

const uint8_t kEdges = 41;      // 40 bits lie between 41 falling edges
const uint8_t kMaxEdges = 48;

// Decodes falling edge times in microseconds. The sensor's response pulse and glitches before it add
// edges at the front, so the data is always in the last 41.
inline DhtStatus decodeEdges(const uint32_t *time, uint8_t count, uint8_t (&bytes)[5]) {
  if (count == 0) return DhtStatus::NoResponse;
  if (count < kEdges || count >= kMaxEdges) return DhtStatus::BadTiming;
  time += count - kEdges;
  for (uint8_t i = 0; i < 40; i++) {
    const uint32_t gap = time[i + 1] - time[i];
    if (gap < 50 || gap > 145) return DhtStatus::BadTiming;   // longer than any bit: an edge was missed
    bytes[i / 8] = (uint8_t)((bytes[i / 8] << 1) | (gap > 98));
  }
  return DhtStatus::Ok;
}

inline DhtStatus decodeBytes(const uint8_t (&b)[5], DhtModel model, DhtReading &out) {
  if ((uint8_t)(b[0] + b[1] + b[2] + b[3]) != b[4]) return DhtStatus::BadChecksum;
  float t, h;
  if (model == DhtModel::DHT22) {
    h = ((b[0] << 8) | b[1]) * 0.1f;
    const uint16_t raw = (uint16_t)((b[2] << 8) | b[3]);
    if (raw >= 0xFE00) t = ((int32_t)raw - 65536) * 0.1f;     // two's complement, used by some clones
    else if (raw & 0x8000) t = (raw & 0x7FFF) * -0.1f;        // sign bit, as in the datasheet
    else t = raw * 0.1f;
  } else {
    h = b[0] + b[1] * 0.1f;
    t = b[2] + (b[3] & 0x7F) * 0.1f;
    if (b[3] & 0x80) t = -t;
  }
  if (h > 100.0f || t < -40.0f || t > 80.0f) return DhtStatus::OutOfRange;
  if (!b[0] && !b[1] && !b[2] && !b[3]) return DhtStatus::OutOfRange;   // all zero: a bad read whose checksum matches
  out.temperature = t;
  out.humidity = h;
  return DhtStatus::Ok;
}

}  // namespace dhtedge

#ifdef ARDUINO
#include <Arduino.h>

#ifndef ARDUINO_ARCH_ESP32
#error "DhtEdge supports ESP32 boards only"
#endif

namespace dhtedge {

struct Capture {
  volatile uint32_t time[kMaxEdges];
  volatile uint8_t count;
};

__attribute__((unused)) static void IRAM_ATTR onFallingEdge(void *arg) {
  Capture *c = static_cast<Capture *>(arg);
  const uint8_t n = c->count;
  if (n < kMaxEdges) { c->time[n] = micros(); c->count = n + 1; }
}

}  // namespace dhtedge

class DhtEdge {
 public:
  DhtEdge(uint8_t pin, DhtModel model) : pin_(pin), model_(model) {}

  void begin() {
    pinMode(pin_, INPUT_PULLUP);
    last_ = millis();
    wait_ = 1000;                    // the sensor is not ready in the first second
  }

  // True when read() will start a new measurement.
  bool ready() const { return millis() - last_ >= wait_; }

  // Takes about 9 ms (DHT11: 28 ms), mostly in delay(), so other tasks keep running.
  // On any status other than Ok, "out" is left unchanged. Call from one task only.
  DhtStatus read(DhtReading &out) {
    if (!ready()) return DhtStatus::TooSoon;

    // Start signal: hold the line low, then release it
    digitalWrite(pin_, LOW);
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, LOW);
    if (model_ == DhtModel::DHT22) delayMicroseconds(1200); else delay(20);
    capture_.count = 0;
    pinMode(pin_, INPUT_PULLUP);

    // The first data edge comes about 180 us after release, so there is time to attach
    attachInterruptArg(digitalPinToInterrupt(pin_), dhtedge::onFallingEdge, &capture_, FALLING);
    delay(7);                        // the longest answer takes about 5 ms
    detachInterrupt(digitalPinToInterrupt(pin_));

    last_ = millis();
    wait_ = model_ == DhtModel::DHT22 ? 2000 : 1000;

    uint32_t time[dhtedge::kMaxEdges];
    const uint8_t count = capture_.count;
    for (uint8_t i = 0; i < count; i++) time[i] = capture_.time[i];
    uint8_t bytes[5] = {0, 0, 0, 0, 0};
    const DhtStatus s = dhtedge::decodeEdges(time, count, bytes);
    return s == DhtStatus::Ok ? dhtedge::decodeBytes(bytes, model_, out) : s;
  }

 private:
  uint8_t pin_;
  DhtModel model_;
  uint32_t last_ = 0, wait_ = 0;
  dhtedge::Capture capture_ = {};
};
#endif
