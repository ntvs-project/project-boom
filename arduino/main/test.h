
class Test {
  private:
    uint8_t INOFF;
    uint8_t OUTOFF;

  public:
    bool finished = false;

    Test(uint8_t outputOffset, uint8_t inputOffset) {
      OUTOFF = outputOffset;
      INOFF  = inputOffset;
    }

    void init() {
      // output.write(OUTOFF, 0, 0, true);
      // output.writeRange(OUTOFF, 0, 1, 0, 7, "1111111");
    }

    int8_t check() {
    }

    void fini() {
    }

    void miss() {
    }

    void loop() {
      for (int i=0; i<INPUT_AMOUNT; i++) {
        for (int j=0; j<INPUT_AMOUNT; j++) {
          if (input.readReleased(INOFF, i, j)) {
            if (i==3 && j<=3) break;
            Serial.print(F("test | pressed: "));
            Serial.print(i);
            Serial.print(F(","));
            Serial.println(j);
          }
        }
      }
    }
};
