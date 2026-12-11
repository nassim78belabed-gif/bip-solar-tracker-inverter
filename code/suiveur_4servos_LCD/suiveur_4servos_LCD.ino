// ==================================================================
//  SAE BIP - Groupe 6
//  Suiveur de lumière avec 4 SERVOS (base, épaule, coude, poignet), 4 LDR et PID
//  + [LCD] écran LCD I2C 16x2 qui affiche les PREUVES pendant la démo :
//     page 1 : tension, courant, puissance du panneau (INA219)
//     page 2 : les 4 LDR
//     page 3 : les angles de la base et du poignet
//  LCD et INA219 sur le même bus I2C : SDA -> A4, SCL -> A5
//   - le poignet réagit vite (PID vertical)
//   - l'épaule et le coude l'aident doucement : quand le poignet s'écarte
//     de 90°, ils tournent dans le même sens pour le ramener vers 90°
//     -> tout le bras se penche vers la lampe, le poignet garde de la marge
//   - axe VERTICAL   : poignet M4, LDR haut (A1) / bas (A0)
//   - axe HORIZONTAL : base M1,    LDR gauche (A2) / droite (A3)
// ==================================================================
//  Même code que suiveur_2axes_PD, avec un terme I en plus.
//  Les lignes ajoutées pour le I sont marquées  // [I]
//
//  Rôle du I : RATTRAPER la petite erreur qui reste.
//   On additionne l'erreur à chaque tour (integrale += erreur).
//   Si une petite erreur dure longtemps, la somme grossit et pousse
//   le bras jusqu'à ce que l'erreur disparaisse.
//  Anti-windup (pour que la somme ne s'emballe pas) :
//   - la somme est limitée à +/- integMax
//   - on n'additionne plus quand le bras est en butée ou que le pas est déjà au max
//   - la somme est remise à 0 quand on entre dans la zone morte (cible atteinte)
//
//  Câblage : 10 kOhm vers GND sur chaque entrée, 5V commun (INPUT)
//   -> PLUS il y a de lumière, PLUS la valeur lue est HAUTE
//
//  Réglage en direct par le moniteur série (115200 bauds), ex :
//   p0.04   i0.001   d0.03   z12   m3   (puis Entrée)  -- 115200 bauds !
//
//  Erreur NORMALISEE : 1000 * (a - b) / (a + b)
//   -> même si la lampe est loin (peu de lumière), l'erreur reste assez
//      grande pour que le bras suive.
// ==================================================================

#include <Braccio.h>
#include <Servo.h>
#include <Wire.h>                // [LCD] bus I2C
#include <LiquidCrystal_I2C.h>   // [LCD] écran 16x2
#include <Adafruit_INA219.h>     // [LCD] tension / courant du panneau

LiquidCrystal_I2C lcd(0x27, 16, 2);   // [LCD] adresse 0x27 (sinon essayer 0x3F)
Adafruit_INA219 ina;                  // [LCD] INA219, adresse 0x40
bool inaOK = false;                   // [LCD] false si l'INA219 ne répond pas
int page = 0;                         // [LCD] page affichée (0, 1 ou 2)
unsigned long dernierePage = 0;       // [LCD] change de page toutes les 2 s

// La librairie Braccio exige que ces 6 objets Servo existent
Servo base;        // M1 : rotation de la base (axe horizontal)
Servo shoulder;    // M2 : épaule
Servo elbow;       // M3 : coude
Servo wrist_rot;   // M5 : rotation du poignet
Servo wrist_ver;   // M4 : poignet vertical (axe vertical)
Servo gripper;     // M6 : pince

// ---- Broches des LDR (câblage RJ45) ----
const int LDR_HAUT   = A1;
const int LDR_BAS    = A0;
const int LDR_GAUCHE = A2;
const int LDR_DROITE = A3;

// ---- Réglages ----
float Kp = 0.03;      // gain P : vitesse de réaction (erreur normalisée -> plus grand qu'avant)
float Ki = 0.001;     // [I] gain I : rattrape l'erreur qui reste (0 -> code PD)
float Kd = 0.03;      // gain D : force du freinage
float integMax = 500; // [I] limite de la somme des erreurs (anti-windup)
int zoneMorte = 12;   // le bras REPART seulement si l'erreur dépasse cette valeur
int zoneCentre = 3;   // [C] une fois parti, le bras continue jusqu'à ce que l'erreur soit sous cette valeur
                      //     (hystérésis : il finit bien centré sur la lampe, sans trembler au repos)
