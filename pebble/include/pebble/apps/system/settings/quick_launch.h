/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/apps/system/settings/menu.h>
#include <pebble/graphics/ui/click.h>

const SettingsModuleMetadata *settings_quick_launch_get_info(void);

#ifdef CONFIG_LIFE_HARNESS
const SettingsModuleMetadata *settings_life_harness_get_info(void);

//! Translation key for an unassigned hold, or nullptr for the stock behavior.
const char *settings_life_harness_default_hold(ButtonId button);
#endif
