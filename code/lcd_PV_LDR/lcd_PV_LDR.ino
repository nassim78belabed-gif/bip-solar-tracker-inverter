// =============================================================
//  Affichage LCD I2C (PCF8574) : panneau PV (INA219) + 4 LDR
//  SAE BIP - Groupe 6
// -------------------------------------------------------------
//  Câblage :
//   LCD  : VCC->5V  GND->GND  SDA->A4  SCL->A5
//   INA219 : VCC->5V  GND->GND  SDA->A4  SCL->A5  (même bus I2C !)
//   LDR  : haut A1, bas A0, gauche A2, droite A3
//  Bibliothèques (Gestionnaire de bibliothèques) :
//   - "LiquidCrystal I2C" (Frank de Brabander)
//   - "Adafruit INA219"
// =============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_INA219.h>

// Adresse du LCD : 0x27 le plus souvent, sinon essaie 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);   // 16 colonnes, 2 lignes
Adafruit_INA219 capteur;              // adresse 0x40 par défaut

// Broches des LDR
const int LDR_HAUT   = A1;
const int LDR_BAS    = A0;
const int LDR_GAUCHE = A2;
const int LDR_DROITE = A3;

// On change de page toutes les 2 secondes
const unsigned long DUREE_PAGE = 2000;
unsigned long dernierChangement = 0;
int page = 0;   // 0 = panneau PV, 1 = LDR

void setup() {
  Serial.begin(9600);

  // Montage soudé : LDR vers 5V + 10 kOhm vers GND -> INPUT
  // (plus de lumière = valeur plus GRANDE)
  pinMode(LDR_HAUT,   INPUT);
  pinMode(LDR_BAS,    INPUT);
  pinMode(LDR_GAUCHE, INPUT);
  pinMode(LDR_DROITE, INPUT);

  lcd.init();        // démarre le LCD
  lcd.backlight();   // allume le rétroéclairage
  lcd.print("SAE BIP Gr6");
  lcd.setCursor(0, 1);
  lcd.print("Demarrage...");

  if (!capteur.begin()) {          // INA219 introuvable sur le bus I2C
    lcd.clear();
    lcd.print("INA219 absent !");
    while (1);                     // on bloque : vérifie le câblage
  }
  capteur.setCalibration_16V_400mA();  // plus précis pour les petits courants

  delay(1500);
  lcd.clear();
}

void loop() {
  // 1) Lire les mesures
  float tension   = capteur.getBusVoltage_V();   // en V
  float courant   = capteur.getCurrent_mA();     // en mA
  float puissance = tension * courant;           // en mW  (P = U x I)

  int haut   = analogRead(LDR_HAUT);
  int bas    = analogRead(LDR_BAS);
  int gauche = analogRead(LDR_GAUCHE);
  int droite = analogRead(LDR_DROITE);

  // 2) Changer de page toutes les 2 s (sans bloquer avec delay)
  if (millis() - dernierChangement > DUREE_PAGE) {
    page = 1 - page;          // 0 -> 1 -> 0 -> 1 ...
    dernierChangement = millis();
    lcd.clear();
  }

  // 3) Afficher la page
  if (page == 0) {
    // Ligne 1 : "U=1.52V I=1.20mA"
    lcd.setCursor(0, 0);
    lcd.print("U=");  lcd.print(tension, 2);  lcd.print("V ");
    lcd.print("I=");  lcd.print(courant, 1);  lcd.print("mA  ");
    // Ligne 2 : "P=1.82mW"
    lcd.setCursor(0, 1);
    lcd.print("P=");  lcd.print(puissance, 2); lcd.print("mW    ");
  } else {
    // Ligne 1 : "H:627  B:223"   Ligne 2 : "G:809  D:224"
    lcd.setCursor(0, 0);
    lcd.print("H:"); lcd.print(haut);   lcd.print("  ");
    lcd.setCursor(8, 0);
    lcd.print("B:"); lcd.print(bas);    lcd.print("  ");
    lcd.setCursor(0, 1);
    lcd.print("G:"); lcd.print(gauche); lcd.print("  ");
    lcd.setCursor(8, 1);
    lcd.print("D:"); lcd.print(droite); lcd.print("  ");
  }

  // 4) Même chose au moniteur série (pratique pour comparer)
  Serial.print("U="); Serial.print(tension, 2);
  Serial.print("V I="); Serial.print(courant, 2);
  Serial.print("mA P="); Serial.print(puissance, 2);
  Serial.print("mW | H="); Serial.print(haut);
  Serial.print(" B="); Serial.print(bas);
  Serial.print(" G="); Serial.print(gauche);
  Serial.print(" D="); Serial.println(droite);

  delay(250);   // 4 rafraîchissements par seconde
}
