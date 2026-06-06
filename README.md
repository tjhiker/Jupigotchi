# Jupigotchi

ATTINY1614-based MiniBadge Tamagotchi-style pet. See `Jupigotchi.md` for the project outline,
`docs/superpowers/specs/` for designs, and `docs/superpowers/plans/` for active plans.

## Layout
- `builds/Jupigotchi_Test/` — canonical Arduino sketch source.
- `builds/*.zip` — versioned zips of the sketch, intended to be flashed via Arduino IDE on a separate machine.
- `tools/gen_visuals/` — Node script that regenerates `jupi_visuals.h` from the pixel-art source of truth.

## Latest build
- `builds/Jupigotchi_Test.zip` — Phase 1 hardware test sketch (canonical latest, generated 2026-06-06).
- `builds/Jupigotchi_Test_t<N>.zip` — task-tagged historical zips for each major checkpoint.
