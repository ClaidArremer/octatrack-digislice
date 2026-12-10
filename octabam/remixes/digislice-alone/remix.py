"""digislice-alone: DIGISLICE (module SLICER) on the stock Octatrack: a FLEX machine for sample chains, on the machine list."""

from remix.schema import Evidence, Level, Remix
from remix import stock

REMIX = Remix(
    name="digislice-alone",
    family="mods", evidence=(Evidence(Level.EMULATOR),),
    doc="DIGISLICE (module SLICER) on the stock Octatrack: a FLEX machine for sample chains, on the machine list.",
    modules=("SLICER", "MACHINES", "FRAME GUARD",
             *stock.EFFECTS),
    fallback="NONE",
)
