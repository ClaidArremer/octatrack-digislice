"""SLICER -- FLEX-SLICE (OCTASEQ, Robbie / ClaidArremer): a FLEX machine for sample chains, the
Digitakt's slice machine's way, with glide. A MACHINES client (signature 'SL',1; the entry in
modules/machines/manifest.py CLIENTS is added by OCTASEQ's install script).

PLAYBACK: PTCH SLCE ---- RATE GLID ----; SETUP: LOOP and nothing else (timestretch OFF). SLCE runs to the slice count. FLEX's own slicing
(SLIC ON, hidden) makes STRT the slice; GLID (OFF, 1..127: the glide's time) is RTRG's byte, so they lock and save with
the Part. The kind table's FLEX renderer entry goes to sl_render, which glides a SLICE track's pitch
(portamento) and hands the stock renderer RTRG 0; other FLEX tracks call the stock renderer as before.
"""

from remix.schema import Category, Evidence, Kind, Level, Linked, Module, SymbolRef

MODULE = Module(
    name="slice",
    key="SLICER",
    kind=Kind.CF_PATCH,
    category=Category.MACHINES,
    author="ClaidArremer",
    author_url="https://github.com/ClaidArremer",
    evidence=(Evidence(Level.EMULATOR),),
    requires=("MACHINES",),
    doc="FLEX-SLICE: a FLEX machine for sample chains: SLCE picks the slice, GLID glides each note "
        "from the last (OFF, then 5 ms to 2 s); SLCE runs to the sample's slice count; LOOP on, timestretch off.",
    linked=(Linked("sl", "modules/slice/slice_unit.s", cpu="5475", dram=True),),
    symbol_refs=(SymbolRef(0x400d6438, 0x40004008, "sl", "sl_render",
                           note="FLEX renderer: SLICE tracks glide (GLID/PORT) and do not retrig"),),
)
