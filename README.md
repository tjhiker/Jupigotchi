# Jupigotchi

ATTINY1614-based MiniBadge Tamagotchi-style pet. See `Jupigotchi.md` for the project outline,
`docs/superpowers/specs/` for designs, and `docs/superpowers/plans/` for active plans.

## Layout
- `builds/Jupigotchi/` — Phase 2 gameplay Arduino sketch source.
- `builds/Jupigotchi_Test/` — Phase 1 hardware test sketch (historical, not iterated further).
- `builds/*.zip` — versioned zips of the sketches, intended to be flashed via Arduino IDE on a separate machine.
- `tools/gen_visuals/` — Node script that regenerates `jupi_visuals.h` from the pixel-art source of truth.

## Latest build
- `builds/Jupigotchi.zip` — **Phase 2** gameplay sketch (canonical latest, 2026-06-06).
- `builds/Jupigotchi_t<N>.zip` — Phase 2 task-tagged historical zips for each major checkpoint.
- `builds/Jupigotchi_Test.zip` — Phase 1 hardware test sketch (historical reference).
