#include <Arduino.h>
#include <string.h>

struct MatrixPin {
  const char *name;
  volatile uint8_t *ddr;
  volatile uint8_t *port;
  volatile uint8_t *input;
  uint8_t mask;
};

const MatrixPin matrixPins[] = {
    {"PB0", &DDRB, &PORTB, &PINB, _BV(PB0)},
    {"PB1", &DDRB, &PORTB, &PINB, _BV(PB1)},
    {"PB2", &DDRB, &PORTB, &PINB, _BV(PB2)},
    {"PB3", &DDRB, &PORTB, &PINB, _BV(PB3)},
    {"PB7", &DDRB, &PORTB, &PINB, _BV(PB7)},
    {"PB4", &DDRB, &PORTB, &PINB, _BV(PB4)},
    {"PB5", &DDRB, &PORTB, &PINB, _BV(PB5)},
    {"PB6", &DDRB, &PORTB, &PINB, _BV(PB6)},
    {"PD0", &DDRD, &PORTD, &PIND, _BV(PD0)},
    {"PD1", &DDRD, &PORTD, &PIND, _BV(PD1)},
    {"PD2", &DDRD, &PORTD, &PIND, _BV(PD2)},
    {"PD3", &DDRD, &PORTD, &PIND, _BV(PD3)},
    {"PD5", &DDRD, &PORTD, &PIND, _BV(PD5)},
    {"PD7", &DDRD, &PORTD, &PIND, _BV(PD7)},
    {"PC6", &DDRC, &PORTC, &PINC, _BV(PC6)},
    {"PC7", &DDRC, &PORTC, &PINC, _BV(PC7)},
};

const uint8_t PIN_COUNT = sizeof(matrixPins) / sizeof(matrixPins[0]);
const uint8_t KEY_PAIR_COUNT = PIN_COUNT * (PIN_COUNT - 1) / 2;
const unsigned long DEBOUNCE_MS = 25;

const char *keyLabels[] = {
    "a",          "b",          "c",      "d",      "e",       "f",
    "g",          "h",          "i",      "j",      "k",       "l",
    "m",          "n",          "o",      "p",      "q",       "r",
    "s",          "t",          "u",      "v",      "w",       "x",
    "y",          "z",          "CAPS",   "BACKSPACE", "LANG", "SHIFT",
    "VOL_UP",     "VOL_DOWN",   "SPACE",  "ESC",    "ENTER",   "UP",
    "DOWN",       "LEFT",       "RIGHT",  "COMMA",
};

const uint8_t KEY_COUNT = sizeof(keyLabels) / sizeof(keyLabels[0]);
const uint8_t NO_PAIR = 0xFF;
uint8_t calibratedPairs[KEY_COUNT];

uint8_t pairIndex(uint8_t first, uint8_t second) {
  return first * (2 * PIN_COUNT - first - 1) / 2 + second - first - 1;
}

void setAllPinsToInputPullup() {
  for (uint8_t i = 0; i < PIN_COUNT; ++i) {
    *matrixPins[i].ddr &= ~matrixPins[i].mask;
    *matrixPins[i].port |= matrixPins[i].mask;
  }
}

void scanMatrix(bool sampledState[KEY_PAIR_COUNT]) {
  memset(sampledState, 0, sizeof(bool) * KEY_PAIR_COUNT);

  for (uint8_t source = 0; source < PIN_COUNT; ++source) {
    setAllPinsToInputPullup();

    const MatrixPin &drivePin = matrixPins[source];
    *drivePin.port &= ~drivePin.mask;
    *drivePin.ddr |= drivePin.mask;
    delayMicroseconds(30);

    for (uint8_t target = 0; target < PIN_COUNT; ++target) {
      if (target == source) {
        continue;
      }

      const MatrixPin &readPin = matrixPins[target];
      if ((*readPin.input & readPin.mask) == 0) {
        const uint8_t first = source < target ? source : target;
        const uint8_t second = source < target ? target : source;
        sampledState[pairIndex(first, second)] = true;
      }
    }
  }

  setAllPinsToInputPullup();
}

void decodePair(uint8_t pair, uint8_t &first, uint8_t &second) {
  for (first = 0; first < PIN_COUNT; ++first) {
    for (second = first + 1; second < PIN_COUNT; ++second) {
      if (pairIndex(first, second) == pair) {
        return;
      }
    }
  }
}

