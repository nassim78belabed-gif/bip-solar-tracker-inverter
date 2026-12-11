// SPWM 50 Hz - 20 points - porteuse 7,8 kHz sur D9
// LCD I2C 16x2 : SDA->A4  SCL->A5  (adresse 0x27, sinon 0x3F)
// Le LCD est ecrit UNE seule fois dans setup() :
// rien dans loop() pour ne pas fausser les 50 Hz.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

int valeurs[] = {
  128, 167, 202, 230, 249,
  255, 249, 230, 202, 167,
  128, 89, 54, 26, 7,
  0, 7, 26, 54, 89
};

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.print("SPWM 50Hz 20pts");
  lcd.setCursor(0, 1);
  lcd.print("Porteuse 7,8kHz");

  pinMode(9, OUTPUT);
  // Timer1 en PWM rapide 8 bits
  TCCR1A = _BV(COM1A1) | _BV(WGM10);
  TCCR1B = _BV(WGM12) | _BV(CS11);   // /8 -> porteuse 7,8 kHz
}

void loop() {
  for (int i = 0; i < 20; i++) {
    OCR1A = valeurs[i];   // rapport cyclique = point du sinus
    delayMicroseconds(1000);   // 20 x 1000 us = 20 ms -> 50 Hz
  }
}
