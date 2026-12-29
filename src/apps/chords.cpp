#include <cstring>
#include "apps.h"
#include "theory.h"
#include "../hw/board.h"
#include "tuning.h"
#include "../services/settings.h"
#include "../services/ui.h"

namespace {

const int MAX_TEXT = 8;


// the fretboard
const int NUT_X = 24;
const int FRET_WIDTH = 18;
const int FRETS_SHOWN = 12;
const int STRING_TOP = 47;         // the high E string
const int STRING_GAP = 20;
const char *STRING_LABELS = "EADG";

bool isNoteLetter(char ch) { return ch >= 'a' && ch <= 'g'; }

// Stick menu commands (Key::command)
enum Command { NEXT_ROOT = 1, PREVIOUS_ROOT, NEXT_TYPE, PREVIOUS_TYPE };
// the 12 roots in their usual spelling, by pitch class (C = 0)
const char *const ROOTS[] = {"c", "c#", "d", "eb", "e", "f", "f#", "g", "ab", "a", "bb", "b"};

class ChordsApp : public App {
 public:
  const char *name() const override { return "Arpejos"; }
  uint32_t sampleRate() const override { return 0; }   // no microphone

  void enter() override {
    // the last chord: letter * 10000 + pitch * 100 + type
    int saved = settings::getInt("ch_last", 5 * 10000 + 9 * 100 + 4);   // Am7
    dsp::Chord chord = {{saved / 10000 % 7, saved / 100 % 100 % 12}, saved % 100 % dsp::CHORD_TYPE_COUNT};
    dsp::chordName(chord, text_);
    update();
    fresh_ = true;                   // the first letter starts a new chord
  }

  void exit() override {
    if (valid_) settings::putInt("ch_last", chord_.root.letter * 10000 + chord_.root.pitch * 100 + chord_.type);
  }

  void process(const int16_t *, size_t) override {}

  // the M5StickS3 action menu (double click on A)
  int actions(const Action *&items) const override {
    static const Action ACTIONS[] = {
        {"Proxima tonica", {0, false, false, NEXT_ROOT}},
        {"Tonica anterior", {0, false, false, PREVIOUS_ROOT}},
        {"Proximo acorde", {0, false, false, NEXT_TYPE}},
        {"Acorde anterior", {0, false, false, PREVIOUS_TYPE}},
    };
    items = ACTIONS;
    return sizeof(ACTIONS) / sizeof(ACTIONS[0]);
  }

  int help(const ui::HelpItem *&items) const override {
    static const ui::HelpItem HELP[] = {
        {nullptr, "Digite: am7  f#m  bb  c9"},
        {nullptr, "Tipos: m 7 maj7 m7 sus2 sus4"},
        {nullptr, "       dim aug 6 9 add9 5"},
        {", /", "casas 0-12 / 12-24"},
        {"Del", "Apagar ultima letra"},
        {"Enter", "Limpar e digitar acorde"},
        {nullptr, "laranja = tonica; verde = acorde"},
    };
    items = HELP;
    return sizeof(HELP) / sizeof(HELP[0]);
  }

  void onKey(const Key &key) override {
    int command = key.command;
    if (!board::hasKeyboard() && key.enter) command = NEXT_ROOT;   // StickS3: A
    if (command) {
      int root = chord_.root.pitch, chordType = valid_ ? chord_.type : 0;
      int types = dsp::CHORD_TYPE_COUNT;
      if (command == NEXT_ROOT) root = (root + 1) % 12;
      if (command == PREVIOUS_ROOT) root = (root + 11) % 12;
      if (command == NEXT_TYPE) chordType = (chordType + 1) % types;
      if (command == PREVIOUS_TYPE) chordType = (chordType + types - 1) % types;
      snprintf(text_, sizeof(text_), "%s%s", ROOTS[root], dsp::CHORD_TYPES[chordType].suffix);
      update();
      return;
    }
    if (key.enter) {
      text_[0] = 0;
      update();
    }
    if (key.del) {
      size_t length = strlen(text_);
      if (length > 0) text_[length - 1] = 0;
      update();
    }
    if (key.ch == ',') firstFret_ = 0;
    if (key.ch == '/') firstFret_ = 12;
    if (key.ch && key.ch != ',' && key.ch != '/') type(key.ch);
  }

