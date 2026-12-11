// =============================================================
//  Piloter le Braccio depuis le moniteur série
//  Tape par ex. :  1 120   -> moteur M1 (base) à 120°
//                  4 60    -> moteur M4 (poignet vertical) à 60°
//                  0       -> tous les moteurs à 90° (position droite)
//  Moniteur série : 9600 bauds, "Nouvelle ligne"
//  LCD I2C 16x2 : SDA->A4  SCL->A5  (adresse 0x27, sinon 0x3F)
// =============================================================
#include <Braccio.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Objets obligatoires pour la bibliothèque Braccio
Servo base, shoulder, elbow, wrist_rot, wrist_ver, gripper;

// Angles actuels des 6 moteurs (M1..M6), au départ bras droit
int angle[7] = {0, 90, 90, 90, 90, 90, 73};   // angle[0] inutilisé

// Limites de chaque moteur (doc Braccio)
int minA[7] = {0, 0, 15, 0, 0, 0, 10};
int maxA[7] = {0, 180, 165, 180, 180, 180, 73};

void bouger() {
  // ServoMovement(vitesse, M1, M2, M3, M4, M5, M6)
  Braccio.ServoMovement(20, angle[1], angle[2], angle[3],
                            angle[4], angle[5], angle[6]);
}

void afficher() {
  Serial.print("M1="); Serial.print(angle[1]);
  Serial.print(" M2="); Serial.print(angle[2]);
  Serial.print(" M3="); Serial.print(angle[3]);
  Serial.print(" M4="); Serial.print(angle[4]);
  Serial.print(" M5="); Serial.print(angle[5]);
  Serial.print(" M6="); Serial.println(angle[6]);

  // LCD  ligne 1 : M1 M2 M3   ligne 2 : M4 M5 M6
  lcd.clear();
  lcd.print("M123:");
  lcd.print(angle[1]); lcd.print(" "); lcd.print(angle[2]); lcd.print(" "); lcd.print(angle[3]);
  lcd.setCursor(0, 1);
  lcd.print("M456:");
  lcd.print(angle[4]); lcd.print(" "); lcd.print(angle[5]); lcd.print(" "); lcd.print(angle[6]);
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  Braccio.begin();          // soft start (broche 12) + position de départ
  bouger();
  Serial.println("Tape : numero_moteur angle   (ex: 1 120)  ou 0 pour tout a 90");
  afficher();
}

void loop() {
  if (Serial.available()) {
    int moteur = Serial.parseInt();        // 1er nombre tapé
    if (moteur == 0) {                      // 0 = remise à 90°
      for (int i = 1; i <= 5; i++) angle[i] = 90;
      angle[6] = 73;
    } else if (moteur >= 1 && moteur <= 6) {
      int a = Serial.parseInt();            // 2e nombre tapé
      angle[moteur] = constrain(a, minA[moteur], maxA[moteur]);
    } else {
      Serial.println("Moteur entre 1 et 6 !");
    }
    while (Serial.available()) Serial.read();   // vide le reste de la ligne
    bouger();
    afficher();
  }
}
