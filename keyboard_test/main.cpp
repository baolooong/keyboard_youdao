#include <Keyboard.h>

void setup() {
  Keyboard.begin();
  delay(8000);
  Keyboard.print("USB keyboard test");
}

void loop() {
  // read the pushbutton:
  delay(8000);
  Keyboard.print("You pressed the button ");

  // save the current button state for comparison next time:
}
