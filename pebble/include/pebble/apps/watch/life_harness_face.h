/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/process_management/pebble_process_md.h>

// 6fa25abd-6be0-49da-a4b8-ee2a17879d2a
#define LIFE_HARNESS_FACE_UUID_INIT \
  {0x6f, 0xa2, 0x5a, 0xbd, 0x6b, 0xe0, 0x49, 0xda, 0xa4, 0xb8, 0xee, 0x2a, 0x17, 0x87, 0x9d, 0x2a}

const PebbleProcessMd *life_harness_face_get_app_info(void);

// Called from the normal shell. Only a running Fuzzy Time face can accept the tap.
bool life_harness_face_show_exact(void);