  void draw(M5Canvas &c) override {
    const char *position = firstFret_ ? "12-24" : "0-12";
    ui::header("Arpejos", position);

    // the name: as typed while it is not complete
    c.setTextSize(3);
    c.setCursor(4, 16);
    if (valid_) {
      char name[12];
      dsp::chordName(chord_, name);
      c.setTextColor(WHITE);
      c.print(name);
    } else {
      c.setTextColor(invalid_ ? RED : YELLOW);
      c.print(pretty_);
      c.print("_");
      c.setTextSize(1);
      c.setTextColor(WHITE);
      c.setCursor(4, 44);
      c.print(invalid_ ? "Acorde invalido - Del" : text_[0] ? "Enter: limpar" : "Digite o acorde...");
    }
    if (!valid_) {
      ui::footerHelp();
      return;
    }

    // its notes, next to the name
    char name[12];
    dsp::chordName(chord_, name);
    int x = 4 + c.textWidth(name) + 10;
    c.setTextSize(1);
    dsp::ChordTone tones[6];
    int count = dsp::chordTones(chord_, tones, 6);
    for (int i = 0; i < count; i++) {
      char note[6];
      dsp::noteName(tones[i].note, note);
      c.setTextColor(i == 0 ? ORANGE : GREEN);
      c.setCursor(x, 20);
      c.print(note);
      x += c.textWidth(note) + 6;   // C#add9: C# E# G# D# just fits
    }

    drawMap(c);
    ui::footerHelp();
  }

 private:
  // adds a typed character to the name, or starts a new name with it
  void type(char ch) {
    bool fresh = fresh_;
    fresh_ = false;
    size_t length = strlen(text_);
    char longer[MAX_TEXT + 2];
    snprintf(longer, sizeof(longer), "%s%c", text_, ch);
    dsp::Chord unused;
    bool continues = length < (size_t)MAX_TEXT &&
                     dsp::parseChord(longer, unused) != dsp::ParseResult::Invalid;
    if (isNoteLetter(ch) && (fresh || !continues)) {
      text_[0] = ch;                 // a new chord
      text_[1] = 0;
    } else if (continues) {
      strcpy(text_, longer);
    } else {
      return;                        // a character that does not fit: ignored
    }
    update();
  }

  void update() {
    dsp::Chord chord;
    dsp::ParseResult result = dsp::parseChord(text_, chord);
    valid_ = result == dsp::ParseResult::Chord;
    invalid_ = result == dsp::ParseResult::Invalid;
    strcpy(pretty_, text_);
    if (pretty_[0]) pretty_[0] = (char)toupper(pretty_[0]);
    if (!valid_) return;
    chord_ = chord;
  }

  static int stringY(int s) { return STRING_TOP + (3 - s) * STRING_GAP; }

  void drawMap(M5Canvas &c) {
    c.setTextSize(1);
    const int right = NUT_X + FRETS_SHOWN * FRET_WIDTH - 1;
    for (int st = 0; st < dsp::BASS_STRINGS; ++st) {
      int y = stringY(st);
      c.drawFastHLine(NUT_X - 12, y, right-NUT_X+13, LIGHTGREY);
      c.setTextColor(YELLOW); c.setCursor(1, y - 3); c.print(STRING_LABELS[st]);
    }
    for (int col = 0; col <= FRETS_SHOWN; ++col) {
      int x = col == 0 ? NUT_X - 8 : NUT_X + (col - 1)*FRET_WIDTH + FRET_WIDTH/2;
      if (col > 0) c.drawFastVLine(NUT_X + col*FRET_WIDTH-1, stringY(3), 61, DARKGREY);
      int fret = firstFret_ + col;
      if (col == 0 || col == 3 || col == 5 || col == 7 || col == 9 || col == 12) {
        c.setTextColor(WHITE); c.setCursor(x - 5, 112); c.print(fret);
      }
      for (int st = 0; st < dsp::BASS_STRINGS; ++st) {
        int degree = dsp::bassChordTone(chord_, st, fret);
        if (degree >= 0) c.fillCircle(x, stringY(st), 4, degree == 0 ? ORANGE : GREEN);
      }
    }
  }

  char text_[MAX_TEXT + 1] = "";
  char pretty_[MAX_TEXT + 1] = "";
  bool valid_ = false, invalid_ = false;
  dsp::Chord chord_ = {{0, 0}, 0};
  int firstFret_ = 0;
  bool fresh_ = false;
};

ChordsApp instance;

}  // namespace

App *chordsApp() { return &instance; }
