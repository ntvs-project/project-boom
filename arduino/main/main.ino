// SINGLE, FULL
#define SINGLE
#define DEBUG true
#define INF true
#define FORCE_ENABLE_BYCR true

#include <ezBuzzer.h>
#include <TM1637Display.h>

#ifdef FULL
#define OUTPUT_AMOUNT 10
#define INPUT_AMOUNT  10
#define BOARD_AMOUNT  3
#endif

#ifdef SINGLE // CHANGE
#define OUTPUT_AMOUNT 1
#define INPUT_AMOUNT  2
#define BOARD_AMOUNT  1
#endif

#include "output_new.h"
#include "input_new.h"

#define CLK 3
#define DIO 4
#define BUZZER 5
#define YELLOW 7
#define BLUE   6

uint8_t YB, Y, B, mis;
uint8_t moduleFinished = 0;
bool    bycrEnabled = false;
uint8_t updateAmount = 0;
uint8_t updateTime  = 0;
unsigned long seed;

Output output(8, 9, 10, OUTPUT_AMOUNT);
Input input(11, 12, 13, INPUT_AMOUNT);

TM1637Display timer(CLK, DIO, 10);
ezBuzzer buzzer(BUZZER, BUZZER_TYPE_PASSIVE);

#include "MB.h"
#include "folour.h"
#include "grey.h"
#include "caesar.h"
#include "trislator.h"
#include "tune.h"
#include "tros.h"
#include "test.h"

#ifdef FULL
MB mb(0, 0);
Folour folour(1, 0);
Grey   grey  (3, 1);
Caesar caesar(3, 1);
Tros tros(5, 2);
// Trislator trislator(6, 4);
#endif

#ifdef SINGLE // CHANGE
MB mb(9, 9);
Trislator trislator(0, 0);
// Tros tros(0, 0);
#endif

// #ifdef FULL
// #include "debug.h"
// Debug debug(0, 0);
// #endif

void setup() {
  Serial.begin(9600);
  Serial.println();

  for (int i = 0; i < 32; i++) {
    seed = (seed << 1) | (analogRead(A0) & 1);
    delay(2);
  }
  seed ^= micros();
  randomSeed(seed);

  pinMode(YELLOW, OUTPUT);
  pinMode(BLUE  , OUTPUT);

  Serial.println("MB | test begins");
    #ifdef FULL
    mb.test();
    folour.test();
    if (Y != B) { grey.test(); }
    else { caesar.test(); }
    // trislator.test();
    tros.test();
    #endif

    #ifdef SINGLE // CHANGE
    mb.test();
    trislator.test();
    #endif
  output.simpleUpdate();
  delay(1000);
  Serial.println("MB | test ends");

  #ifdef FULL
  mb.init();
  folour.init();
  if (Y != B) { grey.init(); }
  else { caesar.init(); }
  // trislator.init();
  tros.init();
  #endif

  #ifdef SINGLE // CHANGE
  mb.init();
  trislator.init();
  #endif
}

void loop() {
  if (INF) {
    mis = 0;
    mb.resetTimer();
  }

  if (DEBUG) {
    if (updateAmount == 0) Serial.print(F("update time: "));
    if (updateAmount < 10) updateTime = micros();
  }

  output.simpleUpdate();
  input.update();

  if (DEBUG) {
    if (updateAmount < 10) {
      updateTime = micros() - updateTime;
      updateAmount++;
      Serial.print(updateTime);
      Serial.print(F("ms "));
    }
    if (updateAmount == 10) {
      Serial.println();
      updateAmount++;
    }
  }

  #ifdef FULL
  mb.loop();
  // debug.loop();
  if (!folour.finished) folour.loop();

  if (FORCE_ENABLE_BYCR || moduleFinished == BOARD_AMOUNT - 1) {
    if (!bycrEnabled && updateAmount > 10) {
      bycrEnabled = true;
      if (Y != B) {
        grey.enable();
      } else {
        caesar.enable();
      }
      Serial.println(F("MB | bycr enabled"));
    }
    buzzer.loop();

    if (Y != B) { grey.loop(); }
    else { caesar.loop(); }
  }
  // if (!trislator.finished) trislator.loop();
  if (!tros.finished) tros.loop();
  #endif

  #ifdef SINGLE // CHANGE
  mb.loop();
  if (!trislator.finished) trislator.loop();
  #endif
}
