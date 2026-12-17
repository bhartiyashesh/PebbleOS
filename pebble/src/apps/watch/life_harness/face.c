/* SPDX-License-Identifier: Apache-2.0 */

#include "face_time.h"
#include "home.h"

#include <pebble/applib/app.h>
#include <pebble/applib/app_malloc.h>
#include <pebble/applib/app_timer.h>
#include <pebble/applib/graphics/fonts.h>
#include <pebble/applib/tick_timer_service.h>
#include <pebble/applib/ui/layer.h>
#include <pebble/applib/unobstructed_area_service.h>
#include <pebble/apps/system_app_ids.h>
#include <pebble/apps/watch/life_harness_face.h>
#include <pebble/graphics/draw/gcontext.h>
#include <pebble/graphics/draw/graphics.h>
#include <pebble/graphics/text/text.h>
#include <pebble/process_management/app_manager.h>
#include <pebble/process_management/process_manager.h>
#include <pebble/process_state/app_state/app_state.h>
#include <pebble/services/clock.h>
#include <pebble/services/time.h>
#include <pebble/ui/app_window_stack.h>
#include <pebble/ui/ui.h>
#include <resource/resource_ids.auto.h>

typedef struct {
  Window window;
  Layer canvas;
  AppTimer *exact_timer;
  int bucket;
  bool digits_visible;
} Face;

static void prv_draw_exact(GContext *ctx, GRect bounds) {
  struct pbl_tm now;
  clock_get_time_tm(&now);
  char digits[TIME_STRING_TIME_LENGTH];
  const bool use_24h = clock_is_24h_style();
  pbl_strftime_r(digits, sizeof(digits), use_24h ? "%R" : "%I:%M", &now);
  const char *text = (!use_24h && digits[0] == '0') ? digits + 1 : digits;
  const bool large = bounds.size.w >= 190 && bounds.size.h >= 80;
  const GFont font =
      fonts_get_system_font(large ? FONT_KEY_LECO_60_NUMBERS_AM_PM : FONT_KEY_LECO_38_BOLD_NUMBERS);
  bounds.origin.y += bounds.size.h / 2 - (large ? 39 : 25);
  graphics_draw_text(ctx, text, font, bounds, GTextOverflowModeFill, GTextAlignmentCenter, nullptr);
}

static void prv_draw(Layer *layer, GContext *ctx) {
  Face *face = app_state_get_user_data();
  GRect area;
  layer_get_unobstructed_bounds(layer, &area);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, &layer->bounds);
  graphics_context_set_text_color(ctx, GColorWhite);
  face->digits_visible = face->exact_timer || area.size.h < 82;
  if (face->digits_visible) {
    prv_draw_exact(ctx, area);
    return;
  }

  const LhFaceWords words = lh_face_words(face->bucket);
  const bool large = area.size.w >= 190 && area.size.h >= 150;
  const bool compact = area.size.h < 112;
  const int step = large ? 47 : (compact ? 26 : 34);
  const int margin = large ? 16 : 12;
  const char *regular =
      large ? FONT_KEY_BITHAM_42_LIGHT : (compact ? FONT_KEY_GOTHIC_28 : FONT_KEY_GOTHIC_36);
  const char *bold = large ? FONT_KEY_BITHAM_42_BOLD
                           : (compact ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_BITHAM_30_BLACK);
  const bool whole_hour = words.first[0] == '\0';
  const int rows = whole_hour ? 1 : 3;
  const int top = area.origin.y + (area.size.h - rows * step) / 2 - (large ? 6 : 9);
  GRect line = GRect(area.origin.x + margin, top, area.size.w - margin * 2, step + 12);
  if (!whole_hour) {
    const GFont font = fonts_get_system_font(regular);
    graphics_draw_text(ctx, words.first, font, line, GTextOverflowModeFill, GTextAlignmentLeft,
                       nullptr);
    line.origin.y += step;
    graphics_draw_text(ctx, words.second, font, line, GTextOverflowModeFill, GTextAlignmentLeft,
                       nullptr);
    line.origin.y += step;
  }
  if (!large && !compact) {
    line.origin.y += 6; // Bitham 30 has less leading than Gothic 36.
  }
  graphics_draw_text(ctx, words.hour, fonts_get_system_font(bold), line, GTextOverflowModeFill,
                     GTextAlignmentLeft, nullptr);
}

static void prv_tick(struct pbl_tm *time, TimeUnits changed) {
  Face *face = app_state_get_user_data();
  const int bucket = lh_face_bucket(time->tm_hour, time->tm_min);
  if (bucket != face->bucket || face->digits_visible) {
    face->bucket = bucket;
    layer_mark_dirty(&face->canvas);
  }
}

static void prv_area_changed(void *context) {
  Face *face = context;
  layer_mark_dirty(&face->canvas);
}

static void prv_hide_exact(void *context) {
  Face *face = context;
  face->exact_timer = nullptr;
  layer_mark_dirty(&face->canvas);
}

static void prv_show_exact(void *unused) {
  if (process_manager_get_current_process_id() != APP_ID_LIFE_HARNESS_FACE) {
    return;
  }
  Face *face = app_state_get_user_data();
  if (!face) {
    return;
  }
  if (face->exact_timer) {
    app_timer_cancel(face->exact_timer);
  }
  face->exact_timer = app_timer_register(LH_HOME_EXACT_TIME_MS, prv_hide_exact, face);
  layer_mark_dirty(&face->canvas);
}

bool life_harness_face_show_exact(void) {
  return app_manager_get_current_app_id() == APP_ID_LIFE_HARNESS_FACE &&
         process_manager_try_call(PebbleTask_App, prv_show_exact, nullptr);
}

static void prv_main(void) {
  Face *face = app_zalloc_check(sizeof(*face));
  app_state_set_user_data(face);
  struct pbl_tm now;
  clock_get_time_tm(&now);
  face->bucket = lh_face_bucket(now.tm_hour, now.tm_min);

  window_init(&face->window, WINDOW_NAME("Fuzzy Time"));
  window_set_background_color(&face->window, GColorBlack);
  Layer *root = window_get_root_layer(&face->window);
  layer_init(&face->canvas, &root->bounds);
  layer_set_update_proc(&face->canvas, prv_draw);
  layer_add_child(root, &face->canvas);
  app_window_stack_push(&face->window, true);
  app_unobstructed_area_service_subscribe(
      (UnobstructedAreaHandlers){.did_change = prv_area_changed}, face);
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick);
  app_event_loop();

  tick_timer_service_unsubscribe();
  app_unobstructed_area_service_unsubscribe();
  if (face->exact_timer) {
    app_timer_cancel(face->exact_timer);
  }
  layer_deinit(&face->canvas);
  window_deinit(&face->window);
  app_state_set_user_data(nullptr);
  app_free(face);
}

const PebbleProcessMd *life_harness_face_get_app_info(void) {
  static const PebbleProcessMdSystem s_app_md = {
    .common =
        {
          .uuid = LIFE_HARNESS_FACE_UUID_INIT,
          .main_func = prv_main,
          .process_type = ProcessTypeWatchface,
        },
    .icon_resource_id = RESOURCE_ID_WATCHFACES_APP_GLANCE,
    .name = "Fuzzy Time",
  };
  return &s_app_md.common;
}
