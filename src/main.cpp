#include <Arduino.h>
#include <Keyboard.h>
#include <MultiReport/Consumer.h>
#include <string.h>

struct MatrixPin {
  volatile uint8_t *ddr;
  volatile uint8_t *port;
  volatile uint8_t *input;
  uint8_t mask;
};

const MatrixPin drivePins[] = {
    {&DDRB, &PORTB, &PINB, _BV(PB0)},
    {&DDRB, &PORTB, &PINB, _BV(PB1)},
    {&DDRB, &PORTB, &PINB, _BV(PB2)},
    {&DDRB, &PORTB, &PINB, _BV(PB3)},
    {&DDRB, &PORTB, &PINB, _BV(PB7)},
    {&DDRD, &PORTD, &PIND, _BV(PD0)},
    {&DDRD, &PORTD, &PIND, _BV(PD1)},
    {&DDRD, &PORTD, &PIND, _BV(PD2)},
};

const MatrixPin readPins[] = {
    {&DDRB, &PORTB, &PINB, _BV(PB4)},
    {&DDRB, &PORTB, &PINB, _BV(PB5)},
    {&DDRB, &PORTB, &PINB, _BV(PB6)},
    {&DDRD, &PORTD, &PIND, _BV(PD3)},
    {&DDRD, &PORTD, &PIND, _BV(PD5)},
    {&DDRD, &PORTD, &PIND, _BV(PD7)},
    {&DDRC, &PORTC, &PINC, _BV(PC6)},
    {&DDRC, &PORTC, &PINC, _BV(PC7)},
};

const uint8_t DRIVE_COUNT = sizeof(drivePins) / sizeof(drivePins[0]);
const uint8_t READ_COUNT = sizeof(readPins) / sizeof(readPins[0]);
const unsigned long DEBOUNCE_MS = 25;

enum KeyAction : uint8_t {
  ACTION_ASCII,
  ACTION_HID,
  ACTION_LANG,
  ACTION_CTRL,
  ACTION_VOLUME_DOWN,
};

struct KeyMapping {
  uint8_t row;
  uint8_t column;
  KeyAction action;
  uint8_t code;
};

const KeyMapping keyMappings[] = {
    {2, 6, ACTION_ASCII, 'a'},
    {3, 1, ACTION_ASCII, 'b'},
    {2, 2, ACTION_ASCII, 'c'},
    {2, 7, ACTION_ASCII, 'd'},
    {2, 0, ACTION_ASCII, 'e'},
    {3, 7, ACTION_ASCII, 'f'},
    {3, 6, ACTION_ASCII, 'g'},
    {0, 6, ACTION_ASCII, 'h'},
    {5, 3, ACTION_ASCII, 'i'},
    {0, 7, ACTION_ASCII, 'j'},
    {5, 7, ACTION_ASCII, 'k'},
    {6, 7, ACTION_ASCII, 'l'},
    {0, 2, ACTION_ASCII, 'm'},
    {0, 1, ACTION_ASCII, 'n'},
    {6, 3, ACTION_ASCII, 'o'},
    {7, 3, ACTION_ASCII, 'p'},
    {2, 5, ACTION_ASCII, 'q'},
    {3, 0, ACTION_ASCII, 'r'},
    {1, 7, ACTION_ASCII, 's'},
    {3, 5, ACTION_ASCII, 't'},
    {0, 0, ACTION_ASCII, 'u'},
    {3, 2, ACTION_ASCII, 'v'},
    {1, 0, ACTION_ASCII, 'w'},
    {1, 2, ACTION_ASCII, 'x'},
    {0, 5, ACTION_ASCII, 'y'},
    {2, 1, ACTION_ASCII, 'z'},
    {1, 5, ACTION_HID, KEY_CAPS_LOCK},
    {5, 0, ACTION_HID, KEY_BACKSPACE},
    {7, 7, ACTION_LANG, 0},
    {4, 6, ACTION_HID, KEY_LEFT_SHIFT},
    {7, 2, ACTION_CTRL, 0},
    {7, 6, ACTION_VOLUME_DOWN, 0},
    {7, 5, ACTION_ASCII, ' '},
    {6, 4, ACTION_HID, KEY_ESC},
    {6, 2, ACTION_HID, KEY_RETURN},
    {6, 6, ACTION_HID, KEY_UP_ARROW},
    {5, 1, ACTION_HID, KEY_DOWN_ARROW},
    {6, 1, ACTION_HID, KEY_LEFT_ARROW},
    {7, 1, ACTION_HID, KEY_RIGHT_ARROW},
    {5, 2, ACTION_ASCII, ','},
};

const uint8_t KEY_COUNT = sizeof(keyMappings) / sizeof(keyMappings[0]);
bool stableState[DRIVE_COUNT][READ_COUNT] = {};
bool candidateState[DRIVE_COUNT][READ_COUNT] = {};
uint16_t candidateSince[DRIVE_COUNT][READ_COUNT] = {};

