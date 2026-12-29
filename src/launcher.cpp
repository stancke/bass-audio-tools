#include "launcher.h"
#include <cstring>
#include "version.h"
#include "apps/apps.h"
#include "hw/board.h"
#include "services/settings.h"
#include "services/ui.h"

namespace launcher {

// Icons are drawn with simple shapes around the centre point (x, y),
// about 64 x 56 pixels.
typedef void (*IconFn)(M5Canvas &c, int x, int y);

static void iconDecibel(M5Canvas &c, int x, int y) {
  y += 14;
  // scale: green, yellow, red part of a half circle (0 degrees = right, clockwise)
  c.fillArc(x, y, 26, 31, 180, 265, GREEN);
  c.fillArc(x, y, 26, 31, 270, 315, YELLOW);
  c.fillArc(x, y, 26, 31, 320, 360, RED);
  c.drawWideLine(x, y, x + 15, y - 20, 1.5f, WHITE);    // needle
  c.fillCircle(x, y, 4, WHITE);
  c.setTextSize(2);
  c.setTextColor(WHITE);
  c.setCursor(x - 11, y - 1 + 6);
  c.print("dB");
}

static void iconTuner(M5Canvas &c, int x, int y) {
  // big note name above a cents scale with a green centre
  c.setTextSize(4);
  c.setTextColor(WHITE);
  c.setCursor(x - 11, y - 26);
  c.print("A");
  int sy = y + 16;
  c.drawFastHLine(x - 30, sy, 61, DARKGREY);
  for (int i = -3; i <= 3; i++) c.drawFastVLine(x + i * 10, sy - 4, 9, i == 0 ? GREEN : DARKGREY);
  c.fillTriangle(x - 5, sy + 12, x + 5, sy + 12, x, sy + 5, GREEN);
}

static void iconStrumTuner(M5Canvas &c, int x, int y) {
  // six strings, each with its own tuning marker
  const int offset[] = {-8, 3, 0, 12};
  c.drawFastHLine(x - 30, y, 61, GREEN);
  for (int i = 0; i < 4; i++) {
    int sx = x - 24 + i * 16;
    c.drawFastVLine(sx, y - 26, 53, DARKGREY);
    c.fillRect(sx - 3, y + offset[i] - 2, 7, 5, offset[i] == 0 ? GREEN : ORANGE);
  }
}

static void iconSpectrum(M5Canvas &c, int x, int y) {
  // bars made of blocks: green at the bottom, yellow, red at the top
  const int heights[] = {4, 7, 9, 6, 8, 5, 3};
  for (int b = 0; b < 7; b++) {
    for (int k = 0; k < heights[b]; k++) {
      uint16_t color = k >= 8 ? RED : (k >= 6 ? YELLOW : GREEN);
      c.fillRect(x - 31 + b * 9, y + 24 - k * 6, 7, 4, color);
    }
  }
}

static void iconBpm(M5Canvas &c, int x, int y) {
  // "BPM" above a row of beats
  c.setTextSize(3);
  c.setTextColor(WHITE);
  c.setCursor(x - 26, y - 22);
  c.print("BPM");
  for (int i = 0; i < 5; i++) {
    int bx = x - 28 + i * 14;
    c.fillRect(bx, y + 16 - (i % 4 == 0 ? 12 : 6), 6, i % 4 == 0 ? 12 : 6, i % 4 == 0 ? ORANGE : CYAN);
  }
}

static void iconMetronome(M5Canvas &c, int x, int y) {
  // metronome
  c.drawTriangle(x - 18, y + 26, x + 18, y + 26, x - 6, y - 26, WHITE);
  c.drawTriangle(x - 18, y + 26, x + 18, y + 26, x + 6, y - 26, WHITE);
  c.drawWideLine(x, y + 18, x + 16, y - 20, 1.2f, ORANGE);   // pendulum
  c.fillCircle(x + 11, y - 8, 4, ORANGE);
}

static void iconIntonation(M5Canvas &c, int x, int y) {
  // a guitar neck with frets and the double dot of the 12th fret
  c.fillRect(x - 32, y - 12, 64, 24, 0x7A00);                    // brown fretboard
  for (int f = 0; f < 6; f++) c.drawFastVLine(x - 30 + f * 12, y - 12, 24, LIGHTGREY);
  for (int s = 0; s < 4; s++) c.drawFastHLine(x - 32, y - 9 + s * 6, 64, WHITE);
  c.fillCircle(x + 12, y - 6, 3, WHITE);
  c.fillCircle(x + 12, y + 6, 3, WHITE);
  c.setTextSize(1);
  c.setTextColor(YELLOW);
  c.setCursor(x + 6, y + 18);
  c.print("12");
}

static void iconChords(M5Canvas &c, int x, int y) {
  for (int st=0; st<4; ++st) c.drawFastHLine(x-30,y-18+st*12,61,LIGHTGREY);
  for (int f=0; f<5; ++f) c.drawFastVLine(x-30+f*15,y-18,37,LIGHTGREY);
  c.fillCircle(x-23,y+18,4,ORANGE);
  c.fillCircle(x+7,y+6,4,GREEN);
  c.fillCircle(x-8,y-6,4,GREEN);
}
static void iconScales(M5Canvas &c, int x, int y) {
  for (int st=0; st<4; ++st) c.drawFastHLine(x-30,y-18+st*12,61,LIGHTGREY);
  for (int f=0; f<5; ++f) c.drawFastVLine(x-30+f*15,y-18,37,LIGHTGREY);
  for (int st=0; st<4; ++st)
    for(int k=0;k<2;++k) c.fillCircle(x-23+(k ? 2 : 0)*15,y-18+st*12,3,st==3&&!k?ORANGE:GREEN);
}
static void iconRecorder(M5Canvas &c, int x, int y) {
  // record button
  c.drawRoundRect(x - 28, y - 26, 57, 53, 8, WHITE);
  c.fillCircle(x, y - 4, 14, RED);
  c.setTextSize(1);
  c.setTextColor(WHITE);
  c.setCursor(x - 8, y + 15);
  c.print("REC");
}

static void iconMicTest(M5Canvas &c, int x, int y) {
  // waveform
  int prevY = y;
  for (int i = -30; i <= 30; i++) {
    int wy = y - (int)(22 * sinf(i * 0.21f) * (1 - abs(i) / 40.0f));
    if (i > -30) c.drawLine(x + i - 1, prevY, x + i, wy, CYAN);
    prevY = wy;
  }
  c.drawFastHLine(x - 30, y, 61, DARKGREY);
}

struct Entry {
  const char *title;
  const char *description;
  IconFn icon;
  App *app;        // nullptr = not written yet
  bool onStickS3 = true;   // false: only on the Cardputer
};

// Adding an app: write it in src/apps/, declare it in apps.h, add a line here.
static Entry entries[] = {
    {"Afinador", "Afinacao em cents", iconTuner, tunerApp()},
    {"Afinador 4 cordas", "4 cordas simultaneas", iconStrumTuner, strumTunerApp()},
    {"Metronomo", "Click, acentos, tap", iconMetronome, metronomeApp()},
    {"BPM", "Detecta BPM ou tap", iconBpm, bpmApp()},
    {"Arpejos", "Notas do acorde no braco", iconChords, chordsApp()},
    {"Escalas", "Escalas de baixo no braco", iconScales, scalesApp()},
#ifdef BOARD_STICKS3
    {"Gravador", "Ideias na memoria flash", iconRecorder, recorderApp()},
#else
    {"Gravador", "WAV no cartao SD", iconRecorder, recorderApp()},
#endif
    {"Oitavas", "Regulagem da 12a casa", iconIntonation, intonationApp()},
    {"Espectro", "Analisador de frequencias", iconSpectrum, spectrumApp()},
    {"Decibelimetro", "Nivel sonoro em dB", iconDecibel, decibelMeterApp()},
    {"Teste de mic", "Diagnostico", iconMicTest, micTestApp(), false},   // the Stick has the Recorder instead
};
static const int ALL = sizeof(entries) / sizeof(entries[0]);

// the entries shown on this device (the StickS3 leaves out the Mic test)
static int shown[ALL];
static int COUNT = 0;
static int selected = 0;                 // index into shown[]

// The last opened app is saved by its title, not its position: the order of
// the list can change without opening a different app after an update.
void begin() {
  COUNT = 0;
  for (int i = 0; i < ALL; i++)
    if (board::hasKeyboard() || entries[i].onStickS3) shown[COUNT++] = i;
  // before 1.0.0-beta.1 the position was saved ("last_app"), in this order
  static const char *const OLD_ORDER[] = {"Decibelimetro", "Afinador", "Afinador 4 cordas", "Espectro",
                                          "BPM", "Metronomo", "Oitavas", "Arpejos", "Escalas",
                                          "Gravador", "Teste de mic"};
  if (settings::has("last_app")) {
    int old = settings::getInt("last_app", 0);
    if (old >= 0 && old < (int)(sizeof(OLD_ORDER) / sizeof(OLD_ORDER[0])))
      settings::putString("last_title", OLD_ORDER[old]);
    settings::remove("last_app");
  }
  char title[24];
  settings::getString("last_title", title, sizeof(title), entries[shown[0]].title);
  for (int i = 0; i < COUNT; i++)
    if (strcmp(entries[shown[i]].title, title) == 0) selected = i;
}

void draw() {
  auto &c = ui::canvas;
  const Entry &e = entries[shown[selected]];

  char position[8];
  snprintf(position, sizeof(position), "%d/%d", selected + 1, COUNT);
  ui::header("Bass Audio Tools", position);
  ui::battery(ui::WIDTH - 3 - c.textWidth(position) - 8);

  e.icon(c, ui::WIDTH / 2, 50);

  // arrows on both sides
  c.fillTriangle(6, 50, 16, 40, 16, 60, DARKGREY);
  c.fillTriangle(ui::WIDTH - 7, 50, ui::WIDTH - 17, 40, ui::WIDTH - 17, 60, DARKGREY);

  c.setTextSize(2);
  c.setTextColor(WHITE);
  c.setCursor((ui::WIDTH - c.textWidth(e.title)) / 2, 88);
  c.print(e.title);

  c.setTextSize(1);
  c.setTextColor(e.app ? WHITE : ORANGE);
  const char *line = e.app ? e.description : "Em breve";
  c.setCursor((ui::WIDTH - c.textWidth(line)) / 2, 108);
  c.print(line);

  c.setTextSize(1);
  c.setTextColor(YELLOW);
  c.setCursor(3, ui::FOOTER_Y);
  c.print(board::launcherFooterText());
}

static const ui::HelpItem HELP[] = {
    {", /", "App anterior / seguinte"},
    {"Enter", "Abrir app"},
    {"Esc", "Voltar ao menu"},
    {"h", "Ajuda em todos os apps"},
    {nullptr, "Ultimo app selecionado"},
    {nullptr, "ao ligar"},
    {nullptr, "versao " FIRMWARE_VERSION},
};

int help(const ui::HelpItem *&items) {
  items = HELP;
  return sizeof(HELP) / sizeof(HELP[0]);
}

App *onKey(const Key &key) {
  if (key.ch == ',') selected = (selected + COUNT - 1) % COUNT;
  if (key.ch == '/') selected = (selected + 1) % COUNT;
  const Entry &e = entries[shown[selected]];
  if (key.enter && e.app) {
    settings::putString("last_title", e.title);
    return e.app;
  }
  return nullptr;
}

}  // namespace launcher
