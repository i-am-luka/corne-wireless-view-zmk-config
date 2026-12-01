# Retro left display and Bongo Cat right display

This configuration is pinned to ZMK `v0.3` and vendors a custom nice!view
shield under `config/boards/shields/nice_view_retro_bongo`.

## Display contents

- Left (central): local battery percentage and bar, USB/Bluetooth connection
  state, five Bluetooth profile indicators, and the active layer name.
- Right (peripheral): local battery percentage and split-link state, plus the
  Bongo Cat artwork. The paws alternate for key events detected on the right
  half and return to rest on release.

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

The right half does not receive the central half's WPM stream in standard ZMK
split transport, so the right-side cat reacts to right-half key events only.
A future split-RPC extension would be required for all-key WPM animation.
