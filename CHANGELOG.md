# Changelog

DIGISLICE for the Elektron Octatrack MKII (OS 1.40C), built with octabam.

## build 38 (9 Dec 2026)

- **DIGISLICE's SLCE dial uses its whole travel**: NOTE at the far left, the sample's last slice at the far right, whatever the slice count (before, the dial was drawn over 0–127, so a 32-slice chain's last slice sat at the top). The page hands the dial SLCE's step (0 to 2 × slices − 1); OCTASEQ's widget (`sl_slce_widget`) scales it over the active track's slices and hands stock's knob (0x400479b4) the result. Emulator, 16 slices: steps 4, 12 and 31 drew at an eighth, a third and the end.

## build 37 (10 Dec 2026)

- DIGISLICE on its own, split out of OCTASEQ, as it is in OCTASEQ build 37 on Robbie's Octatrack.
  Its history up to here is in [OCTASEQ's changelog](https://github.com/ClaidArremer/octatrack-octaseq/blob/main/CHANGELOG.md).
