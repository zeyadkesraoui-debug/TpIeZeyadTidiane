#include <Arduino.h>
#include "rgb_lcd.h"

rgb_lcd lcd;
  const int BP0 = 0;
  const int BP1 = 2;
  const int BP2 = 12;
  const int POT=33;
  int valeurPot;
  int etatBP0;
  int etatBP1;
  int etatBP2; 

void setup() {
  Serial.begin(115200);
  Wire1.setPins(15, 5);
  lcd.begin(16, 2, LCD_5x8DOTS, Wire1);
  lcd.setRGB(255, 0, 255);
  lcd.printf("Trieur de balles");
  pinMode(BP0, INPUT_PULLUP);
  pinMode(BP1, INPUT_PULLUP); 
  pinMode(BP2, INPUT_PULLUP);
  Serial.println("Trieur de balles - demarrage");
  
}

void loop() {
  valeurPot = analogRead(POT);
  etatBP0 = digitalRead(BP0);
  etatBP1 = digitalRead(BP1);
  etatBP2 = digitalRead(BP2);
  Serial.printf("BP0=%d BP1=%d BP2=%d\n", etatBP0, etatBP1, etatBP2);
  Serial.printf("Pot = %d\n", valeurPot);
  lcd.setCursor(0, 1);
  lcd.printf("%d %d %d  POT =%d", etatBP0, etatBP1, etatBP2,valeurPot);
  delay(200);


}
