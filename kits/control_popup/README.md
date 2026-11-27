# Control popup

Portable C99 that shows the MIDI control you just moved: its parameter and value,
on the FM-1's screen, for a moment. A controller's knob stops being a mystery.

## Files

- [control_popup.h](control_popup.h) / [control_popup.c](control_popup.c): the handoff and the popup's lifetime.
- [Tests](tests/control_popup_test.c): newest-wins handoff, clamping, rate limit,
  generation and clock wrap, lifetime, yielding to menus.

```sh
cc -std=c99 -Wall -Wextra -Werror -I kits/control_popup \
  kits/control_popup/control_popup.c kits/control_popup/tests/control_popup_test.c -o /tmp/control-popup
/tmp/control-popup
```

## Contract

- **The MIDI interrupt posts.** `fm1cp_post(&c, id, value, part)` is one 32-bit
  store: no lock, no allocation, safe against the main loop. The newest post wins.
  Post only what the synth actually took (after learn, moved lines and channel filters).
- **The main loop takes.** `fm1cp_take` hands over the newest notice at most once
  per `min_ms`, so a fast sweep does not flood the screen or a screen reader;
  the last position is always delivered.
- **The host says it.** Look up the parameter's own name and format the value
  the way the panel does for its knob. Never a second formatter.
- **Hosts that draw their own popup** call `fm1cp_step` once a frame: it times the
  popup out after `hold_ms`, yields while a menu, dialog or naming screen owns the
  display (posts meanwhile are dropped, not queued), and asks for one full-page
  restore when it ends.
- **Hosts with a message strip** (`FM1CP_NO_STEP`) take and print; the strip
  times out by itself. Define `FM1CP_FN` to place the functions (a cold-flash
  section, `static inline`) before including the source in an amalgamated build.
  All internals are prefixed `fm1cp`, so they cannot collide with host helpers.

Behind a setting, off by default: a controller that suddenly writes on the
screen is a behavior change.

## InfeKt-FM1

[InfeKt-FM1](https://github.com/j0kerpack/InfeKt-FM1) adds **GLO › MIDI › CC SHOW**
(two-part builds): a move on its fixed CC map says the parameter and value in the
status strip (`app_say`), the same words its own knobs show. Learned and moved map
lines already show theirs through the panel. The setting lives in the CC map's
padding byte, so the settings object keeps its size. Adapter and status: the
pull request on that repository.

## Credits and acceptance

Elijah Lucian / Lucian Labs. The behavior follows WaveLoop's Felucca Kit MIDI
popup (track, parameter, value; 1.2 s; menus win; one restore), built on Leo
Kuroshita / Hügelton's Felucca. New code, GPL-3.0-only; retain [credits](../../CREDITS.md).

Host tests validate the core. A host syntax check of InfeKt's two-part builds
validates the adapter. Neither is a firmware build or a hardware test.