enum ComboMode : uint8_t {
  COMBO_NONE,
  COMBO_SHIFT_LAYER,
  COMBO_LANG_LAYER,
};

bool shiftHeld = false;
bool langHeld = false;
bool langUsed = false;
bool ctrlHeld = false;
uint8_t shiftSuppressionCount = 0;
ComboMode activeComboModes[DRIVE_COUNT][READ_COUNT] = {};
uint8_t activeComboCodes[DRIVE_COUNT][READ_COUNT] = {};

void setMatrixPinsToInputPullup() {
  for (uint8_t row = 0; row < DRIVE_COUNT; ++row) {
    *drivePins[row].ddr &= ~drivePins[row].mask;
    *drivePins[row].port |= drivePins[row].mask;
  }
  for (uint8_t column = 0; column < READ_COUNT; ++column) {
    *readPins[column].ddr &= ~readPins[column].mask;
    *readPins[column].port |= readPins[column].mask;
  }
}

void scanMatrix(bool sampledState[DRIVE_COUNT][READ_COUNT]) {
  memset(sampledState, 0, sizeof(bool) * DRIVE_COUNT * READ_COUNT);

  for (uint8_t row = 0; row < DRIVE_COUNT; ++row) {
    setMatrixPinsToInputPullup();
    *drivePins[row].port &= ~drivePins[row].mask;
    *drivePins[row].ddr |= drivePins[row].mask;
    delayMicroseconds(30);

    for (uint8_t column = 0; column < READ_COUNT; ++column) {
      if ((*readPins[column].input & readPins[column].mask) == 0) {
        sampledState[row][column] = true;
      }
    }
  }

  for (uint8_t column = 0; column < READ_COUNT; ++column) {
    setMatrixPinsToInputPullup();
    *readPins[column].port &= ~readPins[column].mask;
    *readPins[column].ddr |= readPins[column].mask;
    delayMicroseconds(30);

    for (uint8_t row = 0; row < DRIVE_COUNT; ++row) {
      if ((*drivePins[row].input & drivePins[row].mask) == 0) {
        sampledState[row][column] = true;
      }
    }
  }

  setMatrixPinsToInputPullup();
}

const KeyMapping *findKeyMapping(uint8_t row, uint8_t column,
                                 bool &ambiguous) {
  const KeyMapping *match = NULL;
  ambiguous = false;

  for (uint8_t i = 0; i < KEY_COUNT; ++i) {
    if (keyMappings[i].row == row && keyMappings[i].column == column) {
      if (match != NULL) {
        ambiguous = true;
        return NULL;
      }
      match = &keyMappings[i];
    }
  }
  return match;
}

uint8_t shiftLayerCode(uint8_t keyCode) {
  switch (keyCode) {
  case 'q':
    return '1';
  case 'w':
    return '2';
  case 'e':
    return '3';
  case 'r':
    return '4';
  case 't':
    return '5';
  case 'y':
    return '6';
  case 'u':
    return '7';
  case 'i':
    return '8';
  case 'o':
    return '9';
  case 'p':
    return '0';
  case 'a':
    return '~';
  case 's':
    return '@';
  case 'd':
    return '#';
  case 'f':
    return '$';
  case 'g':
    return '%';
  case 'h':
    return '&';
  case 'j':
    return '*';
  case 'k':
    return '(';
  case 'l':
    return ')';
  case 'z':
    return '`';
  case 'x':
    return '/';
  case 'c':
    return '-';
  case 'v':
    return '_';
  case 'b':
    return ':';
  case 'n':
    return ';';
  case 'm':
    return '?';
  case ',':
    return '.';
  default:
    return 0;
  }
}

uint8_t langLayerCode(uint8_t keyCode) {
  switch (keyCode) {
  case 'q':
    return KEY_F1;
  case 'w':
    return KEY_F2;
  case 'e':
    return KEY_F3;
  case 'r':
    return KEY_F4;
  case 't':
    return KEY_F5;
  case 'y':
    return KEY_F6;
  case 'u':
    return KEY_F7;
  case 'i':
    return KEY_F8;
  case 'o':
    return KEY_F9;
  case 'p':
    return KEY_F10;
  default:
    return 0;
  }
}

void startCombo(uint8_t row, uint8_t column, ComboMode mode,
                uint8_t keyCode) {
  if (shiftSuppressionCount == 0 && shiftHeld) {
    Keyboard.release(KEY_LEFT_SHIFT);
  }
  ++shiftSuppressionCount;
  activeComboModes[row][column] = mode;
  activeComboCodes[row][column] = keyCode;
  Keyboard.press(keyCode);
}

