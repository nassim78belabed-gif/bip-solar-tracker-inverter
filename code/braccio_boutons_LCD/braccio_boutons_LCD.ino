// =============================================================
//  Bouger le bras Braccio à la main avec 4 boutons poussoirs
//  Base (M1) : gauche / droite     Poignet (M4) : haut / bas
// -------------------------------------------------------------
//  Câblage : chaque bouton entre la broche et GND (pas de résistance,
//  on utilise INPUT_PULLUP). Bouton appuyé -> la broche lit LOW.
//   D2 = base gauche   D4 = base droite
//   D7 = poignet haut  D8 = poignet bas
//  LCD I2C 16x2 : SDA->A4  SCL->A5  (adresse 0x27, sinon 0x3F)
//  Broches à NE PAS utiliser : 3,5,6,9,10,11 (moteurs du shield),
//  12 (soft start), A4/A5 (I2C), A0-A3 (LDR), 0/1 (USB).
// =============================================================
#include <Braccio.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

Servo base, shoulder, elbow, wrist_rot, wrist_ver, gripper;

const int BTN_GAUCHE = 2;
const int BTN_DROITE = 4;
const int BTN_HAUT   = 7;
const int BTN_BAS    = 8;

int angleBase    = 90;   // M1
int anglePoignet = 90;   // M4
const int PAS    = 2;    // degrés ajoutés à chaque tour de boucle

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  pinMode(BTN_GAUCHE, INPUT_PULLUP);
  pinMode(BTN_DROITE, INPUT_PULLUP);
  pinMode(BTN_HAUT,   INPUT_PULLUP);
  pinMode(BTN_BAS,    INPUT_PULLUP);

  Braccio.begin();
  Braccio.ServoMovement(20, angleBase, 90, 90, anglePoignet, 90, 73);
}

void loop() {
  // 1) Lire les boutons (LOW = appuyé)
  if (digitalRead(BTN_GAUCHE) == LOW) angleBase    -= PAS;
  if (digitalRead(BTN_DROITE) == LOW) angleBase    += PAS;
  if (digitalRead(BTN_HAUT)   == LOW) anglePoignet += PAS;
  if (digitalRead(BTN_BAS)    == LOW) anglePoignet -= PAS;

  // 2) Rester dans les limites pour ne pas forcer en butée
  angleBase    = constrain(angleBase,    0, 180);
  anglePoignet = constrain(anglePoignet, 0, 180);

  // 3) Envoyer au bras (M1..M6)
  Braccio.ServoMovement(10, angleBase, 90, 90, anglePoignet, 90, 73);

  // 4) Afficher
  Serial.print("Base M1 = ");   Serial.print(angleBase);
  Serial.print("  |  Poignet M4 = "); Serial.println(anglePoignet);

  // LCD (espaces à la fin pour effacer les anciens chiffres)
  lcd.setCursor(0, 0);
  lcd.print("Base M1   : "); lcd.print(angleBase);    lcd.print("  ");
  lcd.setCursor(0, 1);
  lcd.print("Poignet M4: "); lcd.print(anglePoignet); lcd.print("  ");

  delay(30);   // vitesse : plus petit = plus rapide
}
