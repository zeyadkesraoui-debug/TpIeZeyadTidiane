#include <Arduino.h>
#include "rgb_lcd.h"
#include <ESP32Encoder.h>

// ---- Hacheur DRV8838 ----
const int PIN_PWM  = 27;     // ENABLE
const int PIN_SGN  = 26;     // PHASE
const int PIN_ON   = 25;     // /SLEEP
const int PWM_FREQ = 25000;  // 25 kHz
const int PWM_RES  = 11;     // 0..2047

// ---- IHM / capteurs ----
const int BP0 = 0;    // bleu
const int BP1 = 2;
const int BP2 = 12;   // vert
const int POT = 33;
const int IR0 = 36;
const int SEUIL_IR = 1500;   // milieu entre ~530 (loin) et ~4060 (devant)

rgb_lcd lcd;
ESP32Encoder encodeur;
bool initFait = false;
bool moteurActif = false;

void moteurOn() {
  digitalWrite(PIN_ON, HIGH);
  ledcWrite(PIN_PWM, 0);
  moteurActif = true;
}

void moteurOff() {
  digitalWrite(PIN_ON, LOW);
  ledcWrite(PIN_PWM, 0);
  moteurActif = false;
}

void moteurCommande(bool sens, int duty) {   // duty = 0..2047
  digitalWrite(PIN_SGN, sens);
  ledcWrite(PIN_PWM, constrain(duty, 0, 2047));
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_SGN, OUTPUT);
  pinMode(PIN_ON, OUTPUT);
  digitalWrite(PIN_ON, LOW);                 // hacheur désactivé au repos
  if (!ledcAttach(PIN_PWM, PWM_FREQ, PWM_RES)) {
    Serial.printf("Erreur ledcAttach : vérifier broche / fréquence / résolution\n");
  }
  ledcWrite(PIN_PWM, 0);

  encodeur.attachFullQuad(23, 19);           // A = IO23, B = IO19
  encodeur.clearCount();

  Wire1.setPins(15, 5);
  lcd.begin(16, 2, LCD_5x8DOTS, Wire1);
  lcd.setRGB(255, 0, 255);
  lcd.print("Trieur de balls");

  pinMode(BP0, INPUT_PULLUP);
  pinMode(BP1, INPUT_PULLUP);
  pinMode(BP2, INPUT_PULLUP);
  Serial.println("Trieur de balles - demarrage");
}

void loop() {
  int valeurPot = analogRead(POT);
  int valeurIR  = analogRead(IR0);
  int etatBP0 = digitalRead(BP0);
  int etatBP1 = digitalRead(BP1);
  int etatBP2 = digitalRead(BP2);

  // ---- initialisation : tourner jusqu'à voir le bras ----
  if (!initFait) {
    if (valeurIR > SEUIL_IR) {               // bras détecté
      moteurOff();
      encodeur.clearCount();
      initFait = true;
    } else {
      if (!moteurActif) moteurOn();
      moteurCommande(LOW, 650);
    }
    Serial.printf("IR0 = %d\n", valeurIR);
    return;
  }

  // ---- commande manuelle ----
  int duty = map(valeurPot, 0, 4095, 0, 2047);

  if (etatBP0 == LOW) {                      // bleu : avant
    if (!moteurActif) moteurOn();
    moteurCommande(LOW, duty);
  } else if (etatBP2 == LOW) {               // vert : arrière
    if (!moteurActif) moteurOn();
    moteurCommande(HIGH, duty);
  } else {                                   // aucun bouton
    moteurOff();
  }

  int64_t compte = encodeur.getCount();
  Serial.printf("BP0=%d BP1=%d BP2=%d  Pot=%d  Codeur=%lld  IR0=%d\n",
                etatBP0, etatBP1, etatBP2, valeurPot, compte, valeurIR);
  lcd.setCursor(0, 1);
  lcd.printf("%d %d %d  POT=%4d", etatBP0, etatBP1, etatBP2, valeurPot);
  delay(200);
}