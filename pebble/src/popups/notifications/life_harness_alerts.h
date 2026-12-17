/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <resource/timeline_resource_ids.auto.h>

// Only the mobile notification path uses this filter. Preserve the user's other alert settings.
static inline bool lh_quiet_mobile_alert(bool enabled, bool silent, uint32_t icon) {
  if (!enabled || silent) {
    return enabled;
  }
  switch (icon) {
    case TIMELINE_RESOURCE_INCOMING_PHONE_CALL:
    case TIMELINE_RESOURCE_DURING_PHONE_CALL:
    case TIMELINE_RESOURCE_DURING_PHONE_CALL_CENTERED:
    case TIMELINE_RESOURCE_TIMELINE_MISSED_CALL:
    case TIMELINE_RESOURCE_GENERIC_SMS:
    case TIMELINE_RESOURCE_NOTIFICATION_GOOGLE_MESSENGER:
    case TIMELINE_RESOURCE_NOTIFICATION_REMINDER:
    case TIMELINE_RESOURCE_TIMELINE_CALENDAR:
    case TIMELINE_RESOURCE_GENERIC_WARNING:
    case TIMELINE_RESOURCE_ALARM_CLOCK:
    case TIMELINE_RESOURCE_SMART_ALARM:
      return false;
    default:
      return true;
  }
}
