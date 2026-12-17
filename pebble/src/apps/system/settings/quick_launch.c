/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

//! This file displays the main Quick Launch menu that is found in our settings menu
//! It allows the feature to be enabled or for an action or app to be set
//! The list of targets that the user can choose from is found in quick_launch_app_menu.c
//! This file is also responsible for saving / storing the uuid of each quicklaunch app as well as
//! whether or not the quicklaunch app is enabled.

#include "quick_launch_app_menu.h"
#include "window.h"

#include <pbl/i18n/i18n.h>
#include <pbl/kernel/assert.h>

#include <pebble/applib/app_launch_button.h>
#include <pebble/applib/app_launch_reason.h>
#include <pebble/applib/app_malloc.h>
#include <pebble/apps/system/settings/menu.h>
#include <pebble/apps/system/settings/option_menu.h>
#include <pebble/apps/system/settings/quick_launch.h>
#include <pebble/apps/system/settings/quick_launch_setup_menu.h>
#include <pebble/graphics/ui/window_stack.h>
#include <pebble/process_management/app_install_manager.h>
#include <pebble/process_management/app_menu_data_source.h>
#include <pebble/shell/normal/quick_launch.h>
#include <resource/resource_ids.auto.h>

#ifdef CONFIG_LIFE_HARNESS
#include <pebble/shell/normal/life_harness.h>
#include <pebble/shell/system_theme.h>
#include <pebble/ui/dialogs/expandable_dialog.h>
#endif

#define NUM_ROWS (NUM_BUTTONS + 2) // 4 hold buttons + 2 tap buttons (up and down)

typedef enum {
  ROW_TAP_UP = 0,
  ROW_TAP_DOWN,
  ROW_HOLD_UP,
  ROW_HOLD_SELECT,
  ROW_HOLD_DOWN,
  ROW_HOLD_BACK,
} QuickLaunchRow;

typedef enum {
  CATEGORY_ROW_ACTIONS = 0,
  CATEGORY_ROW_APPS,

  CategoryRowCount,
} QuickLaunchCategoryRow;

typedef struct QuickLaunchData {
  SettingsCallbacks callbacks;
  char app_names[NUM_ROWS][APP_NAME_SIZE_BYTES];
  //! The button whose binding the pushed sub-menus are editing.
  ButtonId button;
  bool is_tap;
} QuickLaunchData;

static const char *s_row_titles[NUM_ROWS] = {
  /// Shown in Quick Launch Settings as the title of the tap up button option.
  [ROW_TAP_UP] = pbl_i18n_noop("Tap Up"),
  /// Shown in Quick Launch Settings as the title of the tap down button option.
  [ROW_TAP_DOWN] = pbl_i18n_noop("Tap Down"),
  /// Shown in Quick Launch Settings as the title of the hold up button quick launch option.
  [ROW_HOLD_UP] = pbl_i18n_noop("Hold Up"),
  /// Shown in Quick Launch Settings as the title of the hold center button quick launch option.
  [ROW_HOLD_SELECT] = pbl_i18n_noop("Hold Center"),
  /// Shown in Quick Launch Settings as the title of the hold down button quick launch option.
  [ROW_HOLD_DOWN] = pbl_i18n_noop("Hold Down"),
  /// Shown in Quick Launch Settings as the title of the hold back button quick launch option.
  [ROW_HOLD_BACK] = pbl_i18n_noop("Hold Back"),
};

static const char *s_category_row_titles[CategoryRowCount] = {
  /// Shown in Quick Launch Settings as the title of the list of actions.
  [CATEGORY_ROW_ACTIONS] = pbl_i18n_noop("Actions"),
  /// Shown in Quick Launch Settings as the title of the list of apps.
  [CATEGORY_ROW_APPS] = pbl_i18n_noop("Apps"),
};

static void prv_get_subtitle_string(AppInstallId app_id, QuickLaunchData *data, char *buffer,
                                    uint8_t buf_len) {
  if (app_id == INSTALL_ID_INVALID) {
    /// Shown in Quick Launch Settings when no action or app is bound to the button.
    pbl_i18n_get_with_buffer("Unassigned", buffer, buf_len);
    return;
  } else {
    AppInstallEntry entry;
    if (app_install_get_entry_for_install_id(app_id, &entry)) {
      strncpy(buffer, entry.name, buf_len);
      buffer[buf_len - 1] = '\0';
      return;
    }
  }
  // if failed both, set as empty string
  buffer[0] = '\0';
}

