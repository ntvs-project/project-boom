
#define FOLOUR_R 4
#define FOLOUR_G 2
#define FOLOUR_B 1

const uint8_t memFolourPatterns[][4][6] PROGMEM = {
  {
    {FOLOUR_G, FOLOUR_R, FOLOUR_B, FOLOUR_B},
    {FOLOUR_R, FOLOUR_B, FOLOUR_R, FOLOUR_B, FOLOUR_G},
    {FOLOUR_R, FOLOUR_R, FOLOUR_B, FOLOUR_G, FOLOUR_G},
    {FOLOUR_B, FOLOUR_B, FOLOUR_R, FOLOUR_G},
  },
  {
    {FOLOUR_G, FOLOUR_R, FOLOUR_G, FOLOUR_B},
    {FOLOUR_R, FOLOUR_B, FOLOUR_G},
    {FOLOUR_G, FOLOUR_R, FOLOUR_B, FOLOUR_R, FOLOUR_G},
    {FOLOUR_G, FOLOUR_B, FOLOUR_R},
  },
  {
    {FOLOUR_R, FOLOUR_G, FOLOUR_B, FOLOUR_G, FOLOUR_R},
    {FOLOUR_B, FOLOUR_G, FOLOUR_R, FOLOUR_G, FOLOUR_G},
    {FOLOUR_B, FOLOUR_R, FOLOUR_G, FOLOUR_B},
    {FOLOUR_G, FOLOUR_R, FOLOUR_R, FOLOUR_B},
  },
  {
    {FOLOUR_R, FOLOUR_G, FOLOUR_B, FOLOUR_B},
    {FOLOUR_R, FOLOUR_G, FOLOUR_B, FOLOUR_G, FOLOUR_B},
    {FOLOUR_B, FOLOUR_R, FOLOUR_G, FOLOUR_R},
    {FOLOUR_G, FOLOUR_G, FOLOUR_R, FOLOUR_G, FOLOUR_R},
  }
};

const uint8_t memFolourLength[][4] PROGMEM = {
  {4, 5, 5, 4},
  {4, 3, 5, 3},
  {5, 5, 4, 4},
  {4, 5, 4, 5}
};

const uint8_t memFolourAnswers[][4] PROGMEM = {
  {FOLOUR_R, FOLOUR_R, FOLOUR_B, FOLOUR_G},
  {FOLOUR_G, FOLOUR_R, FOLOUR_B, FOLOUR_G},
  {FOLOUR_R, FOLOUR_B, FOLOUR_R, FOLOUR_B},
  {FOLOUR_B, FOLOUR_G, FOLOUR_G, FOLOUR_R}
};

class Folour {
  private:
    uint8_t INOFF;
    uint8_t OUTOFF;

    uint8_t patterns[4][6];
    uint8_t patternLen[4];
    uint8_t prevPattern[4];
    uint8_t answer[4];
    bool checked = false;
    uint8_t fixed = 0b0000;
    int colourIdx = 0;

    unsigned long duration = 350;
    unsigned long now;
    unsigned long prev;
    unsigned long blinkPrev;

    void swap(uint8_t &a, uint8_t &b) {
      const int temp = a;
      a = b;
      b = temp;
    }

  public:
    bool finished = false;

    Folour(uint8_t outputOffset, uint8_t inputOffset) {
      OUTOFF = outputOffset;
      INOFF  = inputOffset;
    }

    void test() {
      output.writeRange(OUTOFF, 0, 0, 1, 3, "111111111111");
      output.write(OUTOFF, 1, 4, 1);
    }

    void init() {
      Serial.println(F("folour | init"));
      output.write(OUTOFF, 1, 4, 0);

      prev = millis();
      blinkPrev = millis();

      memcpy_P(patterns,   memFolourPatterns[YB], sizeof(patterns));
      memcpy_P(answer,     memFolourAnswers[YB] , sizeof(answer));
      memcpy_P(patternLen, memFolourLength[YB]  , sizeof(patternLen));

      for (int i=0; i<4; i++) {
        const int length = patternLen[i];
        const int idx = random(0, length);
        swap(patterns[i][idx], patterns[i][length]);
        patternLen[i]++;
      }

      Serial.print(F("folour | ans: "));
      for (int i=0; i<4; i++) {
        switch (answer[i]) {
          case 4: Serial.print(F("R ")); break;
          case 2: Serial.print(F("G ")); break;
          case 1: Serial.print(F("B ")); break;
        }
      }
      Serial.println();
    }

    int8_t check() {
      if (fixed == 0b1111) {
        if (!checked) {
          checked = true;
          return ( memcmp(answer, prevPattern, sizeof(answer)) == 0 );
        }
      } else {
        checked = false;
      }
      return -1;
    }

    void fini() {
      if (finished) return;
      Serial.println(F("folour | fini"));

      output.write(OUTOFF, 1, 4, 1);
      finished = true;
      moduleFinished++;
    }

    void miss() {
      if (DEBUG) Serial.println(F("folour | mis"));
      mis++;
    }

    void loop() {
      switch (check()) {
        case  1: fini(); break;
        case  0: miss(); break;
        case -1: break;
      }

      now = millis();
      
      if (now - prev >= duration) {
        char bin[17] = "000000000000";
        for (int ledIdx=0; ledIdx<4; ledIdx++) {
          for (int digitIdx=0; digitIdx<3; digitIdx++) {
            int idx = 3 * ledIdx + digitIdx;
            if (!bitRead(fixed, ledIdx))
              bin[idx] = (
                (patterns[ledIdx][ colourIdx % patternLen[ledIdx] ] >> digitIdx)
                & 1) + '0';
            else
              bin[idx] = ((prevPattern[ledIdx] >> digitIdx) & 1) + '0';
          }
          if (!bitRead(fixed, ledIdx))
            prevPattern[ledIdx] = patterns[ledIdx][ colourIdx % patternLen[ledIdx] ];
        }

        output.writeRange(OUTOFF, 0, 0, 1, 3, bin);

        colourIdx = (colourIdx + 1) % 60;
        prev += duration;
      }

      for (int btnIdx=3; btnIdx >= 0; btnIdx--) {
        if (input.readReleased(INOFF, 0, btnIdx)) {
          bitWrite(fixed, btnIdx, !bitRead(fixed, btnIdx));
          if (DEBUG) {
            Serial.print(F("folour | pressed: "));
            Serial.println(btnIdx);
          }
        }
      }
    }
};
