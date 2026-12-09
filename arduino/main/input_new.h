#pragma once
#include <Arduino.h>
#include <string.h>

#ifdef INPUT_AMOUNT
#define INPUT_CAPACITY INPUT_AMOUNT
#else
#define INPUT_CAPACITY 8
#endif

class Input {
  private:
    static const unsigned long holdT = 500;

    uint8_t registerCount;

    uint8_t pinData;
    uint8_t pinLatch;
    uint8_t pinClk;

#ifdef INPUT_FAST
    volatile uint8_t *dataReg;
    volatile uint8_t *latchReg;
    volatile uint8_t *clkReg;
    uint8_t dataMask;
    uint8_t latchMask;
    uint8_t clkMask;
#endif

    void latchWrite(bool level) {
#ifdef INPUT_FAST
      if (level) *latchReg |= latchMask; else *latchReg &= ~latchMask;
#else
      digitalWrite(pinLatch, level);
#endif
    }

    bool dataRead() {
#ifdef INPUT_FAST
      return *dataReg & dataMask;
#else
      return digitalRead(pinData);
#endif
    }

    void clockPulse() {
#ifdef INPUT_FAST
      *clkReg |= clkMask;
      delayMicroseconds(2);
      *clkReg &= ~clkMask;
      delayMicroseconds(2);
#else
      digitalWrite(pinClk, 1);
      digitalWrite(pinClk, 0);
#endif
    }

    uint8_t binReleased[INPUT_CAPACITY];
    uint8_t curr[INPUT_CAPACITY];
    uint8_t prev[INPUT_CAPACITY];
    uint8_t holdFired[INPUT_CAPACITY];
    unsigned long debounceStart[INPUT_CAPACITY][8];

    bool getSetPin(uint8_t INOFF, int8_t &set, uint8_t &pin) {
      if (set == -1) {
        set = pin / 8;
        pin = pin % 8;
      }
      set += INOFF;
      return set >= 0 && set < registerCount && pin < 8;
    }

  public:
    Input(uint8_t data, uint8_t latch, uint8_t clock, uint8_t regCount) {
      registerCount = regCount > INPUT_CAPACITY ? INPUT_CAPACITY : regCount;

      memset(binReleased, 0, sizeof(binReleased));
      memset(curr, 0, sizeof(curr));
      memset(prev, 0, sizeof(prev));
      memset(holdFired, 0, sizeof(holdFired));
      memset(debounceStart, 0, sizeof(debounceStart));

      pinData  = data;
      pinLatch = latch;
      pinClk   = clock;

      pinMode(pinData , INPUT);
      pinMode(pinLatch, OUTPUT);
      pinMode(pinClk  , OUTPUT);

#ifdef INPUT_FAST
      dataReg   = portInputRegister(digitalPinToPort(data));
      latchReg  = portOutputRegister(digitalPinToPort(latch));
      clkReg    = portOutputRegister(digitalPinToPort(clock));
      dataMask  = digitalPinToBitMask(data);
      latchMask = digitalPinToBitMask(latch);
      clkMask   = digitalPinToBitMask(clock);
#endif
    }

    void update() {
      latchWrite(0);
      delayMicroseconds(5);
      latchWrite(1);
#ifdef INPUT_FAST
      delayMicroseconds(2);
#endif
      const unsigned long now = millis();

      for (uint8_t i = 0; i < registerCount; i++) {
        uint8_t value = 0;
        for (uint8_t b = 0; b < 8; b++) {
          if (!dataRead()) value |= _BV(b);
          clockPulse();
        }
        curr[i] = value;

        const uint8_t changed = value ^ prev[i];
        if (!changed) continue;

        for (uint8_t b = 0; b < 8; b++) {
          if (!(changed & _BV(b))) continue;
          const bool down = value & _BV(b);

          if (!down && debounceStart[i][b]) {
            const unsigned long heldFor = now - debounceStart[i][b];
            if (heldFor >= 20 && heldFor < holdT) binReleased[i] |= _BV(b);
            debounceStart[i][b] = 0;
            holdFired[i] &= ~_BV(b);
          }
          if (down && !debounceStart[i][b]) {
            debounceStart[i][b] = now | 1UL;
            holdFired[i] &= ~_BV(b);
          }
        }
        prev[i] = value;
      }
    }

    bool readReleased(uint8_t INOFF, int8_t set, uint8_t pin) {
      if (!getSetPin(INOFF, set, pin)) return false;
      pin = 7 - pin;
      const bool result = bitRead(binReleased[set], pin);
      bitWrite(binReleased[set], pin, 0);
      return result;
    }

    bool readHold(uint8_t INOFF, int8_t set, uint8_t pin) {
      if (!getSetPin(INOFF, set, pin)) return false;
      pin = 7 - pin;

      if (debounceStart[set][pin] &&
          !bitRead(holdFired[set], pin) &&
          millis() - debounceStart[set][pin] >= holdT) {
        bitWrite(holdFired[set], pin, 1);
        return true;
      }
      return false;
    }

    bool readRaw(uint8_t INOFF, int8_t set, uint8_t pin) {
      if (!getSetPin(INOFF, set, pin)) return false;
      pin = 7 - pin;
      return bitRead(curr[set], pin);
    }

    void clear(uint8_t INOFF, int8_t set, uint8_t pin) {
      if (!getSetPin(INOFF, set, pin)) return;
      pin = 7 - pin;
      bitWrite(binReleased[set], pin, 0);
      bitWrite(holdFired[set], pin, debounceStart[set][pin] != 0);
    }

    uint8_t raw(uint8_t i) { return i < registerCount ? curr[i] : 0; }
};
