#pragma once

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>

enum PlateCheck {
  PLATE_OK,
  PLATE_EMPTY,
  PLATE_NO_LETTERS,
  PLATE_BAD_FORMAT
};

const size_t PLATE_LEN = 16;

// Schweizer Kennzeichen: zwei Buchstaben (Kanton) und ein bis sechs Ziffern.
const size_t PLATE_LETTERS = 2;
const size_t PLATE_MIN_DIGITS = 1;
const size_t PLATE_MAX_DIGITS = 6;
// Längere Eingaben (ohne Leerzeichen) sind sicher ungültig.
const size_t PLATE_INPUT_MAX = 32;

inline PlateCheck normalizePlate(const char* in, char* out, size_t outSize) {
  char compact[PLATE_INPUT_MAX];
  size_t len = 0;
  bool hasLetter = false;

  if (outSize > 0) out[0] = '\0';
  if (in == nullptr) return PLATE_EMPTY;

  for (const char* p = in; *p != '\0'; p++) {
    unsigned char c = (unsigned char)*p;
    if (isspace(c)) continue;
    if (len >= sizeof(compact) - 1) return PLATE_BAD_FORMAT;
    if (isalpha(c)) hasLetter = true;
    compact[len++] = (char)toupper(c);
  }
  compact[len] = '\0';

  if (len == 0) return PLATE_EMPTY;
  if (!hasLetter) return PLATE_NO_LETTERS;
  if (len < PLATE_LETTERS + PLATE_MIN_DIGITS || len > PLATE_LETTERS + PLATE_MAX_DIGITS) {
    return PLATE_BAD_FORMAT;
  }
  for (size_t i = 0; i < PLATE_LETTERS; i++) {
    if (!isupper((unsigned char)compact[i])) return PLATE_BAD_FORMAT;
  }
  for (size_t i = PLATE_LETTERS; i < len; i++) {
    if (!isdigit((unsigned char)compact[i])) return PLATE_BAD_FORMAT;
  }

  snprintf(out, outSize, "%.*s %s", (int)PLATE_LETTERS, compact, compact + PLATE_LETTERS);
  return PLATE_OK;
}

inline long parkedMinutes(long long entryEpoch, long long nowEpoch) {
  if (nowEpoch <= entryEpoch) return 0;
  return (long)((nowEpoch - entryEpoch) / 60);
}

const long RAPPEN_PER_HOUR = 200;

inline long feeRappen(long minutes) {
  long hours = minutes <= 0 ? 1 : (minutes + 59) / 60;
  return hours * RAPPEN_PER_HOUR;
}

inline long openRappen(long minutes, long paidRappen) {
  long due = feeRappen(minutes) - paidRappen;
  return due > 0 ? due : 0;
}

inline void formatChf(long rappen, char* out, size_t outSize) {
  snprintf(out, outSize, "CHF %ld.%02ld", rappen / 100, rappen % 100);
}
