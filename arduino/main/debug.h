
class Debug {
  private:
    uint8_t INOFF;
    uint8_t OUTOFF;

    String debugString;

  public:
    Debug(uint8_t outputOffset, uint8_t inputOffset) {
      OUTOFF = outputOffset;
      INOFF  = inputOffset;
    }

    void init() {
    }

    int8_t check() {
    }

    void fini() {
    }

    void miss() {
    }

    void loop() {
      if (Serial.available()) {
        debugString = Serial.readStringUntil('\n');
        debugString.trim();
        if (debugString == "m") {
          mis++;
        }
        if (debugString == "f") {
          folour.fini();
        }
      }
    }
};
