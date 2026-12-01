# Retro left display and Bongo Cat right display

This configuration is pinned to ZMK `v0.3` and vendors a custom nice!view
shield under `config/boards/shields/nice_view_retro_bongo`.

## Display contents

- Both halves: a compact monospace `> CORNE`, `CON: TRUE/FALSE`, `BAT: …%`
  header, without icons, a border, or a footer label.
- Left (central): connection means the selected USB/Bluetooth host is connected.
  The existing five Bluetooth profile indicators remain beneath the header.
- Right (peripheral): connection means the split link to the left is connected.
  Bongo Cat responds to presses on both halves, with a 150 ms visible paw pulse.

The keymap is not modified by this customization.

## Licensing

The base nice!view shield is adapted from ZMK and is MIT-licensed. Bongo Cat
artwork and frame data are adapted from `dsifry/nice-view-mod`, also under the
MIT License. Its required license notice is included as
`LICENSE.dsifry-nice-view-mod` beside the custom shield sources.

## Build

Push the branch to GitHub only after reviewing it. The existing GitHub Actions
workflow will build both halves using ZMK `v0.3`. Download the resulting
artifact and flash the left and right UF2 files to their matching halves.

`bongo_sync.c` sends left-half taps through ZMK v0.3's existing split
run-behavior command to a display-only behavior on the right. It also refreshes
the right-half idle timeout through the pinned release's activity listener.
Local right-half taps are rendered directly; they are not echoed over the link.
This carries taps, not WPM. No host keycodes or keymap bindings are added.
