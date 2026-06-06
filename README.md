# Jupigotchi

ATTINY1614-based MiniBadge Tamagotchi-style pet. See `Jupigotchi.md` for the project outline,
`docs/superpowers/specs/` for designs, and `docs/superpowers/plans/` for active plans.

## Layout
- `builds/Jupigotchi_Test/` — canonical Arduino sketch source.
- `builds/*.zip` — versioned zips of the sketch, intended to be flashed via Arduino IDE on a separate machine.
- `tools/gen_visuals/` — Node script that regenerates `jupi_visuals.h` from the pixel-art source of truth.
