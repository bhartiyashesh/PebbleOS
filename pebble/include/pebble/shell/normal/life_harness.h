/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>

#include <pebble/process_management/app_install_types.h>

bool life_harness_is_default_face(void);
bool life_harness_shortcuts_enabled(void);
void life_harness_set_shortcuts_enabled(bool enabled);
bool life_harness_quiet_enabled(void);
void life_harness_set_quiet_enabled(bool enabled);

// Match the local executable as well as its app database entry.
AppInstallId life_harness_verified_voice_app(void);
