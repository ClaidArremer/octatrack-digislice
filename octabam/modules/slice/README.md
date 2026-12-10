# DIGISLICE (FLEX-SLICE; SLICER until build 33)

A FLEX machine for sample chains, the Digitakt slice machine's way, with glide. Choose **DIGISLICE** on a track's machine list (double-tap the track key, LEFT, then DIGISLICE). Build 34 renamed it from SLICER: only the name shown changed (MACHINES' CLIENTS row, from `scripts/install-into-octabam.sh`); the module key (SLICER), the signature 'S','L',1 and the Part bytes are as before, so a SLICER track from an earlier build is a DIGISLICE track. Emulator (build 34): the machine list's row 6 reads DIGISLICE, the list's header MACHINE:DIGISLICE and the SRC page's bar SRC>DIGISLICE, all in full. It plays FLEX's sample slot; double-tapping a DIGISLICE track's key afterwards opens straight on the sample list.

| page | A | B | C | D | E | F |
|---|---|---|---|---|---|---|
| SRC | PTCH | SLCE (NOTE, 1 …) | | RATE | GLID | |
| SRC SETUP | LOOP | | | | | |

- **SLCE** picks the slice (FLEX's own slicing, always on). The whole slice plays (no LEN).
- **GLID** OFF: instant, as stock. 1-127: each new note glides from the last note's pitch, 5 ms at 1 to 2 s at 127. A pitch lock or LFO glides too.
- Starts with LOOP ON and timestretch OFF; SETUP's RATE, TSTR and TSNS are hidden (build 23): slices play whole.
- SLCE runs to the sample's slice count: the Flex slot's record (`0x100b14f0 + 1096 slot`, its count at +1092), the track's slot at Part + `0x2cb + 5t`; 64 when it has none (build 23).
- With **OCTASEQ** on the track and SLCE at its first slice, the type's notes pick slices instead of pitches: note 0 the first slice, +1 the next, and so on (a note below 0 comes up an octave, 12 slices).

How: a MACHINES client (octabam's `modules/machines`; its CLIENTS row is added by `scripts/install-into-octabam.sh`), signed 'S','L',1. GLID is RTRG's byte, so it locks per step and save with the Part. The kind table's FLEX renderer entry points at `sl_render`, which glides a SLICER track's pitch word (Tim Hastie's sample-glide approach in octabam's synth module, ANALOG BD's wrapper) and hands the stock renderer RTRG 0 so it never retrigs; other FLEX tracks call the stock renderer unchanged.

Emulator (29 Nov 2026): the page and SETUP draw as above; OCTASEQ's SNAKE on a SLICER track wrote STRT locks 3, 7, 10, 12 (no PTCH locks); with a high glide the pitch word was caught mid-glide (raw 95.03 heading for 99).

Double tap: stock's machine list opens on the track's row, and for a client row stock has no slot list to show (a blank page). MACHINES (patched by `octabam/patches/machines-chooser-pick.patch`) opens a client that plays its base's slot on the base's slot list instead, the cursor on the base while it's open, as SRC SETUP's pick does: the header names the client, a commit signs the client, and LEFT puts the cursor back on the client's row. Emulator (29 Nov 2026, build 14): double tap on a SLICER track showed FLEX's slot list headed MACHINE:SLICER; a slot picked there left the track PLAYBACK>SLICER; LEFT showed the machine list on SLICER.

SLCE (build 16): STRT 0 shows as NOTE: the notes (CHROMATIC's keys, the arp, OCTASEQ) pick the slices, slice 1 when none does. STRT 1 and up show as slices (STRT / 2 + 1), and the notes play the slice's pitch. Only the name changes: the sound engine reads STRT as stock does.

Build 25: SLIC is held ON every UI tick (MACHINES' client tick `sl_mc_tick`) in the Part, its SRAM copy and the live lane `0x80000830 + 72t + 1` (PARAM_PAGES.md 5b), which the engine plays from; with it OFF the track played from the sample's start. AMP HOLD starts at 0 on a first signing (`mc_first_signed`). Emulator: SLIC poked OFF on a signed track (Part and lane) was back ON by the end of the run; an unsigned FLEX track's were untouched.