// Filter List Callbacks
////////////////////////
static void prv_deinit_cb(SettingsCallbacks *context) {
  QuickLaunchData *data = (QuickLaunchData *)context;
  pbl_i18n_free_all(data);
  app_free(data);
}

static void prv_update_app_names(QuickLaunchData *data) {
  // Tap buttons
  prv_get_subtitle_string(quick_launch_single_click_get_app(BUTTON_ID_UP), data,
                          data->app_names[ROW_TAP_UP], APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_single_click_get_app(BUTTON_ID_DOWN), data,
                          data->app_names[ROW_TAP_DOWN], APP_NAME_SIZE_BYTES);

  // Hold buttons
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_UP), data, data->app_names[ROW_HOLD_UP],
                          APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_SELECT), data,
                          data->app_names[ROW_HOLD_SELECT], APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_DOWN), data,
                          data->app_names[ROW_HOLD_DOWN], APP_NAME_SIZE_BYTES);
  prv_get_subtitle_string(quick_launch_get_app(BUTTON_ID_BACK), data,
                          data->app_names[ROW_HOLD_BACK], APP_NAME_SIZE_BYTES);
}

static void prv_draw_binding(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                             uint16_t row, bool preview_disabled) {
  QuickLaunchData *data = (QuickLaunchData *)context;
  PBL_ASSERTN(row < NUM_ROWS);
  const char *title = pbl_i18n_get(s_row_titles[row], data);
  const char *subtitle = data->app_names[row];
#ifdef CONFIG_LIFE_HARNESS
  if (row == ROW_HOLD_UP || row == ROW_HOLD_DOWN) {
    const ButtonId button = row == ROW_HOLD_UP ? BUTTON_ID_UP : BUTTON_ID_DOWN;
    if (!quick_launch_is_enabled(button)) {
      const char *fallback = settings_life_harness_default_hold(button);
      if (fallback) {
        subtitle = pbl_i18n_get(fallback, data);
      } else if (preview_disabled) {
        subtitle = row == ROW_HOLD_UP ? pbl_i18n_get("Voice note (off)", data)
                                      : pbl_i18n_get("Ask (off)", data);
      }
    }
  }
#endif
  menu_cell_basic_draw(ctx, cell_layer, title, subtitle, nullptr);
}

static void prv_draw_row_cb(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                            uint16_t row, bool selected) {
  prv_draw_binding(context, ctx, cell_layer, row, false);
}

static uint16_t prv_get_initial_selection_cb(SettingsCallbacks *context) {
  // If launched by quick launch, select the row of the button pressed, otherwise default to 0
  if (app_launch_reason() == APP_LAUNCH_QUICK_LAUNCH) {
    ButtonId button = app_launch_button();
    // Map button to hold row (quick launch is always hold/long press)
    switch (button) {
      case BUTTON_ID_UP:
        return ROW_HOLD_UP;
      case BUTTON_ID_SELECT:
        return ROW_HOLD_SELECT;
      case BUTTON_ID_DOWN:
        return ROW_HOLD_DOWN;
      case BUTTON_ID_BACK:
        return ROW_HOLD_BACK;
      default:
        break;
    }
  }
  return 0;
}

//! The row to start on, which is the category the button is currently bound to.
static QuickLaunchCategoryRow prv_get_category_row(QuickLaunchData *data) {
  const AppInstallId app_id = data->is_tap ? quick_launch_single_click_get_app(data->button)
                                           : quick_launch_get_app(data->button);
  AppInstallEntry entry;
  if ((app_id == INSTALL_ID_INVALID) || !app_install_get_entry_for_install_id(app_id, &entry)) {
    return CATEGORY_ROW_ACTIONS;
  }
  return app_install_entry_is_quick_launch_visible_only(&entry) ? CATEGORY_ROW_ACTIONS
                                                                : CATEGORY_ROW_APPS;
}

