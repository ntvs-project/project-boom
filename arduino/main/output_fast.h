// output_fast.h
// Drop-in replacement for output.h with FIXED pins (Uno/Nano, ATmega328P):
//   pin 8  = PB0 = DATA
//   pin 9  = PB1 = LATCH
//   pin 10 = PB2 = CLOCK
//
// Usage in main.ino (define the count BEFORE the include):
//   #define OUTPUT_AMOUNT 9
//   #include "output_fast.h"
//   Output output(8, 9, 10, OUTPUT_AMOUNT);   // pin args are ignored, kept for compatibility
//
// No heap (static array), no assert, no unused members.

#ifndef OUTPUT_AMOUNT
#error "Define OUTPUT_AMOUNT before including output_fast.h"
#endif

#define OUT_DATA_BIT  0   // PB0 = pin 8
#define OUT_LATCH_BIT 1   // PB1 = pin 9
#define OUT_CLK_BIT   2   // PB2 = pin 10

class Output {
  private:
    static const uint8_t registerCount = OUTPUT_AMOUNT;
    uint8_t bin[OUTPUT_AMOUNT];

    void getSetPin(uint8_t OUTOFF, int8_t &set, uint8_t &pin) {
      if (set == -1) {
        set = pin / 8;
        pin = pin % 8;
      }
      set += OUTOFF;
    }

    uint8_t getBinIdx(int8_t set, uint8_t pin) {
      return (set == -1) ? pin : (set * 8 + pin);
    }

  public:
    // Arguments are ignored (pins are fixed); kept so existing main.ino compiles unchanged.
    Output(uint8_t, uint8_t, uint8_t, uint8_t) {
      for (uint8_t i = 0; i < registerCount; i++) bin[i] = 0;

      DDRB |= _BV(OUT_DATA_BIT) | _BV(OUT_LATCH_BIT) | _BV(OUT_CLK_BIT);
      PORTB &= ~(_BV(OUT_DATA_BIT) | _BV(OUT_CLK_BIT));
      PORTB |= _BV(OUT_LATCH_BIT);
    }

    // update (MSB first, last register shifted first: same order as the old shiftOut version)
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

    // read
    bool read(uint8_t OUTOFF, int8_t set, uint8_t pin) {
      getSetPin(OUTOFF, set, pin);
      return bitRead(bin[set], pin);
    }

    // write
    void write(uint8_t OUTOFF, int8_t set, uint8_t pin, bool sig) {
      getSetPin(OUTOFF, set, pin);
      bitWrite(bin[set], pin, sig);
    }

    void writeRange(uint8_t OUTOFF, int8_t set1, uint8_t pin1, int8_t set2, uint8_t pin2, const char* sig, bool reversed=true) {
      getSetPin(OUTOFF, set1, pin1);
      getSetPin(OUTOFF, set2, pin2);
      uint8_t offset = getBinIdx(set1, pin1);

      uint8_t bitCount = getBinIdx(set2, pin2) - getBinIdx(set1, pin1) + 1;

      for (int8_t s = set1; s <= set2; s++) {
        uint8_t pinStart = (s == set1) ? pin1 : 0;
        uint8_t pinEnd   = (s == set2) ? pin2 : 7;

        for (uint8_t p = pinStart; p <= pinEnd; p++) {
          uint8_t sigIdx = getBinIdx(s, p) - offset;
          if (!reversed) sigIdx = bitCount - sigIdx - 1;
          write(0, s, p, sig[sigIdx] == '1');
        }
      }
    }

    void writeAll(uint8_t sig[], bool reversed=true) {
      for (uint8_t i = 0; i < registerCount; i++) {
        if (reversed) {
          uint8_t before = sig[i];
          uint8_t after  = 0;
          for (uint8_t _ = 0; _ < 8; _++) {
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
      for (uint8_t s = 0; s < registerCount; s++) {
        bin[s] = sig ? 0xFF : 0x00;
      }
    }
};