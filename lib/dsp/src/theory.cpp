#include "theory.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include "tuning.h"

namespace dsp {

static const char LETTERS[] = "CDEFGAB";
static const int LETTER_PITCH[] = {0, 2, 4, 5, 7, 9, 11};
static const int MAJOR_SCALE[] = {0, 2, 4, 5, 7, 9, 11};   // semitones of degrees 1..7

static int mod12(int x) { return ((x % 12) + 12) % 12; }

void noteName(SpelledNote note, char *out) {
  // how far the pitch is from the plain letter: -2 = bb ... +2 = ##
  int shift = mod12(note.pitch - LETTER_PITCH[note.letter] + 6) - 6;
  int n = 0;
  out[n++] = LETTERS[note.letter];
  for (int i = 0; i < shift && i < 2; i++) out[n++] = '#';
  for (int i = 0; i < -shift && i < 2; i++) out[n++] = 'b';
  out[n] = 0;
}

bool parseDegree(const char *degree, int &semitones, int &letterSteps) {
  int shift = 0;
  while (*degree == 'b' || *degree == '#') shift += *degree++ == '#' ? 1 : -1;
  int number = 0;
  while (*degree >= '0' && *degree <= '9') number = number * 10 + (*degree++ - '0');
  if (number < 1 || number > 13) return false;
  letterSteps = (number - 1) % 7;
  semitones = MAJOR_SCALE[letterSteps] + shift;
  return true;
}

SpelledNote noteAbove(SpelledNote root, const char *degree) {
  int semitones = 0, steps = 0;
  parseDegree(degree, semitones, steps);
  return {(root.letter + steps) % 7, mod12(root.pitch + semitones)};
}

const ChordType CHORD_TYPES[] = {
    {"", "1 3 5"},
    {"m", "1 b3 5"},
    {"7", "1 3 5 b7"},
    {"maj7", "1 3 5 7"},
    {"m7", "1 b3 5 b7"},
    {"sus2", "1 2 5"},
    {"sus4", "1 4 5"},
    {"dim", "1 b3 b5"},
    {"aug", "1 3 #5"},
    {"6", "1 3 5 6"},
    {"9", "1 3 5 b7 9"},
    {"add9", "1 3 5 9"},
    {"5", "1 5"},
};
const int CHORD_TYPE_COUNT = sizeof(CHORD_TYPES) / sizeof(CHORD_TYPES[0]);

ParseResult parseChord(const char *text, Chord &out) {
  if (!text[0]) return ParseResult::Incomplete;
  const char *letter = strchr(LETTERS, toupper((unsigned char)text[0]));
  if (!letter || !*letter) return ParseResult::Invalid;
  SpelledNote root = {(int)(letter - LETTERS), LETTER_PITCH[letter - LETTERS]};
  const char *rest = text + 1;
  // one sharp or flat right after the letter (no chord type starts with b)
  if (*rest == '#' || *rest == 'b' || *rest == 'B') {
    root.pitch = mod12(root.pitch + (*rest == '#' ? 1 : -1));
    rest++;
  }
  char suffix[8];
  size_t length = strlen(rest);
  if (length >= sizeof(suffix)) return ParseResult::Invalid;
  for (size_t i = 0; i <= length; i++) suffix[i] = (char)tolower((unsigned char)rest[i]);

  bool prefix = false;
  for (int t = 0; t < CHORD_TYPE_COUNT; t++) {
    if (strcmp(suffix, CHORD_TYPES[t].suffix) == 0) {
      out = {root, t};
      return ParseResult::Chord;
    }
    if (strncmp(suffix, CHORD_TYPES[t].suffix, length) == 0) prefix = true;
  }
  return prefix ? ParseResult::Incomplete : ParseResult::Invalid;
}

void chordName(const Chord &chord, char *out) {
  noteName(chord.root, out);
  strcat(out, CHORD_TYPES[chord.type].suffix);
}

// splits "1 b3 5" into spelled notes above `root`
static int notesOfDegrees(SpelledNote root, const char *p, ChordTone *out, int max) {
  int count = 0;
  while (*p && count < max) {
    const char *end = strchr(p, ' ');
    if (!end) end = p + strlen(p);
    char degree[4] = {};
    memcpy(degree, p, std::min<size_t>(end - p, 3));
    out[count++] = {noteAbove(root, degree), p, (int)(end - p)};
    p = *end ? end + 1 : end;
  }
  return count;
}

int chordTones(const Chord &chord, ChordTone *out, int max) {
  return notesOfDegrees(chord.root, CHORD_TYPES[chord.type].degrees, out, max);
}

const ScaleType SCALE_TYPES[] = {
    {"Pentatonica menor", "1 b3 4 5 b7"},
    {"Pentatonica maior", "1 2 3 5 6"},
    {"blues", "1 b3 4 b5 5 b7"},
    {"Maior", "1 2 3 4 5 6 7"},
    {"Menor", "1 2 b3 4 5 b6 b7"},
    {"Dorico", "1 2 b3 4 5 6 b7"},
    {"Mixolidio", "1 2 3 4 5 6 b7"},
    {"Menor harmonica", "1 2 b3 4 5 b6 7"},
};
const int SCALE_TYPE_COUNT = sizeof(SCALE_TYPES) / sizeof(SCALE_TYPES[0]);

int scaleNotes(SpelledNote root, int type, ChordTone *out, int max) {
  return notesOfDegrees(root, SCALE_TYPES[type].degrees, out, max);
}

// Mapa de notas do acorde no braco de baixo (grau, -1 se ausente).
int bassChordTone(const Chord &chord, int string, int fret) {
  if (string < 0 || string >= BASS_STRINGS || fret < 0 || fret > 24) return -1;
  ChordTone tones[6];
  int count = chordTones(chord, tones, 6);
  const int pitch = (BASS_MIDI[string] + fret) % 12;
  for (int i = 0; i < count; ++i)
    if (tones[i].note.pitch == pitch) return i;
  return -1;
}

}  // namespace dsp