static void prv_category_menu_select(OptionMenu *option_menu, int selection, void *context) {
  QuickLaunchData *data = settings_option_menu_get_context(context);
  const QuickLaunchMenuCategory category = (selection == CATEGORY_ROW_ACTIONS)
                                               ? QuickLaunchMenuCategoryActions
                                               : QuickLaunchMenuCategoryApps;
  quick_launch_app_menu_window_push(data->button, data->is_tap, category, &option_menu->window);
}

static void prv_category_menu_push(QuickLaunchData *data) {
  const OptionMenuCallbacks callbacks = {
    .select = prv_category_menu_select,
  };
  settings_option_menu_push(pbl_i18n_noop("Quick Launch"), OptionMenuContentType_SingleLine,
                            prv_get_category_row(data), &callbacks, CategoryRowCount,
                            false /* icons_enabled */, s_category_row_titles, data);
}

static void prv_select_click_cb(SettingsCallbacks *context, uint16_t row) {
  PBL_ASSERTN(row < NUM_ROWS);

  ButtonId button;
  bool is_tap;

  switch (row) {
    case ROW_TAP_UP:
      button = BUTTON_ID_UP;
      is_tap = true;
      break;
    case ROW_TAP_DOWN:
      button = BUTTON_ID_DOWN;
      is_tap = true;
      break;
    case ROW_HOLD_UP:
      button = BUTTON_ID_UP;
      is_tap = false;
      break;
    case ROW_HOLD_SELECT:
      button = BUTTON_ID_SELECT;
      is_tap = false;
      break;
    case ROW_HOLD_DOWN:
      button = BUTTON_ID_DOWN;
      is_tap = false;
      break;
    case ROW_HOLD_BACK:
      button = BUTTON_ID_BACK;
      is_tap = false;
      break;
    default:
      return;
  }

  QuickLaunchData *data = (QuickLaunchData *)context;
  data->button = button;
  data->is_tap = is_tap;
  prv_category_menu_push(data);
}

static uint16_t prv_num_rows_cb(SettingsCallbacks *context) {
  return NUM_ROWS;
}

static void prv_appear(SettingsCallbacks *context) {
  QuickLaunchData *data = (QuickLaunchData *)context;
  prv_update_app_names(data);
}

static Window *prv_init(void) {
  QuickLaunchData *data = app_malloc_check(sizeof(*data));
  *data = (QuickLaunchData){};

  data->callbacks = (SettingsCallbacks){
    .deinit = prv_deinit_cb,
    .draw_row = prv_draw_row_cb,
    .get_initial_selection = prv_get_initial_selection_cb,
    .select_click = prv_select_click_cb,
    .num_rows = prv_num_rows_cb,
    .appear = prv_appear,
  };

  return settings_window_create(SettingsMenuItemQuickLaunch, &data->callbacks);
}

const SettingsModuleMetadata *settings_quick_launch_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    /// Title of the Quick Launch Settings submenu in Settings
    .name = pbl_i18n_noop("Quick Launch"),
    .init = prv_init,
  };

  return &s_module_info;
}

#ifdef CONFIG_LIFE_HARNESS
typedef enum {
  HarnessRowVoice,
  HarnessRowUp,
  HarnessRowDown,
  HarnessRowBack,
  HarnessRowQuiet,
  HarnessRowCount,
} HarnessRow;

static const QuickLaunchRow s_hold_rows[HarnessRowCount] = {
  [HarnessRowUp] = ROW_HOLD_UP,
  [HarnessRowDown] = ROW_HOLD_DOWN,
  [HarnessRowBack] = ROW_HOLD_BACK,
};

const char *settings_life_harness_default_hold(ButtonId button) {
  if (life_harness_shortcuts_enabled()) {
    if (button == BUTTON_ID_UP) {
      return pbl_i18n_noop("Voice note");
    }
    if (button == BUTTON_ID_DOWN) {
      return pbl_i18n_noop("Ask");
    }
  }
  return nullptr;
}

static uint16_t prv_harness_num_rows(SettingsCallbacks *context) {
  return HarnessRowCount;
}

