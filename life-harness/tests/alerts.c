/* SPDX-License-Identifier: Apache-2.0 */

#include "../../pebble/src/popups/notifications/life_harness_alerts.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
  const uint32_t important[] = {
    TIMELINE_RESOURCE_GENERIC_SMS,
    TIMELINE_RESOURCE_NOTIFICATION_GOOGLE_MESSENGER,
    TIMELINE_RESOURCE_NOTIFICATION_REMINDER,
    TIMELINE_RESOURCE_INCOMING_PHONE_CALL,
    TIMELINE_RESOURCE_TIMELINE_CALENDAR,
    TIMELINE_RESOURCE_TIMELINE_MISSED_CALL,
    TIMELINE_RESOURCE_GENERIC_WARNING,
    TIMELINE_RESOURCE_ALARM_CLOCK,
    TIMELINE_RESOURCE_SMART_ALARM,
    TIMELINE_RESOURCE_DURING_PHONE_CALL,
    TIMELINE_RESOURCE_DURING_PHONE_CALL_CENTERED,
  };
  const uint32_t other[] = {
    TIMELINE_RESOURCE_INVALID,
    TIMELINE_RESOURCE_NOTIFICATION_GENERIC,
    TIMELINE_RESOURCE_NOTIFICATION_GMAIL,
    TIMELINE_RESOURCE_NOTIFICATION_TWITTER,
    TIMELINE_RESOURCE_NOTIFICATION_WHATSAPP,
    0x12345,
  };
  for (unsigned i = 0; i < sizeof(important) / sizeof(*important); ++i) {
    assert(!lh_quiet_mobile_alert(true, false, important[i]));
    assert(lh_quiet_mobile_alert(true, true, important[i]));
    assert(!lh_quiet_mobile_alert(false, true, important[i]));
  }
  for (unsigned i = 0; i < sizeof(other) / sizeof(*other); ++i) {
    assert(lh_quiet_mobile_alert(true, false, other[i]));
    assert(lh_quiet_mobile_alert(true, true, other[i]));
    assert(!lh_quiet_mobile_alert(false, false, other[i]));
  }
  puts("Mobile alert filter passed 51 checks");
}
