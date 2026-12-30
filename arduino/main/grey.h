
class Grey {
  private:
    uint8_t INOFF;
    uint8_t OUTOFF;

    short original;
    short answer;
    short user = 0;

    uint8_t idx = 0;
    char led[9] = "11111111";
    short freq = 700;
    short dit = 100;
    short dah = 3 * dit;
    int melody[8] = {freq, 0, freq, 0, freq, 0, freq, 0};
    int duration[8];
    int melodyIdx = 0;

    short binaryToGrey(int binary) {
      return binary ^ (binary >> 1);
    }

    short greyToBinary(int grey) {
      unsigned int binary = grey;
      while (grey >>= 1) {
          binary ^= grey;
      }
      return binary;
    }

  public:
    bool finished = false;

    Grey(uint8_t outputOffset, uint8_t inputOffset) {
      OUTOFF = outputOffset;
      INOFF  = inputOffset;
    }

    void test() {
      output.writeRange(OUTOFF, 0, 0, 0, 7, "111111111111");
    }

    void init() {
      Serial.println(F("grey | init"));
      output.write(OUTOFF, 1, 0, 0);

      original = random(1, 15);
      Serial.print(F("grey | orig: "));
      for (int i=3; i>=0; i--) Serial.print(bitRead(original, i));
      Serial.println();

      if (YB == 2) answer = binaryToGrey(original);
      if (YB == 1) answer = greyToBinary(original);
      Serial.print(F("grey | ans : "));
      for (int i=3; i>=0; i--) Serial.print(bitRead(answer, i));
      Serial.println();

      output.write(OUTOFF, 1, 0, 0);
      output.writeRange(OUTOFF, 0, 0, 0, 7, "00000000");

      for (int i=3; i>=0; i--) {
        int j = (3 - i) * 2;
        duration[j] = bitRead(original, i) ? dah : dit;
        duration[j + 1] = dit;
      }
    }

    int8_t check() {
      if (idx == 4) {
        idx = 0;
        // Serial.print(F("user: "));
        // Serial.println(user, BIN);
        return (user == answer);
      } else {
        return -1;
      }
    }

    void fini() {
      if (finished) return;
      Serial.println(F("grey | fini"));

      output.write(OUTOFF, 1, 0, 1);
      output.writeRange(OUTOFF, 0, 0, 0, 7, "00000000");
      finished = true;
      moduleFinished++;
      
      while (true) {
        output.simpleUpdate();
        buzzer.turnOFF();
        buzzer.loop();
      }
    }

    void miss() {
      if (DEBUG) Serial.println(F("grey | mis"));
      mis++;

      strcpy(led, "11111111");
      output.writeRange(OUTOFF, 0, 0, 0, 7, led);
    }

    void enable() {
      idx = 0;
      strcpy(led, "11111111");
      input.clear(INOFF, 0, 2);
      output.writeRange(OUTOFF, 0, 0, 0, 7, led);
    }

    void loop() {
      switch (check()) {
        case  1: fini(); break;
        case  0: miss(); break;
        case -1: break;
      }

      if (buzzer.getState() == BUZZER_IDLE) {
        buzzer.beep(duration[melodyIdx], (melodyIdx == 0) ? 3 * dah : 0, melody[melodyIdx]);
        melodyIdx = (melodyIdx + 1) % 8;
      }

      bool pressed = input.readReleased(INOFF, 0, 2);
      bool hold    = input.readHold(INOFF, 0, 2);

      if (pressed) {
        if (DEBUG) Serial.println(F("grey | pressed"));
        bitWrite(user, 3 - idx, 0);
      }
      else if (hold) {
        if (DEBUG) Serial.println(F("grey | hold"));
        bitWrite(user, 3 - idx, 1);
      }
      if (pressed || hold) {
        led[2 * idx] = '0';
        led[2 * idx + 1] = '1';

        idx++;
        output.writeRange(OUTOFF, 0, 0, 0, 7, led);
      }
    }
};
