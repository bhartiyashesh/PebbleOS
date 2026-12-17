/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

typedef struct {
  const char *first;
  const char *second;
  const char *hour;
} LhFaceWords;

// Bucket 0 includes 11:58 through 12:02. Noon and midnight use the same phrase.
static inline int lh_face_bucket(int hour, int minute) {
  return ((hour * 60 + minute + 2) / 5) % (12 * 12);
}

static inline LhFaceWords lh_face_words(int bucket) {
  static const char *const hours[] = {"twelve", "one",   "two",   "three", "four", "five",
                                      "six",    "seven", "eight", "nine",  "ten",  "eleven"};
  static const char *const phrases[][2] = {
    {"", ""},           {"five", "past"},        {"ten", "past"},  {"quarter", "past"},
    {"twenty", "past"}, {"twenty", "five past"}, {"half", "past"}, {"twenty", "five to"},
    {"twenty", "to"},   {"quarter", "to"},       {"ten", "to"},    {"getting", "on for"},
  };
  const int step = bucket % 12;
  const int hour = (bucket / 12 + (step > 6)) % 12;
  return (LhFaceWords){phrases[step][0], phrases[step][1], hours[hour]};
}