float pasMax = 2;     // correction maximale par tour de boucle (en degrés)
int sensV = 1;        // -1 si le poignet fuit la lampe (log du 10/12 13h36 : avec -1 il fuyait)
int sensH = -1;       // -1 si la base fuit la lampe (log du 10/12 11h29 : avec +1 elle fuyait)

// ---- [4S] Aide de l'épaule (M2) et du coude (M3) ----
float kBras = 0.01;      // [4S] vitesse d'aide (0 = bras fixe, comme la version 2 axes)
int seuilBras = 10;      // [4S] le bras aide seulement si le poignet est à plus de 10° de 90°
int sensBras = 1;        // [4S] version validée par Nassim le 10/12 (avec -1 c'était bien pire)
const int E_MIN = 50, E_MAX = 130;   // [4S] limites prudentes de l'épaule (évite la table)
const int C_MIN = 50, C_MAX = 130;   // [4S] limites prudentes du coude
int compteButeeH = 0;    // [AB] nombre de tours où la base pousse contre sa butée
const int BUTEE_MAX = 60;// [AB] ~2 s bloquée en butée -> on la ramène au centre
float angleE = 90;       // [4S] épaule M2
float angleC = 90;       // [4S] coude M3

// ---- Limites des servos ----
const int V_MIN = 10, V_MAX = 170;
const int H_MIN = 20, H_MAX = 160;

// ---- Variables globales ----
float angleV = 90;
float angleH = 90;
int offsetV = 0;
int offsetH = 0;
int erreurV_prec = 0;
int erreurH_prec = 0;
float integV = 0;     // [I] somme des erreurs verticales
float integH = 0;     // [I] somme des erreurs horizontales
bool actifV = false;  // [C] true = le poignet est en train de se centrer
bool actifH = false;  // [C] true = la base est en train de se centrer

int lireMoyenne(int broche) {
  long somme = 0;
  for (int i = 0; i < 5; i++) {
    somme = somme + analogRead(broche);
  }
  return somme / 5;
}

// Erreur normalisée entre 2 LDR : 1000*(a-b)/(a+b), entre -1000 et 1000
int erreurNorm(int a, int b) {
  return (int)(1000L * (a - b) / (a + b + 1));
}

// Un pas de régulation PID pour un axe. Renvoie la nouvelle valeur de l'angle.
float pasPID(int erreur, int variation, float &integ, bool &actif, float angle,
             int sens, int angleMin, int angleMax) {
  // [C] hystérésis : on démarre au-dessus de zoneMorte, on s'arrête sous zoneCentre
  if (!actif && abs(erreur) >= zoneMorte) actif = true;
  if (actif && abs(erreur) <= zoneCentre) actif = false;
  if (!actif) {
    integ = 0;                                     // [I] cible atteinte : on vide la somme
    return angle;
  }
  float corr = sens * (Kp * erreur + Ki * integ + Kd * variation);
  float corrLim = constrain(corr, -pasMax, pasMax);

  // [I] anti-windup : on n'additionne que si le pas n'est pas saturé
  //     et que le bras n'est pas bloqué en butée dans le sens de la correction
  bool sature = (corr != corrLim);
  bool enButee = (angle <= angleMin && corrLim < 0) || (angle >= angleMax && corrLim > 0);
  if (!sature && !enButee) {
    integ = constrain(integ + erreur, -integMax, integMax);
  }
  return constrain(angle + corrLim, angleMin, angleMax);
}