void printMatrixGroups() {
  int8_t side[PIN_COUNT];
  for (uint8_t i = 0; i < PIN_COUNT; ++i) {
    side[i] = -1;
  }

  bool changed;
  bool conflict = false;
  do {
    changed = false;
    for (uint8_t key = 0; key < KEY_COUNT; ++key) {
      uint8_t first;
      uint8_t second;
      decodePair(calibratedPairs[key], first, second);

      if (side[first] < 0 && side[second] < 0) {
        side[first] = 0;
        side[second] = 1;
        changed = true;
      } else if (side[first] < 0) {
        side[first] = 1 - side[second];
        changed = true;
      } else if (side[second] < 0) {
        side[second] = 1 - side[first];
        changed = true;
      } else if (side[first] == side[second]) {
        conflict = true;
      }
    }
  } while (changed);

  Serial.println(F("DRIVE / ROW (drive one line low at a time):"));
  bool firstInGroup = true;
  for (uint8_t i = 0; i < PIN_COUNT; ++i) {
    if (side[i] == 0) {
      if (!firstInGroup) {
        Serial.print(F(", "));
      }
      Serial.print(matrixPins[i].name);
      firstInGroup = false;
    }
  }
  Serial.println();

  Serial.println(F("READ / COLUMN (input with pull-up):"));
  firstInGroup = true;
  for (uint8_t i = 0; i < PIN_COUNT; ++i) {
    if (side[i] == 1) {
      if (!firstInGroup) {
        Serial.print(F(", "));
      }
      Serial.print(matrixPins[i].name);
      firstInGroup = false;
    }
  }
  Serial.println();

  for (uint8_t i = 0; i < PIN_COUNT; ++i) {
    if (side[i] < 0) {
      Serial.print(F("UNUSED/UNKNOWN: "));
      Serial.println(matrixPins[i].name);
    }
  }
  if (conflict) {
    Serial.println(F("WARNING: key wiring did not form a clean row/column split."));
  }
  Serial.println(F("The DRIVE and READ groups can be swapped."));
}

void printCalibrationReport() {
  Serial.println();
  Serial.println(F("=== CALIBRATION COMPLETE: COPY THIS REPORT ==="));
  Serial.println(F("KEY,LINE_1,LINE_2"));

  for (uint8_t key = 0; key < KEY_COUNT; ++key) {
    uint8_t first;
    uint8_t second;
    decodePair(calibratedPairs[key], first, second);
    Serial.print(keyLabels[key]);
    Serial.print(',');
    Serial.print(matrixPins[first].name);
    Serial.print(',');
    Serial.println(matrixPins[second].name);
  }

  bool duplicatesFound = false;
  for (uint8_t key = 0; key < KEY_COUNT; ++key) {
    for (uint8_t previous = 0; previous < key; ++previous) {
      if (calibratedPairs[key] == calibratedPairs[previous]) {
        if (!duplicatesFound) {
          Serial.println(F("WARNING: duplicate pin pair(s) detected:"));
          duplicatesFound = true;
        }
        Serial.print(keyLabels[previous]);
        Serial.print(F(" and "));
        Serial.println(keyLabels[key]);
      }
    }
  }

  Serial.println();
  printMatrixGroups();
  Serial.println(F("Send this report back to finish the keyboard mapping."));
}

void printCurrentPrompt(uint8_t key) {
  Serial.println();
  Serial.print(F("Press the physical key: "));
  Serial.println(keyLabels[key]);
}

void setup() {
  setAllPinsToInputPullup();
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }
  Serial.println(F("40-key matrix calibration"));
  Serial.println(F("Press only the prompted key, then release it."));
  Serial.println(F("Reset the board to restart calibration."));
  printCurrentPrompt(0);
}

void loop() {
  bool sampledState[KEY_PAIR_COUNT];
  scanMatrix(sampledState);

  static uint8_t currentKey = 0;
  static uint8_t candidatePair = NO_PAIR;
  static uint16_t candidateSince = 0;
  static bool waitingForRelease = false;
  static bool releaseTimerActive = false;
  static uint16_t releaseSince = 0;
  static bool multiplePairsWarningShown = false;
  static bool calibrationComplete = false;

  if (calibrationComplete) {
    return;
  }

  uint8_t activePairCount = 0;
  uint8_t activePair = NO_PAIR;
  for (uint8_t pair = 0; pair < KEY_PAIR_COUNT; ++pair) {
    if (sampledState[pair]) {
      ++activePairCount;
      activePair = pair;
    }
  }

  const uint16_t now = static_cast<uint16_t>(millis());
  if (waitingForRelease) {
    if (activePairCount == 0) {
      if (!releaseTimerActive) {
        releaseTimerActive = true;
        releaseSince = now;
      } else if (static_cast<uint16_t>(now - releaseSince) >= DEBOUNCE_MS) {
        waitingForRelease = false;
        releaseTimerActive = false;
        ++currentKey;

        if (currentKey == KEY_COUNT) {
          printCalibrationReport();
          calibrationComplete = true;
        } else {
          printCurrentPrompt(currentKey);
        }
      }
    } else {
      releaseTimerActive = false;
    }
    return;
  }

  if (activePairCount > 1) {
    candidatePair = NO_PAIR;
    if (!multiplePairsWarningShown) {
      Serial.println(F("Multiple key connections detected; press one key only."));
      multiplePairsWarningShown = true;
    }
    return;
  }

  multiplePairsWarningShown = false;
  if (activePairCount == 0) {
    candidatePair = NO_PAIR;
    return;
  }

  if (candidatePair != activePair) {
    candidatePair = activePair;
    candidateSince = now;
  } else if (static_cast<uint16_t>(now - candidateSince) >= DEBOUNCE_MS) {
    calibratedPairs[currentKey] = candidatePair;
    waitingForRelease = true;
    candidatePair = NO_PAIR;
    Serial.println(F("Captured. Release the key."));
  }
}