void finishCombo(uint8_t row, uint8_t column) {
  Keyboard.release(activeComboCodes[row][column]);
  activeComboModes[row][column] = COMBO_NONE;
  --shiftSuppressionCount;
  if (shiftSuppressionCount == 0 && shiftHeld) {
    Keyboard.press(KEY_LEFT_SHIFT);
  }
}

void pressKey(const KeyMapping &key, uint8_t row, uint8_t column) {
  const bool isShiftKey =
      key.action == ACTION_HID && key.code == KEY_LEFT_SHIFT;
  if (langHeld && key.action != ACTION_LANG && !isShiftKey) {
    langUsed = true;
  }

  if (key.action == ACTION_ASCII && langHeld) {
    const uint8_t layerCode = langLayerCode(key.code);
    if (layerCode != 0) {
      startCombo(row, column, COMBO_LANG_LAYER, layerCode);
      return;
    }
  }

  if (key.action == ACTION_ASCII && shiftHeld) {
    const uint8_t layerCode = shiftLayerCode(key.code);
    if (layerCode != 0) {
      startCombo(row, column, COMBO_SHIFT_LAYER, layerCode);
      return;
    }
  }

  switch (key.action) {
  case ACTION_ASCII:
    Keyboard.press(key.code);
    break;
  case ACTION_HID:
    if (key.code == KEY_CAPS_LOCK) {
      Keyboard.write(key.code);
    } else {
      Keyboard.press(key.code);
    }
    break;
  case ACTION_LANG:
    langHeld = true;
    langUsed = false;
    break;
  case ACTION_CTRL:
    ctrlHeld = true;
    Keyboard.press(KEY_LEFT_CTRL);
    break;
  case ACTION_VOLUME_DOWN:
    Consumer.press(MEDIA_VOLUME_DOWN);
    break;
  }
}

void releaseKey(const KeyMapping &key, uint8_t row, uint8_t column) {
  if (activeComboModes[row][column] != COMBO_NONE) {
    finishCombo(row, column);
    return;
  }

  switch (key.action) {
  case ACTION_ASCII:
    Keyboard.release(key.code);
    break;
  case ACTION_HID:
    if (key.code != KEY_CAPS_LOCK) {
      if (key.code == KEY_LEFT_SHIFT) {
        shiftHeld = false;
        if (shiftSuppressionCount == 0) {
          Keyboard.release(KEY_LEFT_SHIFT);
        }
      } else {
        Keyboard.release(key.code);
      }
    }
    break;
  case ACTION_CTRL:
    ctrlHeld = false;
    Keyboard.release(KEY_LEFT_CTRL);
    break;
  case ACTION_VOLUME_DOWN:
    Consumer.release(MEDIA_VOLUME_DOWN);
    break;
  case ACTION_LANG:
    if (!langUsed) {
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(' ');
      Keyboard.release(' ');
      if (!ctrlHeld) {
        Keyboard.release(KEY_LEFT_CTRL);
      }
    }
    langHeld = false;
    langUsed = false;
    break;
  }
}

void updateKeyStates(bool sampledState[DRIVE_COUNT][READ_COUNT],
                     uint16_t now) {
  for (uint8_t row = 0; row < DRIVE_COUNT; ++row) {
    for (uint8_t column = 0; column < READ_COUNT; ++column) {
      const bool sampled = sampledState[row][column];

      if (sampled != candidateState[row][column]) {
        candidateState[row][column] = sampled;
        candidateSince[row][column] = now;
      } else if (sampled != stableState[row][column] &&
                 static_cast<uint16_t>(now - candidateSince[row][column]) >=
                     DEBOUNCE_MS) {
        stableState[row][column] = sampled;
        bool ambiguous;
        const KeyMapping *key = findKeyMapping(row, column, ambiguous);
        if (key != NULL) {
          if (Serial) {
            Serial.print(F("Key row "));
            Serial.print(row);
            Serial.print(F(", column "));
            Serial.print(column);
            Serial.println(sampled ? F(" pressed") : F(" released"));
          }
          if (sampled) {
            if (key->action == ACTION_HID && key->code == KEY_LEFT_SHIFT) {
              shiftHeld = true;
              if (shiftSuppressionCount == 0) {
                Keyboard.press(KEY_LEFT_SHIFT);
              }
            } else {
              pressKey(*key, row, column);
            }
          } else {
            releaseKey(*key, row, column);
          }
        } else if (sampled && Serial) {
          Serial.print(ambiguous ? F("Ambiguous key at row ")
                                 : F("Unmapped key at row "));
          Serial.print(row);
          Serial.print(F(", column "));
          Serial.println(column);
        }
      }
    }
  }
}

void setup() {
  setMatrixPinsToInputPullup();
  Serial.begin(115200);
  Keyboard.begin();
  Consumer.begin();
}

void loop() {
  bool sampledState[DRIVE_COUNT][READ_COUNT];
  scanMatrix(sampledState);
  updateKeyStates(sampledState, static_cast<uint16_t>(millis()));
   }
