#include "home.h"

static bool prv_eligible(LhHomeContext context, LhHomeButton button) {
  if (!context.enabled || !context.home_focused || !context.target_verified ||
      context.low_power || context.combo_active) {
    return false;
  }
  switch (button) {
    case LH_HOME_BACK:
      return !context.peek_active && (context.owned_buttons & LH_HOME_BACK);
    case LH_HOME_UP:
    case LH_HOME_DOWN:
      return (context.owned_buttons & button) != 0;
    default:
      return false;
  }
}

static LhHomeIntent prv_intent(LhHomeButton button, bool hold) {
  switch (button) {
    case LH_HOME_BACK:
      return hold ? LH_HOME_IDENTIFY_SONG : LH_HOME_EXACT_TIME;
    case LH_HOME_UP:
      return hold ? LH_HOME_VOICE_NOTE : LH_HOME_UP_NEXT;
    case LH_HOME_DOWN:
      return hold ? LH_HOME_ASK : LH_HOME_DOING;
    default:
      return LH_HOME_NONE;
  }
}

void lh_home_cancel(LhHomePress *press) {
  press->active = LH_HOME_IDLE;
  press->hold_sent = false;
}

uint32_t lh_home_begin(LhHomePress *press, LhHomeContext context, LhHomeButton button,
                       uint32_t now_ms) {
  if (press->active != LH_HOME_IDLE) {
    if (press->active == button && prv_eligible(context, button)) {
      return press->generation;  // Duplicate down. Preserve the original deadline.
    }
    lh_home_cancel(press);
    return 0;
  }
  if (!prv_eligible(context, button)) {
    return 0;
  }
  if (++press->generation == 0) {
    ++press->generation;
  }
  press->started_ms = now_ms;
  press->active = button;
  press->hold_sent = false;
  return press->generation;
}

static LhHomeIntent prv_resolve(LhHomePress *press, LhHomeContext context, uint32_t token,
                                uint32_t now_ms, bool released) {
  if (!token || token != press->generation || press->active == LH_HOME_IDLE) {
    return LH_HOME_NONE;
  }

  // Unsigned subtraction works across uptime wrap. Reject backwards timestamps.
  const uint32_t elapsed = now_ms - press->started_ms;
  if (elapsed > INT32_MAX || !prv_eligible(context, press->active)) {
    lh_home_cancel(press);
    return LH_HOME_NONE;
  }

  const bool hold = elapsed >= LH_HOME_HOLD_MS;
  LhHomeIntent intent = LH_HOME_NONE;
  if (!press->hold_sent && (hold || released)) {
    intent = prv_intent(press->active, hold);
    press->hold_sent = hold;
  }
  if (released) {
    lh_home_cancel(press);
  }
  return intent;
}

LhHomeIntent lh_home_timer(LhHomePress *press, LhHomeContext context, uint32_t token,
                           uint32_t now_ms) {
  return prv_resolve(press, context, token, now_ms, false);
}

LhHomeIntent lh_home_release(LhHomePress *press, LhHomeContext context, uint32_t token,
                             uint32_t now_ms) {
  return prv_resolve(press, context, token, now_ms, true);
}
