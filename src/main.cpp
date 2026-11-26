/*
 * Orologio moderno
 * STM32 Nucleo-64 C031C6 + OLED SSD1306 128x64 (I2C) + RTC DS1307 (I2C)
 *
 * Pulsante MODE (PA0): normale -> regola ore -> regola minuti -> normale
 * Pulsante +    (PA1): incrementa il campo selezionato
 */
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

// Display SSD1306 128x64, I2C hardware, buffer completo (1 KB di RAM)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

#define DS1307_ADDR 0x68
const int BTN_MODE = PA0;   // pulsante blu
const int BTN_PLUS = PA1;   // pulsante verde (A1)

uint8_t ore, minuti, secondi, giorno, mese;
uint16_t anno;
uint8_t modo = 0;           // 0 = normale, 1 = regola ore, 2 = regola minuti
uint32_t tMode = 0, tPlus = 0;
const char* giorni[] = {"DOM", "LUN", "MAR", "MER", "GIO", "VEN", "SAB"};

uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

// Scrive un numero 0..99 come due cifre ("07") senza usare snprintf,
// che da solo occuperebbe diversi KB della flash da 32 KB.
char* due(char* p, uint8_t v) { p[0] = '0' + v / 10; p[1] = '0' + v % 10; p[2] = 0; return p + 2; }

// ---------- DS1307 ----------
void leggiRTC() {
  Wire.beginTransmission(DS1307_ADDR);
  Wire.write(0);                        // parte dal registro 0 (secondi)
  Wire.endTransmission();
  Wire.requestFrom((uint8_t)DS1307_ADDR, (uint8_t)7);
  secondi = bcd2dec(Wire.read() & 0x7F);
  minuti  = bcd2dec(Wire.read());
  ore     = bcd2dec(Wire.read() & 0x3F);
  Wire.read();                          // giorno settimana (lo calcoliamo noi)
  giorno  = bcd2dec(Wire.read());
  mese    = bcd2dec(Wire.read() & 0x1F);
  anno    = 2000 + bcd2dec(Wire.read());
}

void scriviOra(uint8_t h, uint8_t m, uint8_t s) {
  Wire.beginTransmission(DS1307_ADDR);
  Wire.write(0);
  Wire.write(dec2bcd(s));               // bit 7 = 0 -> orologio in marcia
  Wire.write(dec2bcd(m));
  Wire.write(dec2bcd(h));               // formato 24h
  Wire.endTransmission();
}

// Algoritmo di Sakamoto: 0 = domenica
uint8_t giornoSettimana(uint16_t y, uint8_t m, uint8_t d) {
  static const uint8_t t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 1 || m > 12) return 0;
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

// ---------- Pulsanti (antirimbalzo 250 ms, ripetizione se tenuto premuto) ----------
bool premuto(int pin, uint32_t &ultimo) {
  if (digitalRead(pin) == LOW && millis() - ultimo > 250) {
    ultimo = millis();
    return true;
  }
  return false;
}

void setup() {
  pinMode(BTN_MODE, INPUT_PULLUP);
  pinMode(BTN_PLUS, INPUT_PULLUP);

  Wire.setSDA(PB9);    // D14
  Wire.setSCL(PB8);    // D15
  Wire.begin();
  oled.begin();

  // Se l'RTC è fermo (bit CH = 1), lo avvio
  Wire.beginTransmission(DS1307_ADDR);
  Wire.write(0);
  Wire.endTransmission();
  Wire.requestFrom((uint8_t)DS1307_ADDR, (uint8_t)1);
  uint8_t s = Wire.read();
  if (s & 0x80) {
    leggiRTC();
    scriviOra(ore, minuti, 0);
  }
}

void loop() {
  leggiRTC();

  // --- Gestione pulsanti ---
  if (premuto(BTN_MODE, tMode)) modo = (modo + 1) % 3;
  if (modo && premuto(BTN_PLUS, tPlus)) {
    if (modo == 1) ore = (ore + 1) % 24;
    else           minuti = (minuti + 1) % 60;
    scriviOra(ore, minuti, 0);
    secondi = 0;
  }

  char buf[24];
  oled.clearBuffer();

  // --- Riga in alto: data ---
  oled.setFont(u8g2_font_6x10_tr);
  // Compone "GIO 26/11/2026" carattere per carattere
  const char* g = giorni[giornoSettimana(anno, mese, giorno)];
  char* p = buf;
  while (*g) *p++ = *g++;
  *p++ = ' ';
  p = due(p, giorno); *p++ = '/';
  p = due(p, mese);   *p++ = '/';
  p = due(p, anno / 100);
  due(p, anno % 100);
  oled.drawStr(0, 9, buf);
  if (modo) oled.drawStr(110, 9, modo == 1 ? "HH" : "MM");

  // --- Ora grande ---
  oled.setFont(u8g2_font_logisoso32_tn);
  char hh[3], mm[3];
  due(hh, ore);
  due(mm, minuti);
  int wH = oled.getStrWidth(hh);
  int wC = oled.getStrWidth(":");
  int wM = oled.getStrWidth(mm);
  int x  = (128 - (wH + wC + wM + 4)) / 2;
  int y  = 48;

  bool lampeggio = (millis() / 400) % 2;
  if (!(modo == 1 && lampeggio)) oled.drawStr(x, y, hh);
  if (modo || secondi % 2 == 0)  oled.drawStr(x + wH + 2, y, ":");   // due punti pulsanti
  if (!(modo == 2 && lampeggio)) oled.drawStr(x + wH + wC + 4, y, mm);

  // --- Barra dei secondi ---
  oled.drawRFrame(0, 55, 100, 9, 3);
  oled.drawRBox(0, 55, 8 + secondi * 92 / 59, 9, 3);
  oled.setFont(u8g2_font_6x10_tr);
  due(buf, secondi);
  oled.drawStr(110, 63, buf);

  oled.sendBuffer();
  delay(50);
}