// [LCD] Affiche une page de mesures (appelé 2 fois par seconde)
void afficherLCD() {
  if (millis() - dernierePage > 2000) { page = (page + 1) % 3; dernierePage = millis(); lcd.clear(); }

  if (page == 0) {                                  // panneau PV
    float U = inaOK ? ina.getBusVoltage_V() : 0;    // en V
    float I = inaOK ? ina.getCurrent_mA()   : 0;    // en mA
    lcd.setCursor(0, 0);
    lcd.print("U="); lcd.print(U, 2); lcd.print("V I="); lcd.print(I, 1); lcd.print("  ");
    lcd.setCursor(0, 1);
    lcd.print("P="); lcd.print(U * I, 2); lcd.print("mW     ");   // P = U x I
  } else if (page == 1) {                           // les 4 LDR
    lcd.setCursor(0, 0);
    lcd.print("H:"); lcd.print(analogRead(LDR_HAUT));   lcd.print("  ");
    lcd.setCursor(8, 0);
    lcd.print("B:"); lcd.print(analogRead(LDR_BAS));    lcd.print("  ");
    lcd.setCursor(0, 1);
    lcd.print("G:"); lcd.print(analogRead(LDR_GAUCHE)); lcd.print("  ");
    lcd.setCursor(8, 1);
    lcd.print("D:"); lcd.print(analogRead(LDR_DROITE)); lcd.print("  ");
  } else {                                          // angles des servos
    lcd.setCursor(0, 0);
    lcd.print("Base   ="); lcd.print((int)angleH); lcd.print((char)223); lcd.print("   ");
    lcd.setCursor(0, 1);
    lcd.print("Poignet="); lcd.print((int)angleV); lcd.print((char)223); lcd.print("   ");
  }
}

// Lecture des réglages envoyés par le moniteur série
void lireReglages() {
  if (!Serial.available()) return;
  char c = Serial.read();
  float v = Serial.parseFloat();
  switch (c) {
    case 'p': Kp = v; break;
    case 'i': Ki = v; integV = 0; integH = 0; break;
    case 'd': Kd = v; break;
    case 'z': zoneMorte = (int)v; break;
    case 'm': pasMax = v; break;
    case 'c': zoneCentre = (int)v; break;
    case 'b': kBras = v; break;                       // [4S] ex : b0.01, b0 pour bloquer le bras
    default: return;
  }
  while (Serial.available()) Serial.read();
  Serial.print(">> Kp="); Serial.print(Kp, 4);
  Serial.print(" Ki="); Serial.print(Ki, 4);
  Serial.print(" Kd="); Serial.print(Kd, 4);
  Serial.print(" zone="); Serial.print(zoneMorte);
  Serial.print(" pasMax="); Serial.println(pasMax);
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(50);

  pinMode(LDR_HAUT,   INPUT);
  pinMode(LDR_BAS,    INPUT);
  pinMode(LDR_GAUCHE, INPUT);
  pinMode(LDR_DROITE, INPUT);

  lcd.init();                          // [LCD]
  lcd.backlight();
  lcd.print("SAE BIP Gr6");
  inaOK = ina.begin();                 // [LCD]
  if (inaOK) ina.setCalibration_16V_400mA();
  lcd.setCursor(0, 1);
  lcd.print(inaOK ? "INA219 OK" : "INA219 absent");

  Braccio.begin();
  //                  (délai, M1, M2, M3, M4, M5, M6)
  Braccio.ServoMovement(20,   90, 90, 90, 90, 90, 73);

  // ---- Calibration : sans lampe + FEUILLE BLANCHE sur les LDR ! ----
  // [CV] Calibration VERIFIEE : avec la feuille, les offsets restent petits
  //      (moins de 300). S'ils sont énormes, la feuille n'était pas posée :
  //      on recommence (5 essais max, ensuite offsets = 0).
  const int OFFSET_MAX = 300;
  for (int essai = 1; essai <= 5; essai++) {
    Serial.println("Calibration : eloigne la lampe et pose une feuille blanche sur les LDR...");
    lcd.clear(); lcd.print("Calibration :");   // [LCD]
    lcd.setCursor(0, 1); lcd.print("feuille blanche");
    for (int s = 5; s > 0; s--) {
      Serial.print(s); Serial.println("...");
      delay(1000);
    }

    long sommeV = 0;
    long sommeH = 0;
    for (int i = 0; i < 20; i++) {
      sommeV = sommeV + erreurNorm(analogRead(LDR_HAUT),   analogRead(LDR_BAS));
      sommeH = sommeH + erreurNorm(analogRead(LDR_GAUCHE), analogRead(LDR_DROITE));
      delay(10);
    }
    offsetV = sommeV / 20;
    offsetH = sommeH / 20;

    Serial.print("offsetV = "); Serial.print(offsetV);
    Serial.print("  offsetH = "); Serial.println(offsetH);
    if (abs(offsetV) <= OFFSET_MAX && abs(offsetH) <= OFFSET_MAX) break;   // calibration OK

    Serial.println(">> offsets trop grands : la feuille n'est pas posee ? On recommence.");
    if (essai == 5) { offsetV = 0; offsetH = 0; Serial.println(">> 5 essais rates : offsets mis a 0"); }
  }
  Serial.println("Calibration finie : enleve la feuille !");
  lcd.clear(); lcd.print("Calibration OK"); // [LCD]
  lcd.setCursor(0, 1); lcd.print("Enleve la feuille");
  delay(3000);
}

