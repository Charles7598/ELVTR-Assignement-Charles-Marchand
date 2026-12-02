# Passation — reprendre Dark Touch (2026-11-17)

Note pour la personne qui reprend le projet et pour sa session Claude Code.
Elle complète `CLAUDE.md` (lu automatiquement) : lis CLAUDE.md d'abord, puis cette note.

## Comment démarrer
1. Ouvre Claude Code à la racine du repo (`E:\GitHub\BB\DarkTouch` sur pc-fixe).
2. Le hook de démarrage (`.claude/hooks/coordinator.sh`) dit sur quelle machine tu es et fait le pull.
   Sur une machine qu'il ne connaît pas, il te demande laquelle c'est : réponds-lui.
3. Si du C++ a été tiré : `.claude\scripts\build.ps1`, puis `.claude\scripts\launch-editor.ps1`.
4. Le serveur `unreal-mcp` marche seulement avec l'éditeur ouvert. S'il ne répond plus, reconnecte-le avec `/mcp`.
5. Lis `Agentic Documentation/canon.md` (la référence pour chaque règle et chaque nombre), puis `open-questions.md`.

## Passation pc-fixe → pc-portable (2026-11-17) — à lire en premier
Le designer travaille sur **pc-portable jusqu'à la fin de la formation**. Tout est commité et poussé sur `origin/main`.

**À faire en arrivant sur pc-portable :**
1. Le hook de démarrage fait le `git pull`. **Le C++ a beaucoup changé** depuis le 14 : lance `.claude\scripts\build.ps1`, puis
   `.claude\scripts\launch-editor.ps1`, puis `.claude\scripts\run-tests.ps1` (**184 tests** passent sur pc-fixe).
