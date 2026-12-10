# DIGISLICE for Octatrack

**For the Elektron Octatrack MKII, OS 1.40C only.**

A FLEX machine for sample chains that plays them the Digitakt slice machine's way, with glide: SLCE picks the slice,
or set it to NOTE and the notes pick the slices. A module for [octabam](https://github.com/sambanks/octabam) (module key `SLICER`; it shows as
**DIGISLICE** on the machine list). You build it into an image from your own copy of OS 1.40C.

By Robbie (designed and tested on an Octatrack MKII). GPL-3.0.

> **Status: build 38** (10 Dec 2026), the build running on Robbie's Octatrack.

> Pairs with [OCTASEQ](https://github.com/ClaidArremer/octatrack-octaseq): with SLCE on NOTE, OCTASEQ's sequences, its arp and the CHROMATIC keys play the slices.

> **Also for the Octatrack, each in its own repo:** [OCTASEQ](https://github.com/ClaidArremer/octatrack-octaseq) (sequencer types, an arp and a scale keyboard), [MOCKTRON](https://github.com/ClaidArremer/octatrack-mocktron) (a master stage on the main outs), [MASHUP](https://github.com/ClaidArremer/octatrack-mashup) (beat-repeat and stutter on the main outs) and [SHAMPLE](https://github.com/ClaidArremer/octatrack-shample) (record the main outs to the card). Each builds on its own, or together in one image.

> Unofficial and unsupported, not made or endorsed by Elektron. Flashing a non-official OS is at your own
> risk: see octabam's [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md) for recovery. Built images contain
> Elektron's OS: never share them. Share this source instead.

## Using it

A FLEX machine for sample chains: on the machine list as **DIGISLICE** (build 34: SLICER renamed; tracks set to SLICER before are DIGISLICE tracks, settings and all). SRC: PTCH, SLCE, (blank), RATE, GLID, **MODE** (build 36). MODE is how a slice plays, as the Digitakt's play modes: **FWD** (once: the default from build 37), **LOOP** (forward, looping, what DIGISLICE did before build 36) and **PIPO** (ping-pong). It locks per step and saves with the Part. SETUP's LOOP is gone (MODE does its job); timestretch is off, as slices play whole. REV and REV LOOP are still to come: played backwards from a trig, the Octatrack starts at the slice's beginning and runs out at once, so reverse needs the slice started from its end first. RATE is tape speed (negative plays the slice backwards). SLCE starts at **NOTE**, then slices 1 up to the sample's slice count (a 32-slice chain stops at 32; 64 for a sample with no slices; build 38: the dial reaches the far right on the last slice), as the Digitakt's slice machine. On NOTE the notes pick the slices: the trig keys in CHROMATIC (key 1 = slice 1, OCTAVE a bank of 16 further), the arp and OCTASEQ, and slice 1 plays when no note does. On a slice, that slice plays and the notes play its pitch, in the track's KEY. The whole slice plays; GLID OFF plays each note instantly, 1-127 glides each new note from the last (5 ms to 2 s). Double-tapping a DIGISLICE track's key opens straight on its sample list. A track made DIGISLICE starts with AMP HOLD at its minimum, and DIGISLICE keeps slicing on whatever happens (build 25: a SLICER track could play from the sample's start until SLIC was turned off and on). More in `octabam/modules/slice/README.md`.

## Build and install

You need an [octabam](https://github.com/sambanks/octabam) checkout set up as in its [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md),
with your own copy of OS 1.40C (made and tested with octabam at `ad1523f2`, 5 Dec 2026). It uses octabam's own MACHINES module (the shared machine list).

```bash
scripts/install-into-octabam.sh /path/to/octabam     # copies the module, its patches and the remix in
cd /path/to/octabam
make image REMIX=digislice-alone BUILD=1 VERSION=DSLICE1
```

This writes:
- `out/OCTATRACK_DSLICE1.bin`: copy it to the CF card root, then PROJECT > SYSTEM > OS UPGRADE.
- `out/OCTATRACK_OS1.40C_DSLICE1.syx`: the same image, for flashing over MIDI.

Raise BUILD each time you flash. `remixes/digislice-alone` is the stock Octatrack with DIGISLICE added. To put it in a
remix of your own (with the others above, say), add `"SLICER"` and what it needs to the remix's `modules`
(see octabam's [COMPOSING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/COMPOSING.md) and `remixes/digislice-alone/remix.py`).

To go back to stock, flash Elektron's OS 1.40C.

> Unofficial and unsupported, not made or endorsed by Elektron. Flashing a non-official OS is at your own
> risk: see octabam's [BUILDING.md](https://github.com/sambanks/octabam/blob/main/docs/guide/BUILDING.md) for recovery. Built images contain
> Elektron's OS: never share them. Share this source instead.

## Credits

- After the Digitakt's slice machine. Built on octabam's MACHINES (the shared machine list).
- Firmware addresses are from octabam's reverse-engineering notes (`docs/firmware/`).

## Licence

GPL-3.0. See [LICENSE](LICENSE).
