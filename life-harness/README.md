# Life Harness home controls

This is a portable C11 policy for PRD P11, staged for the D1 firmware work.
It has no build edge into PebbleOS. The only executable here is a host test that
uses synthetic timestamps and button events. It cannot launch an app, open a
microphone, make a request or change a watch setting.

## Run

From the root of the fork, run `make -C life-harness test` with a C11 compiler,
Make and `mktemp`. The test removes its temporary binary. It covers the 449/450 ms
boundary, a late hold callback, a duplicate press and release, loss of ownership,
modal interruption, inactive targets, overlapping buttons and uptime wrap.

## Behavior

| Home button | Tap before 450 ms | Hold at least 450 ms |
| --- | --- | --- |
| Back | Show exact time for five seconds | Identify a song through the phone |
| Up | Show Up next and pins | Open voice note capture |
| Middle (Select) | Stock launcher and face picker access | Reserved for stock behavior |
| Down | Show Doing | Open Ask |

The return values are intents. The foreground app owns all screens, the
five-second dismissal, permissions and audio. A visible Timeline peek leaves
Back with the system for that press. All bindings default off. In this prototype
a button is assigned as a tap/hold pair so changing its hold threshold cannot
silently change a different owner's tap. Show both assignments and resolve
conflicts before accepting ownership. Select is never assigned.

## What stock firmware can already do

Source trace for the normal shell at [d36fdfe7b247](https://github.com/coredevices/PebbleOS/tree/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33).
Check the installed firmware and SDK independently before using these APIs.

1. [launcher_handle_button](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/core/event_loop.c#L338-L400)
   handles backlight, diagnostics and app escape. It gives a focused modal
   priority, then dispatches to the watchface outside compositor animations.
   The [1,500 ms Back timer](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/core/event_loop.c#L81-L83)
   is armed for a normal app outside the watchface. Release cancels it.
   [The work handler](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/core/event_loop.c#L308-L336) rechecks
   cancellation and system state before force quit. Keep this path unchanged.
2. [watchface_handle_button](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/watchface.c#L268-L281)
   updates the pressed mask and routes to the click manager.
   [The shell](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/watchface.c#L24-L49) already receives
   logical buttons after handedness remapping and ignores low power and closing apps.
   [Back + Up and Up + Down](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/watchface.c#L78-L138)
   cancel single recognizers and use their own combo timer.
3. [The click manager](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/subsys/graphics/ui/click.c#L225-L284)
   schedules one hold timer. [An expiry](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/subsys/graphics/ui/click.c#L190-L196)
   clears the timer. Release then selects the long-release path.
   [Modal focus](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/ui/modals/modal_manager.c#L335-L347)
   resets watchface recognizers and ends an active system mic stream when supported.
4. [The home configuration](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/watchface.c#L200-L261)
   assigns a 400 ms hold to all four buttons. [Preferences](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/prefs.c#L229-L273)
   include four holds, Up/Down taps and two combos. Select tap opens the launcher.
   Back tap dismisses a Timeline peek. [timeline_peek_get_item_id](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/popups/timeline/peek.c#L536-L541)
   reports a valid ID only for a visible item.
5. [Quick Launch](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/watchface.c#L179-L198)
   passes the app ID, reason, button and action. [SDK revision 102 exports](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/tools/generate_native_sdk/exported_symbols.json#L1696-L1705)
   `launch_button()` and `launch_get_quick_launch_action()`.
   [The syscall](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/process_management/process_manager.c#L934-L957)
   returns a Quick Launch action only for `APP_LAUNCH_QUICK_LAUNCH`.
   `launch_get_args()` is restricted to Timeline actions.

**First pilot.** On compatible builds, test user-assigned Quick Launch holds and
Up/Down taps with a foreground PBW. Match reason, button and
[HOLD or TAP](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/include/pebble/applib/app_launch_reason.h#L39-L57).
For an unsupported SDK, unknown pair, combo or ordinary app launch, open the
neutral face and leave actions in the menu. The stock mapping cannot assign Back
tap or independently set a 450 ms threshold. Verify these gaps before pursuing
custom firmware.

## Future shell adapter

D1 still depends on C4 and device verification. No adapter is enabled here.

1. Add an off-by-default option in the normal shell only. Keep existing preferences
   intact. Verify that the installed foreground target is trusted and supports the
   intent contract. If verification is unavailable, leave `target_verified` false.
   A package UUID alone does not establish trust.
2. In `watchface_handle_button`, after stock eligibility checks, translate logical
   `ButtonId` values explicitly. Keep one zero-initialized `LhHomePress` in the
   serialized shell loop. Run `lh_home_begin` with monotonic uptime in milliseconds
   on the first down edge. Zero keeps the existing single-button handler. Save any
   nonzero token with that physical press. Keep tracking raw state and stock combos.
3. For a reserved press, use the existing recognizer's delay and callback slots.
   Set 450 ms for that single only. Keep the shared 400 ms constant and combo
   timer untouched. Call `lh_home_timer` at expiry and `lh_home_release` on the
   matching release, including long release. Supply the original token and fresh
   context each time. A release at 450 ms resolves a hold even if the timer is
   late. No extra polling or periodic wakeups are needed. Restore the original
   config on reset. A cancelled or completed reserved press never falls through
   to another tap handler.
4. Call `lh_home_cancel` and invalidate pending callbacks on a second button,
   app switch, low power, ownership change, lost eligibility or
   [watchface_reset_click_manager](https://github.com/coredevices/PebbleOS/blob/d36fdfe7b2475aafbdc5b4f440b5a0405618cd33/pebble/src/shell/normal/watchface.c#L302-L304).
   Let stock combos execute. Wait for all buttons to clear before rearming.
   A stale callback must retain its old token even if the same button is pressed again.
5. On one nonempty intent, revalidate the target and issue one existing Quick
   Launch event with its logical button and TAP/HOLD action. Clear the session
   on focus loss. Keep audio and submission behind deliberate foreground controls.
   Leave Workout, Music, app locker, third-party faces and non-home Back unchanged.

## Release evidence and rollback

Host tests cover policy only. Before enabling D1, check each button on multiple
faces and in menus, both wrist orientations, modal races, notification and mic
interruptions, app removal, reboot, accessibility and stock escape. Verify
signed recovery separately per supported board. Compare matched 24-hour power
traces with stock firmware. No board, battery or recovery result is claimed.

For this isolated change, removing `life-harness/` fully reverts the prototype.
For a future adapter, disable the option, cancel in-flight presses and rebind
stock handlers from unchanged preferences. If the shell cannot start, use the
board's previously tested signed stock recovery path. Keep the foreground PBW
and companion usable independently.
