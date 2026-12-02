# VfxTweaker (editor module)

A panel to tweak Niagara effects live: **Tools > VFX Tweaker** (or the console command `VfxTweaker.Open [EffectName]`).

- **Effect list**: every Niagara system in the configured folders (subfolders included). A new effect appears after
  *Refresh list*: no code to change.
- **Preview**: picking an effect opens the lab map, plays the effect in a loop (restarted when it ends) on the preview
  character (or alone, untick *On the preview character*), frames the camera and switches the viewport to realtime and
  game view. The preview actors are temporary: never saved, the level is not marked dirty.
- **Values**: every visible, editable local value of every module (float, int, bool, vectors, colours), grouped by
  emitter and module, including the values nested in dynamic inputs (e.g. the min and max of a random range).
  Editing one writes it into the effect right away (it recompiles and restarts), also while dragging (at most every
  0.1 s). Linked inputs and data interfaces other than float curves are not listed.
- **Curves**: float curves (e.g. sprite size or alpha over the particle's life, "Scale Factor > Value > FloatCurve")
  show their shape and one row per key (time 0..1, value), with + Add key and - (remove). Writing the keys keeps the
  curve's other settings; tangents are automatic (smooth).
- **Save effect** writes the asset; **Revert** reloads it from disk (drops unsaved edits).

## Setup (Project Settings > Plugins > VFX Tweaker, saved in DefaultEditor.ini)
`EffectFolders`, `LabMap`, `PreviewMesh`, optional `PreviewAnimation` (on the preview mesh's skeleton; empty = reference
pose), `PreviewLocation`, `CameraOffset`.

## Code
- `FVfxTweakerModel` (no UI): `FindEffects`, `CollectTweakables`, `ApplyTweakable`. Built on the engine's public
  `UNiagaraExternalEditUtilities` (NiagaraEditor), so it works on any system without converting values to user
  parameters.
- `SVfxTweakerPanel` (Slate), `FVfxTweakerPreview` (lab actors and camera), `FVfxTweakerModule` (tab, menu, console command).

Tests: `GameSystems.VfxTweaker.*` (on engine templates, no game content).
