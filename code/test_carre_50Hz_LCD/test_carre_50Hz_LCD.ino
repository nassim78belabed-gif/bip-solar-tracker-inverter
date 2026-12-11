// Test US8/US9 : l'Arduino remplace le GBF -> carre 50 Hz sur D9
// LCD I2C 16x2 : SDA->A4  SCL->A5  (adresse 0x27, sinon 0x3F)
// LCD ecrit une seule fois dans setup() pour garder 50 Hz exacts.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.print("Carre 50 Hz D9");
  lcd.setCursor(0, 1);
  lcd.print("10ms 5V/10ms 0V");
  pinMode(9, OUTPUT);
}

void loop() {
  digitalWrite(9, HIGH);
  delay(10);            // 10 ms a 5 V
  digitalWrite(9, LOW);
  delay(10);            // 10 ms a 0 V  -> periode 20 ms = 50 Hz
}
