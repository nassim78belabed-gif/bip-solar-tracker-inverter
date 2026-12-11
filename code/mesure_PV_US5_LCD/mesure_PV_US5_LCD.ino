// ==================================================================
//  SAE BIP - Groupe 6 - US5
//  Mesure de la TENSION, du COURANT et de la PUISSANCE
//  du panneau photovoltaïque avec un capteur INA219
// ==================================================================
//  Principe :
//   - l'INA219 est placé ENTRE le panneau et la charge (le condensateur) :
//     tout le courant du panneau passe à travers lui.
//   - à l'intérieur, il y a une toute petite résistance (le "shunt", 0,1 ohm).
//     Le courant crée une petite tension à ses bornes : U = R x I
//     -> le capteur mesure cette tension et en déduit le courant I.
//   - il mesure aussi la tension U du panneau.
//   - l'Arduino calcule la puissance : P = U x I
//   - le capteur parle à l'Arduino par l'I2C : 2 fils seulement
//     (SDA = les données, SCL = l'horloge qui donne le rythme)
//
//  Câblage :
//   INA219 VCC  -> 5V de l'Arduino
//   INA219 GND  -> GND de l'Arduino
//   INA219 SDA  -> A4
//   INA219 SCL  -> A5
//   LCD I2C 16x2 : SDA -> A4, SCL -> A5 (même bus, adresse 0x27 sinon 0x3F)
//   INA219 Vin+ -> + du panneau PV
//   INA219 Vin- -> + du condensateur
//   - du panneau et - du condensateur -> GND (masse commune obligatoire)
//
//  Attention :
//   - A4 et A5 sont pris par l'I2C -> les LDR restent sur A0 à A3
//   - l'INA219 supporte 26 V et 3,2 A maximum
//
//  Bibliothèques à installer : "Adafruit INA219" et "LiquidCrystal I2C"
//   (Outils > Gérer les bibliothèques > chercher "INA219")
// ==================================================================

#include <Wire.h>              // librairie de la liaison I2C (SDA / SCL)
#include <Adafruit_INA219.h>   // librairie du capteur : fonctions toutes prêtes
                               // pour lire la tension et le courant

#include <LiquidCrystal_I2C.h>  // librairie de l'écran LCD I2C

LiquidCrystal_I2C lcd(0x27, 16, 2);  // écran 16 colonnes x 2 lignes
Adafruit_INA219 capteur;       // on crée l'objet "capteur" qui représente notre INA219

void setup() {
  Serial.begin(9600);          // ouvre le moniteur série à 9600 bauds pour afficher les mesures

  lcd.init();                  // démarre l'écran
  lcd.backlight();             // allume le rétroéclairage

  capteur.begin();             // démarre le capteur (lance la communication I2C)

  // Calibre "petits courants" : 16 V et 400 mA maximum.
  // Notre panneau donne moins de 400 mA -> mesure du courant plus précise
  // (par défaut le capteur est réglé pour 32 V / 2 A, trop grand pour nous)
  capteur.setCalibration_16V_400mA();

  // Message de départ pour savoir que le programme a bien démarré
  Serial.println("=== Mesure du panneau PV (INA219) ===");
}

void loop() {
  // 1) Mesure de la tension du panneau, en volts
  float U = capteur.getBusVoltage_V();

  // 2) Mesure du courant, en milliampères
  //    (le capteur mesure la tension aux bornes du shunt
  //     et fait le calcul I = U / R tout seul)
  float I = capteur.getCurrent_mA();

  // 3) Calcul de la puissance : P = U x I
  //    volts x milliampères = milliwatts
  float P = U * I;

  // 4) Affichage clair, avec le nom et l'unité de chaque valeur
  //    exemple :  Tension = 5.12 V   |   Courant = 45.30 mA   |   Puissance = 231.94 mW
  Serial.print("Tension = ");
  Serial.print(U);
  Serial.print(" V   |   Courant = ");
  Serial.print(I);
  Serial.print(" mA   |   Puissance = ");
  Serial.print(P);
  Serial.println(" mW");   // println = retour à la ligne pour la mesure suivante

  // 5) Même chose sur le LCD
  //    ligne 1 : U=5.12V I=45.3mA     ligne 2 : P=231.94mW
  lcd.clear();
  lcd.print("U="); lcd.print(U, 2); lcd.print("V I="); lcd.print(I, 1); lcd.print("mA");
  lcd.setCursor(0, 1);
  lcd.print("P="); lcd.print(P, 2); lcd.print(" mW");

  // 6) Pause de 0,5 s : on fait donc 2 mesures par seconde
  delay(500);
}
