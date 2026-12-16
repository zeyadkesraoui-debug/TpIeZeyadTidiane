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
const int PIN_TEST = 32;     // témoin de période (oscillo)

// ---- Mesure de vitesse ----
const float N_TR  = 7680.0f; // valeur provisoire, à mesurer
const float TE_S  = 0.020f;  // 20 ms
const float ALPHA = 0.90f;   // filtre EMA : constante de temps ≈ 190 ms

rgb_lcd lcd;
ESP32Encoder encodeur;
portMUX_TYPE muxCodeur = portMUX_INITIALIZER_UNLOCKED;

bool initFait = false;
bool moteurActif = false;
volatile float vitesseTrMin   = 0.0f;   // vitesse brute
volatile float vitesseFiltree = 0.0f;   // vitesse filtrée

// ================= Moteur =================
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

// ================= Tâche vitesse (20 ms) =================
void vTaskVitesse(void *pv) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  int64_t comptesPrec = encodeur.getCount();
  bool etat = false;

  while (1) {
    etat = !etat;
    digitalWrite(PIN_TEST, etat);            // bascule à chaque passage

    int64_t comptes;
    portENTER_CRITICAL(&muxCodeur);
    comptes = encodeur.getCount();
    portEXIT_CRITICAL(&muxCodeur);

    int64_t delta = comptes - comptesPrec;   // impulsions depuis 20 ms
    comptesPrec = comptes;

    vitesseTrMin   = 60.0f * (float)delta / (N_TR * TE_S);
    vitesseFiltree = ALPHA * vitesseFiltree + (1.0f - ALPHA) * vitesseTrMin;

    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(20));
  }
}

// ================= Setup =================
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
  lcd.print("Trieur de balles");

  pinMode(BP0, INPUT_PULLUP);
  pinMode(BP1, INPUT_PULLUP);
  pinMode(BP2, INPUT_PULLUP);
  pinMode(PIN_TEST, OUTPUT);

  Serial.println("Trieur de balles - demarrage");

  xTaskCreate(vTaskVitesse, "Vitesse", 4096, NULL, 2, NULL);
}

// ================= Loop (IHM) =================
void loop() {
  int valeurPot = analogRead(POT);
  int valeurIR  = analogRead(IR0);
  int etatBP0 = digitalRead(BP0);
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

  // ---- affichage ----
  // CSV : temps(ms);vitesse brute;vitesse filtrée
  Serial.printf("%lu;%.2f;%.2f\n", millis(), vitesseTrMin, vitesseFiltree);
  lcd.setCursor(0, 1);
  lcd.printf("w=%6.1f tr/min ", vitesseFiltree);

  delay(200);
}