void loop() {
  lireReglages();

  // 1) Mesure des 4 LDR
  int haut   = lireMoyenne(LDR_HAUT);
  int bas    = lireMoyenne(LDR_BAS);
  int gauche = lireMoyenne(LDR_GAUCHE);
  int droite = lireMoyenne(LDR_DROITE);

  // 2) Erreurs corrigées par les offsets
  int erreurV = erreurNorm(haut, bas) - offsetV;
  int erreurH = erreurNorm(gauche, droite) - offsetH;

  // 3) Variation (D)
  int variationV = erreurV - erreurV_prec;
  int variationH = erreurH - erreurH_prec;
  erreurV_prec = erreurV;
  erreurH_prec = erreurH;

  // 4) PID sur chaque axe
  angleV = pasPID(erreurV, variationV, integV, actifV, angleV, sensV, V_MIN, V_MAX);
  angleH = pasPID(erreurH, variationH, integH, actifH, angleH, sensH, H_MIN, H_MAX);

  // [AB] Anti-blocage de la base : si elle reste collée à une butée en poussant
  //      encore dans le même sens, la lampe n'est pas de ce côté-là
  //      -> on la ramène au centre (90°) pour qu'elle cherche à nouveau
  bool pousseButee = (angleH >= H_MAX && sensH * erreurH > 0) || (angleH <= H_MIN && sensH * erreurH < 0);
  if (pousseButee && abs(erreurH) >= zoneMorte) compteButeeH++; else compteButeeH = 0;
  if (compteButeeH > BUTEE_MAX) {
    angleH = 90; integH = 0; actifH = false; compteButeeH = 0;
    Serial.println(">> base bloquee en butee : retour au centre");
  }

  // 5) [4S] L'épaule et le coude aident le poignet à revenir vers 90°
  float ecart = angleV - 90;
  if (abs(ecart) > seuilBras) {
    float aide = sensBras * kBras * ecart;        // même aide pour l'épaule et le coude
    angleE = constrain(angleE + aide, E_MIN, E_MAX);
    angleC = constrain(angleC + aide, C_MIN, C_MAX);
  }

  // 6) Commande : M1 base, M2 épaule, M3 coude, M4 poignet
  Braccio.ServoMovement(10, (int)angleH, (int)angleE, (int)angleC, (int)angleV, 90, 73);

  // [LCD] Écran mis à jour 2 fois par seconde (l'écran est lent)
  static unsigned long dernierLCD = 0;
  if (millis() - dernierLCD > 500) { afficherLCD(); dernierLCD = millis(); }

  // 7) Affichage (1 tour sur 4 : l'envoi série ralentit la boucle)
  static byte compteur = 0;
  if (++compteur < 4) { delay(10); return; }
  compteur = 0;
  Serial.print("eV=");      Serial.print(erreurV);
  Serial.print(" iV=");     Serial.print(integV, 0);
  Serial.print(" angleV="); Serial.print(angleV);
  Serial.print(" | eH=");   Serial.print(erreurH);
  Serial.print(" iH=");     Serial.print(integH, 0);
  Serial.print(" angleH="); Serial.print(angleH);
  Serial.print(" | E=");    Serial.print(angleE);
  Serial.print(" C=");      Serial.println(angleC);

  delay(10);
}
