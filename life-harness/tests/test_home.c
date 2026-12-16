#include <stdio.h>
#include <stdlib.h>

#include "home.h"

static unsigned int s_checks;

#define CHECK(test)                                                             \
  do {                                                                          \
    ++s_checks;                                                                 \
    if (!(test)) {                                                              \
      fprintf(stderr, "%s:%d failed %s\n", __FILE__, __LINE__, #test);          \
      exit(EXIT_FAILURE);                                                       \
    }                                                                           \
  } while (0)

static const LhHomeContext s_ready = {
    .enabled = true,
    .home_focused = true,
    .target_verified = true,
    .owned_buttons = LH_HOME_BACK | LH_HOME_UP | LH_HOME_DOWN,
};

static void test_button(LhHomeButton button, LhHomeIntent tap, LhHomeIntent hold) {
  LhHomePress press = {0};
  uint32_t token = lh_home_begin(&press, s_ready, button, 100);
  CHECK(token != 0);
  CHECK(lh_home_timer(&press, s_ready, token, 549) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, token, 549) == tap);
  CHECK(lh_home_timer(&press, s_ready, token, 550) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, token, 550) == LH_HOME_NONE);

  token = lh_home_begin(&press, s_ready, button, 600);
  CHECK(lh_home_begin(&press, s_ready, button, 700) == token);
  CHECK(lh_home_timer(&press, s_ready, token, 1050) == hold);
  CHECK(lh_home_timer(&press, s_ready, token, 1100) == LH_HOME_NONE);
  CHECK(lh_home_begin(&press, s_ready, button, 1200) == token);
  CHECK(lh_home_release(&press, s_ready, token, 1600) == LH_HOME_NONE);

  // The release can beat the queued timer at the threshold.
  token = lh_home_begin(&press, s_ready, button, 2000);
  CHECK(lh_home_release(&press, s_ready, token, 2450) == hold);
  CHECK(lh_home_timer(&press, s_ready, token, 2450) == LH_HOME_NONE);
}

static void test_ineligible(LhHomeContext blocked) {
  LhHomePress press = {0};
  CHECK(lh_home_begin(&press, blocked, LH_HOME_BACK, 100) == 0);
  CHECK(lh_home_release(&press, s_ready, 0, 200) == LH_HOME_NONE);
  uint32_t token = lh_home_begin(&press, s_ready, LH_HOME_BACK, 300);
  CHECK(lh_home_timer(&press, blocked, token, 750) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, token, 800) == LH_HOME_NONE);
  token = lh_home_begin(&press, s_ready, LH_HOME_BACK, 900);
  CHECK(lh_home_release(&press, blocked, token, 901) == LH_HOME_NONE);
}

static void test_guards(void) {
  test_ineligible((LhHomeContext){0});
  LhHomeContext blocked = s_ready;
  blocked.enabled = false;
  test_ineligible(blocked);
  blocked = s_ready;
  blocked.home_focused = false;
  test_ineligible(blocked);
  blocked = s_ready;
  blocked.target_verified = false;
  test_ineligible(blocked);
  blocked = s_ready;
  blocked.low_power = true;
  test_ineligible(blocked);
  blocked = s_ready;
  blocked.combo_active = true;
  test_ineligible(blocked);
  blocked = s_ready;
  blocked.peek_active = true;
  test_ineligible(blocked);
  blocked = s_ready;
  blocked.owned_buttons = LH_HOME_DOWN;
  test_ineligible(blocked);

  LhHomePress press = {0};
  CHECK(lh_home_begin(&press, blocked, LH_HOME_UP, 100) == 0);
  uint32_t token = lh_home_begin(&press, blocked, LH_HOME_DOWN, 200);
  CHECK(lh_home_release(&press, blocked, token, 201) == LH_HOME_DOING);
  blocked.owned_buttons = UINT8_MAX;
  CHECK(lh_home_begin(&press, blocked, LH_HOME_SELECT, 300) == 0);
  CHECK(lh_home_begin(&press, blocked, LH_HOME_IDLE, 300) == 0);
  CHECK(lh_home_begin(&press, blocked, LH_HOME_UP | LH_HOME_BACK, 300) == 0);
}

static void test_races(void) {
  LhHomePress press = {0};
  uint32_t token = lh_home_begin(&press, s_ready, LH_HOME_BACK, 100);
  CHECK(lh_home_begin(&press, s_ready, LH_HOME_UP, 120) == 0);
  CHECK(lh_home_timer(&press, s_ready, token, 550) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, token, 590) == LH_HOME_NONE);

  // A modal appears and disappears before the old timer fires.
  token = lh_home_begin(&press, s_ready, LH_HOME_DOWN, 600);
  lh_home_cancel(&press);
  const uint32_t next = lh_home_begin(&press, s_ready, LH_HOME_DOWN, 900);
  CHECK(next != token);
  CHECK(lh_home_timer(&press, s_ready, token, 1050) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, token, 1051) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, next, 1052) == LH_HOME_DOING);
}

static void test_uptime(void) {
  LhHomePress press = {.generation = UINT32_MAX};
  uint32_t token = lh_home_begin(&press, s_ready, LH_HOME_UP, UINT32_MAX - 199);
  CHECK(token != 0);
  CHECK(lh_home_timer(&press, s_ready, token, 249) == LH_HOME_NONE);
  CHECK(lh_home_timer(&press, s_ready, token, 250) == LH_HOME_VOICE_NOTE);
  CHECK(lh_home_release(&press, s_ready, token, 251) == LH_HOME_NONE);
  token = lh_home_begin(&press, s_ready, LH_HOME_BACK, 300);
  CHECK(lh_home_timer(&press, s_ready, token, 299) == LH_HOME_NONE);
  CHECK(lh_home_release(&press, s_ready, token, 800) == LH_HOME_NONE);
}

int main(void) {
  CHECK(LH_HOME_HOLD_MS == 450);
  CHECK(LH_HOME_EXACT_TIME_MS == 5000);
  test_button(LH_HOME_BACK, LH_HOME_EXACT_TIME, LH_HOME_IDENTIFY_SONG);
  test_button(LH_HOME_UP, LH_HOME_UP_NEXT, LH_HOME_VOICE_NOTE);
  test_button(LH_HOME_DOWN, LH_HOME_DOING, LH_HOME_ASK);
  test_guards();
  test_races();
  test_uptime();
  printf("Life Harness home policy passed %u checks\n", s_checks);
  return EXIT_SUCCESS;
}