static void prv_harness_draw(SettingsCallbacks *context, GContext *ctx, const Layer *cell_layer,
                             uint16_t row, bool selected) {
  PBL_ASSERTN(row < HarnessRowCount);
  if (row == HarnessRowVoice || row == HarnessRowQuiet) {
    const bool voice = row == HarnessRowVoice;
    const bool enabled = voice ? life_harness_shortcuts_enabled() : life_harness_quiet_enabled();
    const char *title = voice ? pbl_i18n_noop("Voice keys") : pbl_i18n_noop("Quiet alerts");
    const char *status = enabled ? pbl_i18n_noop("On") : pbl_i18n_noop("Off");
    menu_cell_basic_draw(ctx, cell_layer, pbl_i18n_get(title, context),
                         pbl_i18n_get(status, context), nullptr);
    return;
  }
  prv_draw_binding(context, ctx, cell_layer, s_hold_rows[row], true);
}

static void prv_enable_voice(ClickRecognizerRef recognizer, void *context) {
  life_harness_set_shortcuts_enabled(true);
  expandable_dialog_pop(context);
  settings_menu_mark_dirty(SettingsMenuItemLifeHarness);
}

static void prv_enable_quiet(ClickRecognizerRef recognizer, void *context) {
  life_harness_set_quiet_enabled(true);
  expandable_dialog_pop(context);
  settings_menu_mark_dirty(SettingsMenuItemLifeHarness);
}

static void prv_harness_confirm(SettingsCallbacks *context, bool voice) {
  const char *header = voice ? pbl_i18n_noop("Voice keys") : pbl_i18n_noop("Quiet alerts");
  const char *message =
      voice ? pbl_i18n_noop(
                  "Hold Up to record or Down to ask from any face. Your shortcuts take "
                  "priority. Install Life Harness on watch and phone.")
            : pbl_i18n_noop(
                  "Most phone alerts stay silent and dark. Calls, texts, calendar, "
                  "reminders, warnings and alarms keep normal alerts.");
  ExpandableDialog *dialog = expandable_dialog_create_with_params(
      WINDOW_NAME("Life Harness"),
      voice ? RESOURCE_ID_AUDIO_CASSETTE_TINY : RESOURCE_ID_GENERIC_REMINDER_TINY,
      pbl_i18n_get(message, context), system_theme_get_fg_color(), system_theme_get_bg_color(),
      nullptr, RESOURCE_ID_ACTION_BAR_ICON_CHECK, voice ? prv_enable_voice : prv_enable_quiet);
  if (dialog) {
    dialog_set_colors_follow_theme(expandable_dialog_get_dialog(dialog), false);
    expandable_dialog_set_header(dialog, pbl_i18n_get(header, context));
    app_expandable_dialog_push(dialog);
  }
}

static void prv_harness_select(SettingsCallbacks *context, uint16_t row) {
  PBL_ASSERTN(row < HarnessRowCount);
  if (row == HarnessRowVoice || row == HarnessRowQuiet) {
    if (row == HarnessRowVoice && life_harness_shortcuts_enabled()) {
      life_harness_set_shortcuts_enabled(false);
    } else if (row == HarnessRowQuiet && life_harness_quiet_enabled()) {
      life_harness_set_quiet_enabled(false);
    } else {
      prv_harness_confirm(context, row == HarnessRowVoice);
      return;
    }
    settings_menu_mark_dirty(SettingsMenuItemLifeHarness);
    return;
  }
  // Reuse the stock chooser so custom assignments are shared with Quick Launch.
  prv_select_click_cb(context, s_hold_rows[row]);
}

static Window *prv_harness_init(void) {
  QuickLaunchData *data = app_zalloc_check(sizeof(*data));
  data->callbacks = (SettingsCallbacks){
    .deinit = prv_deinit_cb,
    .draw_row = prv_harness_draw,
    .select_click = prv_harness_select,
    .num_rows = prv_harness_num_rows,
    .appear = prv_appear,
  };
  return settings_window_create(SettingsMenuItemLifeHarness, &data->callbacks);
}

const SettingsModuleMetadata *settings_life_harness_get_info(void) {
  static const SettingsModuleMetadata s_module_info = {
    .name = pbl_i18n_noop("Life Harness"),
    .init = prv_harness_init,
  };
  return &s_module_info;
}
#endif
