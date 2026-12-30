
class MB {
  private:
    uint8_t INOFF;
    uint8_t OUTOFF;

    uint8_t minute = 10;
    uint8_t second = 0;

    uint8_t prevMis = 0;
    bool blink = true;
    unsigned long blinkPrev;

  public:
    MB(uint8_t outputOffset, uint8_t inputOffset) {
      OUTOFF = outputOffset;
      INOFF  = inputOffset;
    }

    void test() {
      timer.setBrightness(2);
      timer.clear();
      timer.showNumberDecEx(8888, blink ? 64 : 0, true);

      output.write(OUTOFF, 0, 0, 1);
      output.write(OUTOFF, 0, 1, 1);
      output.write(OUTOFF, 0, 2, 1);
      output.write(OUTOFF, 0, 3, 1);
      output.write(OUTOFF, 0, 4, 1);
    }

    void init() {
      timer.setBrightness(2);
      timer.clear();

      setYB();

      output.write(OUTOFF, 0, 0, Y);
      output.write(OUTOFF, 0, 1, B);
      output.write(OUTOFF, 0, 2, mis >= 1);
      output.write(OUTOFF, 0, 3, mis >= 2);
      output.write(OUTOFF, 0, 4, mis >= 3);

      blinkPrev = millis();
    }

    void miss() {
      Serial.println(F("MB | BOOM"));
      buzzer.beep(3000, 0, NOTE_C8);
      while (true) {
        buzzer.loop();
        output.simpleUpdate();
      }
    }

    void resetTimer() {
      minute = 10;
      second = 0;
    }

    void setYB() {
      YB = random(0, 4);
      // YB = 3;
      Y  = (YB >> 1);
      B  = (YB % 2);

      Serial.print(F("0x7A_69_6E_61::Q7F2"));
      Serial.println(F("\n-----------------"));
      Serial.println(F("  Project BOOM"));
      #ifdef FULL
      Serial.println(F("      FULL"));
      #endif
      #ifdef SINGLE
      Serial.println(F("     SINGLE"));
      #endif
      Serial.print  (F("     YB: "));
      Serial.print(Y);
      Serial.print(B);
      Serial.println(F("\n-----------------"));

      digitalWrite(YELLOW, Y);
      digitalWrite(BLUE  , B);
    }

    void updateTimer() {
      blink = !blink;

      if (minute == 5 && second == 29) Serial.println(F("MB | OK"));
      if (blink) {
        if (second != 0) {
          second--;
        } else {
          second = 59;
          if (minute != 0) {
            minute--;
          } else {
            minute = 0;
            second = 0;
            timer.showNumberDecEx(0, 64, true);
            miss();
          }
        }
        // if (second != 0) {
        //   buzzer.beep(random(100, 150), random(0, 100), NOTE_AS4);
        // } else if (second == 0) {
        //   buzzer.beep(1000 - 300 * mis, 0, NOTE_AS4);
        // }
      }

      timer.showNumberDecEx(minute * 100 + second, blink ? 64 : 0, true);
      // blinkPrev = millis();
    }

    void loop() {
      const unsigned long interval = 500 - 100 * mis;
      if (millis() - blinkPrev >= interval) {
        blinkPrev += interval;
        updateTimer();
      }


      if (mis != prevMis) {
        Serial.print(F("MB | mis: "));
        Serial.println(mis);

        output.write(OUTOFF, 0, 2, mis >= 1);
        output.write(OUTOFF, 0, 3, mis >= 2);
        output.write(OUTOFF, 0, 4, mis >= 3);
        prevMis = mis;

        if (!INF && mis >= 3) miss();
      }
    }
};
