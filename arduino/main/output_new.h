#pragma once
#include <Arduino.h>
#include <string.h>

#ifndef OUTPUT_AMOUNT
#error "Define OUTPUT_AMOUNT before including output_fast.h"
#endif

#define OUT_DATA_BIT  0
#define OUT_LATCH_BIT 1
#define OUT_CLK_BIT   2

class Output {
  private:
    static const uint8_t registerCount = OUTPUT_AMOUNT;
    uint8_t bin[OUTPUT_AMOUNT];

    bool getSetPin(uint8_t OUTOFF, int8_t &set, uint8_t &pin) {
      if (set == -1) {
        set = pin / 8;
        pin = pin % 8;
      }
      set += OUTOFF;
      return set >= 0 && set < registerCount && pin < 8;
    }

    uint8_t getBinIdx(int8_t set, uint8_t pin) {
      return set * 8 + pin;
    }

  public:
    Output(uint8_t, uint8_t, uint8_t, uint8_t) {
      memset(bin, 0, sizeof(bin));

      PORTB |= _BV(OUT_LATCH_BIT);
      PORTB &= ~(_BV(OUT_DATA_BIT) | _BV(OUT_CLK_BIT));
      DDRB  |= _BV(OUT_DATA_BIT) | _BV(OUT_LATCH_BIT) | _BV(OUT_CLK_BIT);
    }

    void simpleUpdate() {
      PORTB &= ~_BV(OUT_LATCH_BIT);
      for (int8_t i = registerCount - 1; i >= 0; i--) {
        uint8_t v = bin[i];
        for (uint8_t b = 0; b < 8; b++) {
          if (v & 0x80) PORTB |=  _BV(OUT_DATA_BIT);
          else          PORTB &= ~_BV(OUT_DATA_BIT);
          PORTB |=  _BV(OUT_CLK_BIT);
          PORTB &= ~_BV(OUT_CLK_BIT);
          v <<= 1;
        }
      }
      PORTB |= _BV(OUT_LATCH_BIT);
    }

    bool read(uint8_t OUTOFF, int8_t set, uint8_t pin) {
      if (!getSetPin(OUTOFF, set, pin)) return false;
      return bitRead(bin[set], pin);
    }

    void write(uint8_t OUTOFF, int8_t set, uint8_t pin, bool sig) {
      if (!getSetPin(OUTOFF, set, pin)) return;
      bitWrite(bin[set], pin, sig);
    }

    void writeRange(uint8_t OUTOFF, int8_t set1, uint8_t pin1, int8_t set2, uint8_t pin2, const char* sig, bool firstCharIsLowPin = true) {
      if (!getSetPin(OUTOFF, set1, pin1)) return;
      if (!getSetPin(OUTOFF, set2, pin2)) return;

      const uint8_t first = getBinIdx(set1, pin1);
      const uint8_t last  = getBinIdx(set2, pin2);
      if (last < first) return;

      const uint8_t bitCount = last - first + 1;
      if (strlen(sig) < bitCount) return;

      for (int8_t s = set1; s <= set2; s++) {
        const uint8_t pinStart = (s == set1) ? pin1 : 0;
        const uint8_t pinEnd   = (s == set2) ? pin2 : 7;

        for (uint8_t p = pinStart; p <= pinEnd; p++) {
          uint8_t sigIdx = getBinIdx(s, p) - first;
          if (!firstCharIsLowPin) sigIdx = bitCount - sigIdx - 1;
          write(0, s, p, sig[sigIdx] == '1');
        }
      }
    }

    void writeAll(uint8_t sig[], bool reversed = true) {
      for (uint8_t i = 0; i < registerCount; i++) {
        if (reversed) {
          uint8_t before = sig[i];
          uint8_t after  = 0;
          for (uint8_t k = 0; k < 8; k++) {
            after <<= 1;
            after |= (before & 1);
            before >>= 1;
          }
          bin[i] = after;
        } else {
          bin[i] = sig[i];
        }
      }
    }

    void writeAll(bool sig) {
      memset(bin, sig ? 0xFF : 0x00, sizeof(bin));
    }
};
