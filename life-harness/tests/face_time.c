/* SPDX-License-Identifier: Apache-2.0 */

#include "../../pebble/src/apps/watch/life_harness/face_time.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect(int hour, int minute, const char *first, const char *second, const char *last) {
  const LhFaceWords words = lh_face_words(lh_face_bucket(hour, minute));
  assert(strcmp(words.first, first) == 0);
  assert(strcmp(words.second, second) == 0);
  assert(strcmp(words.hour, last) == 0);
}

int main(void) {
  expect(0, 0, "", "", "twelve");
  expect(0, 2, "", "", "twelve");
  expect(0, 3, "five", "past", "twelve");
  expect(9, 10, "ten", "past", "nine");
  expect(10, 15, "quarter", "past", "ten");
  expect(11, 20, "twenty", "past", "eleven");
  expect(12, 25, "twenty", "five past", "twelve");
  expect(13, 32, "half", "past", "one");
  expect(13, 33, "twenty", "five to", "two");
  expect(14, 40, "twenty", "to", "three");
  expect(12, 45, "quarter", "to", "one");
  expect(15, 52, "ten", "to", "four");
  expect(8, 55, "getting", "on for", "nine");
  expect(20, 57, "getting", "on for", "nine");
  expect(23, 58, "", "", "twelve");
  expect(23, 59, "", "", "twelve");

  // Every five-minute bucket lasts five minutes twice a day, including across midnight.
  int occurrences[144] = {0};
  int previous = lh_face_bucket(23, 59);
  int changes = 0;
  for (int i = 0; i < 1440; ++i) {
    const int bucket = lh_face_bucket(i / 60, i % 60);
    assert(bucket >= 0 && bucket < 144);
    ++occurrences[bucket];
    if (bucket != previous) {
      assert(bucket == (previous + 1) % 144);
      ++changes;
      previous = bucket;
    }
  }
  for (int i = 0; i < 144; ++i) {
    assert(occurrences[i] == 10);
  }
  assert(changes == 288);
  puts("Fuzzy Time passed all 1,440 minutes and 288 phrase changes");
  return 0;
}