2. Reconnecte `unreal-mcp` avec `/mcp` une fois l'éditeur ouvert.
3. Ouvre `review/index.html` : **2 en attente**, W2-SND-01 (7 questions du Sound Designer) et W2-UI-12 (barre d'ordres à tester en jeu).

**Ce qui a été fait sur pc-fixe du 15 au 17 :**
- Sorts : **Frenzy** (cri, 10 s de rage pour tous les soldats), **Power of Below** (15 s de lancer boosté ; le plugin Casting a
  maintenant des « casting boosts »), Hunger absorbe sa fumée comme des orbes de soin. Menu pause : une page Debug.
- **Niveau de test : 6 salles** de combats croissants (`Tools/Python/make_six_rooms.py`), mannequins d'entraînement = peau du Guard
  en T-pose. Porte ouverte entre le couloir du fond et la salle 5 ; le designer a bouché lui-même un trou dans le mur.
- IA : deux unités qui se battent tiennent leur position (plus de glissade de côté).
- **Écran d'armée sur T** (« Le Cortège ») + panneau sur Tab ; un soldat tombé montre son prix de résurrection (60 % du coût de Raise).
- **Groupes de commandement « Les Sceaux »** (W2-UI-09/10, validé) : sceaux sur l'écran T, un soldat peut être dans plusieurs groupes,
  Ctrl+1/2/3 sélectionne un groupe (plugin Army : groupes).
- **Barre d'ordres « La Bascule »** (W2-UI-11, commit dffcdd5) : Ctrl+1/2/3 fait basculer la barre sur Attaquer / Protéger / Bouger
  (touches A, E, R), cadre à la couleur du groupe, bannière. Plugin Army : `IssueGroupOrder`, `GetOrderOf`, `OnGroupOrder`.
  IA : `ADTEnemyAIController` lit l'ordre (Attack force la cible, Protect cherche la menace sur le maître, Move tient un point).
  Assets : `Tools/Python/make_order_icons.ps1` (icônes) puis `make_order_bar_assets.py` (DA_Order_*, OrderSlots du joueur).
  **Comportements provisoires** (W2-UI-12 et open-questions.md : ne pas trancher à la place du designer). **Pas encore fait :**
  marqueur d'ordre au sol, sons des ordres. **Pas encore vérifié à la main :** Ctrl+1 puis A/E/R, et que Ctrl+1 ne lance pas le
  sort de la touche 1.
- **Devoir 5 (`Assignment-5/`)** : agent de code orienté but, rendu complet avec vidéo en jeu (voir son README).

**Pièges appris cette semaine :**
- Acteurs externes (OFPA) : un script Python headless qui déplace un acteur existant doit appeler `actor.modify()` puis sauver
  `actor.get_package()`, sinon rien n'est écrit sur le disque même si le script dit « saved ».
- Python UE : un `UENUM` et un `USTRUCT` au nom proche (`EArmyOrder` / `FArmyOrder`) donnent tous deux `unreal.ArmyOrder` : nommer
  les structs autrement (d'où `FArmyMemberOrder`).
- Fichiers CRLF : un `perl -pi` ou `sed` qui ne matche pas échoue en silence. Vérifie le diff après chaque édition en shell.
- PIE par HTTP quand les outils MCP de la session sont déconnectés : dot-source `.claude/scripts/ue-common.ps1`, puis `Invoke-McpTool`
  avec `EditorToolset.EditorAppToolset.StartPIE` et `{"options":{"bSimulate":false,"playMode":"PlayMode_InViewPort"}}`.

**Absent de GitHub (exprès) :** `UE5 Project/SourceArt/` (73 Mo, 80 fichiers : FBX Mixamo, sources des VFX). Mixamo interdit de
publier les fichiers bruts (W1-ANIM-41). Il ne sert qu'à **relancer** les scripts d'import d'animations ; le jeu lui-même est complet
dans `Content/`. Pour relancer ces scripts sur pc-portable, recopie ce dossier depuis pc-fixe (clé USB ou Drive).

## Passation pc-portable (2026-11-14)
- Sorts validés sur pc-portable cette session : **Swap** (échange de place avec le soldat visé), **Rot** (malédiction de fissures
  lumineuses, 10 s) et **Hunger** (dévorer un de ses soldats pour soigner le héros : mâchoires 3D, cadavre gardé dans l'armée,
  soin plafonné par rang 30/40/50/60 %, cooldown 10 s, touche Maj+A). Hunger : la dernière retouche de drain (inbox **W2-GP-50**)
  attend encore le test du designer.
- **Le C++ a changé** : pc-fixe doit lancer `build.ps1` avant d'ouvrir l'éditeur. 167 tests passent sur pc-portable.
- Les sources git-ignorées `UE5 Project/SourceArt/` (mâchoire Hunger en FBX, veines de Rot en PNG, Unholy Impale en FBX) se
  régénèrent avec les scripts Blender de `UE5 Project/Tools/Blender/vfx/` (`make_hunger_jaw.py` pour la mâchoire).
- Le son de morsure de Hunger reprend les sons de Reap en attendant SND-018.

## Où on en est (2026-11-13)
- **Les ennemis du graybox** (salle Est, dossier `ArmyRooms` de l'Outliner) : Guard, Tank, Blademaster, Rogue. Chacun a son corps
  AccuRIG (son propre squelette, animé depuis Manny par un retargeter) et ses armes. Le Tank, le Blademaster et le Rogue sont des
  enfants de `BP_DTEnemy_Guard` : leurs chiffres sont une copie de ceux du Guard (`DA_Enemy_<Nom>`, à régler par le designer).
  - Tank : épée et bouclier-tour (tenu plus bas), ses propres idle/course/attaque (Mixamo arm-space 90), cou de taureau gardé.
  - Blademaster : espadon à deux mains (x1,5), idle, course, slash, **attaque tournoyante d'approche**, **idle de temps en temps**.
  - Rogue : deux sabres (x1,5), idle bouclé, course aux mains fermées, 360, **double frappe** (un coup par passe), saut comme dash.
- **Règles C++ ajoutées** (`ADTEnemyCharacter`, `ADTEnemyAIController`) : attaque d'approche (`FDTEnemyChargeAttack` : lancée quand
  l'écart restant est entre la distance que son clip parcourt et cette distance + la portée ; le clip joue sur place et le code
  déplace l'ennemi le long du mouvement mesuré), idle de temps en temps (`IdleBreakAnimations`, 10-20 s dans la définition),
  coups multiples d'une attaque (`FollowUpHitTimes`).
- **Les scripts qui fabriquent tout ça** (`UE5 Project/Tools/Python/`, éditeur fermé, via `run_ue_python.ps1`) : `make_char_ar.py <Nom>`
  (import AccuRIG), `char_bench_retarget.py` (banc de test), `make_tank.py`, `make_tank_anims.py`, `make_blademaster.py`,
  `make_rogue.py`, `make_rogue_anims.py`. Les réglages (tailles, angles, prises) sont des constantes en haut de chaque script.
- 164 tests passent. Ça compile sans avertissement.
- **Attention :** les FBX Mixamo sources sont dans `UE5 Project/SourceArt/`, que git ignore. Sur une autre machine, les animations
  déjà importées sont là (dans `Content/`), mais relancer un `make_*_anims.py` / `make_blademaster.py` demande d'abord de recopier
  les FBX dans `SourceArt/Animation/Mixamo/Converted/` (ils sont sur pc-fixe).
- Un éditeur ouvert verrouille les fichiers : les scripts headless échouent alors à sauvegarder (`Error saving`). Toujours fermer
  l'éditeur avant de les lancer.

## Inbox (review/inbox.js, page review/index.html)
Il reste **W2-GP-44** (les animations du Rogue) à valider. Tout le reste est répondu (`review/decisions.md`).
Quand le designer colle un bloc « RÉPONSES REVIEW », la session les enregistre elle-même (règles dans `review/review-desk.agent.md`).
**Ne réponds pas à sa place.** Sur un choix de design, c'est lui qui a le dernier mot.

## Prochaine étape pour les ennemis
- **Mage et Berserker** : leurs fichiers sont prêts pour AccuRIG (`Art/Characters/<Nom>_AccuRIG/<Nom>_for_AccuRIG.fbx`). Le designer
  les rigge, envoie sur ActorCore (3 places max sur son compte : télécharger puis supprimer chaque perso), télécharge au format Unreal
  et envoie le zip. Ensuite : `make_char_ar.py <Nom>` (le cou du Berserker, taureau, est corrigé tout seul), banc de test sur 7
  animations, armes, animations.
## Pistes repérées, pas encore faites (à faire valider avant)
- Canon : un élite a un cadre doré sur sa barre de vie. Aujourd'hui `bElite` existe sur l'ennemi, mais la barre ne l'affiche pas.
- Canon : maintenir Alt affiche toutes les barres de vie et tous les widgets de cadavre. Ce n'est pas encore codé.

## Règles de travail apprises avec le designer (en plus de CLAUDE.md)
- **Pas de rustine.** On repart d'une base propre et on avance une étape testée à la fois. Exemple : le Hero refait à partir d'un modèle Meshy neuf qui correspond au mannequin.
- **Rigs et skins.** Teste-les dans UE sur au moins 7 animations. Regarde les doigts, les twist bones, le cou et la cape avant de rendre le travail.
- **Devoirs d'école (dossiers `Assignment-N/`).** Les sorties, la trace d'exécution et les copies des entrées vont *dans* le dossier rendu. Le devoir A3 a perdu un point pour ça.
- Écris au designer en français. Termine chaque étape par « Inbox : N en attente — ouvre review/index.html ».

## Fichiers ignorés par git
`UE5 Project/SourceArt/` (sources Mixamo, sur pc-fixe), les dossiers `*.fbm/` (textures que Blender extrait d'un FBX, refaites à chaque import) et
`UE5 Project/Content/DarkTouch/Tests/` (clips des bancs de test, refaits par les scripts).
