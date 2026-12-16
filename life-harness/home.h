#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
  LH_HOME_HOLD_MS = 450,
  LH_HOME_EXACT_TIME_MS = 5000,
};

// Logical buttons, after handedness remapping. Translate ButtonId explicitly.
typedef enum {
  LH_HOME_IDLE = 0,
  LH_HOME_BACK = 1 << 0,
  LH_HOME_UP = 1 << 1,
  LH_HOME_DOWN = 1 << 2,
  LH_HOME_SELECT = 1 << 3,
} LhHomeButton;

typedef enum {
  LH_HOME_NONE = 0,
  LH_HOME_EXACT_TIME,
  LH_HOME_UP_NEXT,
  LH_HOME_DOING,
  LH_HOME_IDENTIFY_SONG,
  LH_HOME_VOICE_NOTE,
  LH_HOME_ASK,
} LhHomeIntent;

typedef struct {
  bool enabled;
  bool home_focused;
  bool target_verified;
  bool low_power;
  bool combo_active;
  bool peek_active;
  uint8_t owned_buttons;  // Explicitly accepted tap + hold pairs. Zero preserves all defaults.
} LhHomeContext;

// Zero once at initialization. Keep on the shell event loop across focus changes.
typedef struct {
  uint32_t generation;
  uint32_t started_ms;
  LhHomeButton active;
  bool hold_sent;
} LhHomePress;

// Nonzero token reserves this single press. Zero leaves stock handling in place.
// Keep raw event routing, reset and chord recognition active in either case.
uint32_t lh_home_begin(LhHomePress *press, LhHomeContext context, LhHomeButton button,
                       uint32_t now_ms);

// Pass the original token with a fresh context on timer expiry and matching release.
// NONE means no new Harness action. Never replay a reserved press as a stock tap.
LhHomeIntent lh_home_timer(LhHomePress *press, LhHomeContext context, uint32_t token,
                           uint32_t now_ms);
LhHomeIntent lh_home_release(LhHomePress *press, LhHomeContext context, uint32_t token,
                             uint32_t now_ms);

// Call immediately on loss of focus, ownership, eligibility or a competing gesture.
void lh_home_cancel(LhHomePress *press);
