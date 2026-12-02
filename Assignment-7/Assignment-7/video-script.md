# Script de la vidéo — « Dark Touch : le pipeline en marche » (~4 min 30)

Pour toi, qui enregistres. Les **actions** sont en français ; la **voix off** est en anglais (le rendu est
en anglais). Lis-la telle quelle ou reformule-la. Enregistrement : OBS, 1080p, 30 i/s, micro.
Ce qui s'affiche doit être réel : je prépare l'état de départ (voir « Préparation »).

## Préparation (je la fais avant que tu enregistres, sur ton accord)
- Une branche de démo `demo/a7-video` où `DA_Variants` n'a pas encore une nouvelle variante de test
  (ou l'unlock level d'une variante est changé), pour que la régénération montre un vrai changement.
- Éditeur fermé au début de la scène 3 (le script headless en a besoin), ouvert pour les scènes 4-5.
- Fenêtres prêtes : Claude Code, `review/index.html` dans le navigateur, l'Explorateur sur
  `Content/DarkTouch/Data`, Unreal.

## Scène 1 — Le jeu, 20 s
**Action :** 15 s de jeu (Deathbolt, Raise d'un cadavre, l'armée qui attaque).
**Voix off :** "This is Dark Touch, a dark-fantasy roguelike in Unreal Engine 5.8. Every rule in it is C++
written by AI agents, every number lives in a data asset, and I never open a Blueprint graph. Here is the
pipeline that builds it."

## Scène 2 — L'équipe et la page de décision, 45 s
**Action :** montrer `.claude/agents/` (la liste), ouvrir `gameplay-programmer.md` 3 s. Puis `CLAUDE.md`,
la section « The verify loop ». Puis `review/index.html` : un item répondu (W2-GD-06, les variantes).
**Voix off :** "Fifteen Claude Code agents, one markdown file each. They share one memory, the game's canon,
and one rule book. I only ever answer on this page: 185 items so far. This one is where I chose the spell
variants. My answer became the rule the agents build from."

## Scène 3 — La sortie d'agent arrive dans le moteur, 75 s (le cœur de la vidéo)
**Action :** dans Claude Code, demander :
« Ajoute la variante X au catalogue (canon W2-GD-06) et régénère DA_Variants. »
On voit l'agent éditer `make_variants.py`, puis lancer
`run_ue_python.ps1 -Script make_variants.py`. Montrer la sortie (`Exit 0`, les lignes `LogPython`).
Montrer la date de modification de `DA_Variants.uasset` qui change dans l'Explorateur.
**Voix off :** "The agent edits the variant table, a plain Python script against Unreal's API. Then it runs
Unreal headless, no window, no clicks. The script writes the data asset straight into the project and saves
it. If a field is wrong, the engine refuses it and the run fails: there is nothing to reformat by hand."

## Scène 4 — La vérification automatique, 45 s
**Action :** l'agent lance `run-tests.ps1 -Filter DarkTouch.Variants` (tests verts), puis le hook de fin
s'exécute (montrer la ligne du hook ou `verify.ps1`). Si possible, montrer un ancien cas où le hook a
renvoyé l'agent (capture du log).
**Voix off :** "Every rule with a number has an automation test: 213 of them. When an agent tries to finish,
a hook rebuilds the C++, looks for crashes and reads the editor log. If anything fails, the agent is sent
back. After three failed tries it has to stop and tell me the exact error."

## Scène 5 — Ça marche dans une scène, 60 s
**Action :** ouvrir l'éditeur, Play. Menu principal → Builds → la nouvelle variante apparaît (pastille
« new ») → l'équiper → lancer une run → lancer le sort : l'anneau et la couleur de la variante, l'effet.
**Voix off :** "Back in the game: the Builds screen reads the new data asset, the variant is there with its
'new' badge. Equip it, start a run, cast: the spell changes, with its own ring and colour. No one touched
the editor to wire it."

## Scène 6 — Les autres chaînes et le coût, 30 s
**Action :** défiler `Tools/Python/` (les `make_*`), `review/sons.csv` (prompts ElevenLabs), une capture de
l'audit (tableau des coûts).
**Voix off :** "The same chain builds the test rooms, imports sounds generated from the agents' ElevenLabs
prompts, and retargets animations. The full audit and the cost of every run are in the repository."

## À éviter
- Ne montre pas de clé API, ton adresse e-mail ou la barre d'onglets de ton navigateur.
- Coupe les attentes longues (compilation, chargement) au montage, et dis-le à l'écran (« accéléré »).
