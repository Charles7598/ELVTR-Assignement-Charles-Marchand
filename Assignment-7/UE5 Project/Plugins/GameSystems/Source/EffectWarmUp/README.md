# EffectWarmUp

Makes every effect show the first time it plays in a packaged game.

A packaged Unreal game compiles the GPU pipeline states (PSOs) of a mesh, material or Niagara effect the first time
it appears, and by default the engine does not draw it until they are compiled (`r.PSOPrecache.ProxyCreationStrategy`
1). A short effect (a half-second impact) is then never seen the first time.

- `UEffectWarmUpSubsystem` (world subsystem): `Start(Roots, Settings)` follows object and class references from the
  roots (data assets, instanced sub-objects, Blueprint classes and their component templates) and collects every
  Niagara system, static mesh, surface material and decal material. It creates a hidden copy of each one far under
  the level (`Settings.Location`), so the engine requests their PSOs, waits until the engine's compile queue is empty
  (at least `MinSeconds`, at most `MaxSeconds`), removes the copies and broadcasts `OnFinished`. It ticks while the
  game is paused, so the game can show a loading or controls screen meanwhile.
- `CollectAssets(Roots, MaxDepth)`: the search alone. Textures, sounds, animations, skeletal meshes, worlds and levels
  are not followed.
- `Settings.SurfaceMesh`: the mesh that carries surface materials found on their own. None = they are skipped.

In the editor there is no PSO precaching, so a warm-up ends after `MinSeconds`.
The plugin knows nothing of the game: the game chooses the roots and what to show while it waits.
Tests: `GameSystems.EffectWarmUp.*`.
