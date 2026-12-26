/* Speech synthesizer for the TTGO T-Display (original ESP32).
 *
 * Audio: GPIO25 (DAC1), 8-bit, 16 kHz. Serial: 115200 baud.
 * GPIO0 button: short press speaks a greeting, hold 1 s for the Gettysburg
 * Address. Press either button to stop. GPIO35 starts the Address at once.
 * synth.c and text.c are the same files the Nucleo version uses.
 */
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "driver/dac_continuous.h"

extern "C" {
#include "synth.h"
#include "text.h"
}
#include "gettysburg.h"

#define BTN1 0
#define BTN2 35
#define BL   4
#define LONG_PRESS_MS 1000
#define DEMO "HH AX L OW1 , AY1 AE M AX T IY1 T IY1 JH IY1 OW1 ."

static SPIClass spi(VSPI);
static Adafruit_ST7789 tft(&spi, 5, 16, 23);   /* CS, DC, RST */
static dac_continuous_handle_t dac;

/* ---------- screen ---------- */
static void show(const char *title, const char *text)
{
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(0, 0);
  tft.print(title);

  /* word wrap: 20 characters across at this size */
  tft.setTextColor(ST77XX_WHITE);
  int col = 0, y = 24;
  const char *p = text;
  while (*p && y < 135 - 15) {
    while (*p == ' ') p++;
    int n = strcspn(p, " ");
    if (col && col + 1 + n > 20) { col = 0; y += 18; }
    if (col) col++;
    tft.setCursor(col * 12, y);
    for (int i = 0; i < n; i++) tft.print(p[i]);
    col += n;
    p += n;
  }
}

static void idleScreen()
{
  show("TTGO speech", "Type in the serial window, or press the button. Hold it for Gettysburg.");
}

/* ---------- audio ---------- */
static uint8_t block[512];
static int fill;
static bool reciting, stopped, released;

static bool pressed() { return !digitalRead(BTN1) || !digitalRead(BTN2); }

static void flushBlock()
{
  if (fill) dac_continuous_write(dac, block, fill, NULL, -1);
  fill = 0;
}

static void play(int v)
{
  if (reciting) {
    if (!pressed()) released = true;
    else if (released) stopped = true;
    if (stopped) return;
  }
  block[fill++] = 128 + ((v + 8) >> 4);        /* +/-2000 -> 8 bits */
  if (fill == sizeof block) flushBlock();
}

static void sendSample(int v)
{
  uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) };
  Serial.write(b, 2);
}

/* English text, or phonemes if the line starts with '[' */
static const char *toPhonemes(char *line)
{
  static char ph[3000];
  while (*line == ' ') line++;
  if (*line != '[') {
    text_to_phonemes(line, ph, sizeof ph);
    return ph;
  }
  char *end = strchr(++line, ']');
  if (end) *end = 0;
  return line;
}

static void say(const char *phonemes, bool dump)
{
  const char *bad = "";
  int n = synth_prepare(phonemes, &bad);
  if (n < 0) {
    Serial.printf("unknown phoneme: %s\r\n", bad);
    return;
  }
  if (dump) {
    Serial.printf("PCM %d\r\n", n);
    synth_run(sendSample);
  } else {
    dac_continuous_enable(dac);
    fill = 0;
    synth_run(play);
    /* push silence through so the last sound is not cut off */
    for (int i = 0; i < 2048; i++) play(0);
    flushBlock();
    delay(20);
    dac_continuous_disable(dac);
  }
  Serial.println("ok");
}

static void sayLine(char *line)
{
  show("Saying:", line);
  say(toPhonemes(line), false);
  idleScreen();
}

static void recite()
{
  reciting = true;
  stopped = released = false;
  for (int i = 0; i < GETTYSBURG_PIECES && !stopped; i++) {
    static char piece[128], title[24];
    strlcpy(piece, gettysburg[i], sizeof piece);
    snprintf(title, sizeof title, "Gettysburg %d/%d", i + 1, GETTYSBURG_PIECES);
    show(title, piece);
    say(toPhonemes(piece), false);
  }
  reciting = false;
  while (pressed()) delay(10);
  idleScreen();
}

static void help()
{
  Serial.print("\r\nTTGO speech synthesizer. Audio on GPIO25.\r\n"
               "Type English and press Enter. Phonemes go in [brackets].\r\n"
               "/p 110 pitch Hz   /s 100 speed %   /f 100 voice size %\r\n"
               "/w 1 whisper      /t <text> show phonemes      /h help\r\n"
               "/g recite the Gettysburg Address\r\n");
}

static void command(char *l)
{
  int v = atoi(l + 2);
  switch (l[1]) {
    case 'p': if (v >= 50 && v <= 400) voice.pitch = v; break;
    case 's': if (v >= 30 && v <= 300) voice.speed = v; break;
    case 'f': if (v >= 70 && v <= 150) voice.size = v; break;
    case 'w': voice.whisper = v != 0; break;
    case 'g': recite(); return;
    case 'd': say(toPhonemes(l + 2), true); return;
    case 't': Serial.println(toPhonemes(l + 2)); break;
    default:  help(); return;
  }
  Serial.println("ok");
}

void setup()
{
  Serial.setRxBufferSize(1024);
  Serial.begin(115200);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT);
  pinMode(BL, OUTPUT);
  digitalWrite(BL, HIGH);

  spi.begin(18, -1, 19, 5);
  tft.init(135, 240);
  tft.setRotation(1);

  dac_continuous_config_t cfg = {};
  cfg.chan_mask = DAC_CHANNEL_MASK_CH0;          /* GPIO25 */
  cfg.desc_num = 4;
  cfg.buf_size = 1024;
  cfg.freq_hz = FS;
  cfg.clk_src = DAC_DIGI_CLK_SRC_APLL;           /* needed for 16 kHz */
  cfg.chan_mode = DAC_CHANNEL_MODE_SIMUL;
  ESP_ERROR_CHECK(dac_continuous_new_channels(&cfg, &dac));

  idleScreen();
  help();
}

void loop()
{
  static char line[512];
  static unsigned len;

  if (!digitalRead(BTN2)) {
    recite();
  }
  if (!digitalRead(BTN1)) {
    uint32_t t = millis();
    while (!digitalRead(BTN1) && millis() - t < LONG_PRESS_MS) delay(5);
    if (millis() - t >= LONG_PRESS_MS) recite();
    else if (millis() - t > 20) {
      static char hello[] = "[" DEMO "]";
      char copy[sizeof hello];
      memcpy(copy, hello, sizeof hello);
      show("Saying:", "Hello, I am a TTGO.");
      say(toPhonemes(copy), false);
      idleScreen();
    }
    while (!digitalRead(BTN1)) delay(10);
  }

  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (!len) continue;
      line[len] = 0;
      len = 0;
      Serial.println();
      if (line[0] == '/') command(line);
      else sayLine(line);
    } else if (c == 8 || c == 127) {
      if (len) { len--; Serial.print("\b \b"); }
    } else if (len < sizeof line - 1) {
      line[len++] = c;
      Serial.write(c);
    }
  }
}
