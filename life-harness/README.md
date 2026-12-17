# Life Harness 0.3 for PebbleOS

This fork adds a built-in watchface, watch settings, home button routing and an
optional notification filter to the normal PebbleOS shell. Enable them with
`CONFIG_LIFE_HARNESS=y`. The default upstream build leaves the option off.

The **PBZ** contains firmware and system resources for one hardware revision.
The [PBW and paired Android companion](https://github.com/bhartiyashesh/mobileapp/tree/life-harness/life-harness)
provide voice capture and local tasks. The phone owns the speech model, notes,
receipts and jobs. The clock works without the phone, a microphone or a network.

## Using the watch

When Fuzzy Time is the selected face, the system boots directly to it. A saved
watchface choice takes precedence. Battery lockout, low power and panic recovery
stay ahead of the clock. Press Middle to open the regular launcher and select
**Watchfaces** to change the face. Health, Music, Workout and installed apps
remain accessible.

| From a watchface | What happens |
| --- | --- |
| Tap Back on Fuzzy Time | Show exact local time for five seconds, using the system's 12 or 24 hour preference. A visible Timeline peek takes priority. |
| Tap Middle | Open the standard launcher. |
| Tap Up or Down | Keep the current tap shortcuts. |
| Hold Up for 450 ms | With Voice keys enabled and the hold unassigned, launch Voice Note. |
| Hold Down for 450 ms | Under the same conditions, launch Ask. |
| Hold Back | Keep the current shortcut, initially Quiet Time. Assign another installed app in Settings. Song recognition is not supplied. |

**Settings → Life Harness** has two independent options, both initially off.
Select an option and confirm to enable it. Select an enabled option again to
turn it off. These choices persist locally through restart. Manually assigned
holds, including Nothing, take priority. Clearing a custom hold restores the
Life Harness behavior while Voice keys is enabled. An explicit Quick Launch
assignment to the PBW is a separate way to open it and can survive turning
Voice keys off. Remove that assignment too when disabling all voice shortcuts.

**Voice keys** checks the installed app UUID, executable size and SHA-256 on
the requested hold. A missing or mismatched app opens installation help.
The regular launcher, a tap or a button combination never constitutes a voice
request. The app must be in the foreground and negotiate a new authorized
session with the phone. Wait for **Recording**. Middle finishes and Back
discards before submission. The phone must acknowledge local storage. Review
the recording's transcript and follow-up jobs on the phone. The watch does
not continuously sample the microphone.

**Quiet alerts** keeps routine mobile notifications visible and skips their
vibration and backlight requests. Calls, generic texts, Google Messages,
calendar, reminders, warning and alarm icons keep their usual alert rules.
The decision uses the mobile notification's tiny icon. A message app with a
different icon may stay quiet. The filter does not read message text or decide
which senders matter. A phone-silent item stays quiet. Existing phone silence
and Do Not Disturb preferences can also hide alerts. If storage cannot return
the record, normal handling applies. Native calls and alarms are unchanged.

## Build

Follow the [PebbleOS toolchain instructions](../README.md) with the SDK version
in [SDK_VERSION](../SDK_VERSION). Use the exact reviewed PBW for the companion
and firmware. Verify its pins first. The 0.3.0 watch package SHA-256 is
`0bb438fe743cb1b338496abf5a3adb9a234b97ee319a22da6d06c4fa357ffad6`.

~~~sh
python3 life-harness/pin_package.py /path/to/Life-Harness-0.3.pbw --check
make -C life-harness test

pbl configure -b build/duo --board asterix -DCONFIG_LIFE_HARNESS=y -DCONFIG_RELEASE=y
pbl bundle -b build/duo
make -C life-harness test-alerts BUILD_DIR="$PWD/build/duo"

for slot in 0 1
do
  pbl configure -b "build/time2-$slot" --board obelix@pvt \
    -DCONFIG_FIRMWARE_SLOT="$slot" -DCONFIG_LIFE_HARNESS=y -DCONFIG_RELEASE=y
  pbl bundle -b "build/time2-$slot"
done
~~~

For a reviewed PBW change, verify its provenance and metadata first. Update
the version guard in `pin_package.py` for a new version. Run the script with
`--write`, review the two generated executable digests, and update the whole
PBW digest in the companion's `PebbleStartup.kt`. Rebuild both sides. The
two checks detect a local mismatch. They do not provide remote attestation,
code signing or a guarantee that an installed file cannot change after a check.

## Verification

Build `qemu_pebble/m4` and `qemu_pebble/m33` separately with the feature enabled.
Use the [emulator](../docs/development/emulation/emulator.md) to check a fresh
boot, a saved alternate face, Back with and without a peek, Middle, custom
holds, option confirmation, restart, app removal, offline launch, delayed
handshake, recording, interruption, cancellation and receipt recovery. Also
build with the feature disabled. The host tests exercise 1,440 clock minutes,
a generated-resource alert matrix and the earlier reference policy in
`home.c`. The live implementation uses PebbleOS click recognizers in
[watchface.c](../pebble/src/shell/normal/watchface.c) and shares timing constants
with the reference. The reference's speculative Up Next, Doing and song intents
are outside the native dispatch path.

## Hardware gate and recovery

This is experimental firmware. Emulator tests do not exercise the physical
microphone, Bluetooth radio, display refresh, battery life, OTA installation
or recovery. Use a test watch with a known working stock recovery route and an
appropriate stock firmware image. Verify the reported hardware identifier
before selecting a bundle. Stop if the board, update path or slot is uncertain.

| Hardware identifier | Build |
| --- | --- |
| `asterix` (15), Pebble 2 Duo | Single normal Duo PBZ |
| `obelix_pvt` (18), Pebble Time 2 running slot 0 | PVT slot 1 |
| `obelix_pvt` (18), Pebble Time 2 running slot 1 | PVT slot 0 |
| Any other identifier, including `obelix_dvt` | No matching package in this preview |

Use the [bundle guide](../docs/pbl/bundle.md) and
[slot rules](../docs/pbl/run.md). A running dual-slot watch writes the other
slot. Recovery firmware (PRF) writes slot 0. These packages contain normal
firmware only. Keep stock recovery intact. To disable the experience, turn
off both options, clear any explicit voice assignment and choose another face.
To remove the firmware changes, restore the correct stock firmware through
its supported update route. Export needed notes before revoking phone capture,
as revocation deletes the associated local tasks and notes.
