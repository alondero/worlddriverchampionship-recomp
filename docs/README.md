# Documentation map

Start with:

- [Architecture](architecture.md) — host/runtime/guest ownership and seams.
- [Decompilation approach](decompilation.md) — incremental source recovery ethos,
  registry contract, and [progress map](decompilation-progress/index.html).
- [Testing](testing.md) — evidence levels and test selection.
- [Runtime verification](runtime-verification.md) — launch, replay, and inspect game scenarios.
- [Publishing](publishing.md) — source hygiene and public-release checks.
- [Debugging](debugging.md) — reproduce, minimise, instrument, verify.
- [Configuration](configuration.md) — host settings and environment knobs.
- [Making mods](modding.md) — car and trackside models, `mod.json`, and the tool that checks them.
- [Cheats](cheats.md) — session unlocks, original effects and ROM research.
- [Graphics capabilities](graphics-capabilities.md) — peer comparison and WDC limits.
- [Rendering and frame rate](rendering.md) — how a frame is produced, what
  caps it at 30 fps, and the routes to smoother motion.
- [Peer projects](peer-projects.md) — conventions distilled from AeroGauge and
  Automobili Lamborghini.
- [ROM reference](reference/rom.md) — measured identity, layout, and symbols.
- [Runtime reference](reference/runtime.md) — scheduler, threads, VI, and RSP.
- [Renderer reference](reference/renderer.md) — RT64 ownership and port hooks.
- [Distance and detail](reference/visibility.md) — car/track LOD, section pop-in and enhancement hooks.
- [Audio reference](reference/audio.md) — RSP audio and host output.
- [Physics reference](reference/physics.md) — car dynamics, tires, integration, and contacts.
- [Race frame reference](reference/race.md) — countdown, pause, replays, texts and results.
- [Timing reference](reference/timing.md) — samples, steps, frames and retraces, and which logic counts which.
- [Track reference](reference/track.md) — track files, sections, walls and the driving line.
- [Drawing reference](reference/drawing.md) — cameras, polygon packets, cars and effects.
- [Menu reference](reference/menus.md) — front-end pages, panels and titles.
- [Career reference](reference/career.md) — teams, records and Controller Pak notes.
- [Ghosts and leaderboards](reference/leaderboard.md) — ghost files, `wdc_verify_ghost` and the server protocol.
- [Online races](reference/netplay.md) — rollback, snapshots, the protocol and what routers allow.
- [Text reference](reference/text.md) — 2D images, fonts and text objects.
- [System reference](reference/system.md) — boot, threads, memory, files and controllers.
- [Library reference](reference/sdk.md) — the libultra and C library code in the ROM.
- [Unknown variables and fields](reference/unknowns.md) — what the recovered code touches but nobody understands yet.
- [Input reference](reference/input.md) — peer controls patterns and shared frontend APIs.
- [Glossary](glossary.md) — project terminology.

Player-facing pages should stay short and avoid internal terms. Developer pages
should record stable facts and commands, not session chronology or guesses.
- [First playable](first-playable.md) - tested route, controls, limitations, next work.
