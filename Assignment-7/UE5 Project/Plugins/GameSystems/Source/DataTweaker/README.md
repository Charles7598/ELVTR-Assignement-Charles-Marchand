# DataTweaker (editor module)

A panel to tweak the game's numbers in one place: **Tools > Data Tweaker** (or the console command
`DataTweaker.Open [Group]`).

- **Groups** (top): each group lists data assets, e.g. Spells, Combat, Enemies. They come from the settings below: a new
  asset that matches a group appears after *Refresh*, no code to change.
- **Assets** (left): pick one. An asset with unsaved edits shows a `*`.
- **Values** (right): every editable value of the asset, with the engine's usual property widgets and search. The data
  assets it points to directly (hard references, e.g. a spell's effect) are shown below it, so a spell's cost and cast
  time sit next to its damage and radius.
- Edits apply to the loaded asset at once, also while the game runs in Play: code that reads the value when it is used
  (damage, pushback, cast time) changes immediately; values read once when the game starts (a maximum) change on the
  next Play.
- **Save (N)** writes the edited assets of the page; **Revert** reloads them from disk (not during Play).

## Setup (Project Settings > Plugins > Data Tweaker, saved in DefaultEditor.ini)
`Groups`: each with a `Name`, an optional `Folder` + `NamePrefix` (every asset of the folder and its subfolders whose
name starts with the prefix, sorted by name) and optional explicit `Assets` (listed first, in order).

## Code
- `FDataTweakerModel` (no UI): `MatchesGroup`, `FindGroupAssets`, `FindLinkedAssets`, `MakeDisplayName`.
- `SDataTweakerPanel` (Slate, details views from the PropertyEditor module), `FDataTweakerModule` (tab, menu, console
  command).

Tests: `GameSystems.DataTweaker.*` (no game content).
