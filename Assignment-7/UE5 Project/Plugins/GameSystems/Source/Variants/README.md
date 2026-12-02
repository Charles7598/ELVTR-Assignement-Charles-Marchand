# Variants

Spell variants between runs: which variants exist, which the player level unlocks, and the player's loadout.

- `UVariantCatalog` (data asset): every variant (`FVariantInfo`: id, spell, name, description, tint, unlock
  level), the spells with their group and unlock level (`FVariantSpellInfo`), and the player levels that open
  each variant slot (`SlotUnlockLevels`).
- `FVariantLoadout` (saved by the game): the equipped variant ids and the ones already seen.
- `UVariantLoadoutLibrary`: the rules. One variant per spell at most; as many as the open slots; only unlocked
  ones (variant and spell level); equipping another variant of an equipped spell replaces it without a new slot;
  a variant is "new" from its unlock until the player sees it; `Prune` drops what the level no longer allows.

The plugin knows nothing of the game: the game saves the loadout, shows the screen and applies the effects.
Tests: `GameSystems.Variants.*`.
