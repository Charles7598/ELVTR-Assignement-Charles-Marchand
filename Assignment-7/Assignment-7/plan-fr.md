# Devoir 7 « Complete AI Dev Pipeline » — plan pour Dark Touch (2026-12-01)

Ce document est pour toi (le designer). Les textes à coller dans le rendu sont en anglais, dans
[submission-texts.md](submission-texts.md). Le script de la vidéo : [video-script.md](video-script.md).
L'audit commencé : [audit/pipeline-audit.md](audit/pipeline-audit.md).

Rien n'a été publié, aucun compte créé, rien poussé. Les 3 décisions qui te reviennent sont dans l'inbox
(**W2-PROD-01, 02, 03**).

## 1. Ce que le dépôt contient déjà comme pipeline (état des lieux)

| Couche | Où | Ce que ça fait | Chiffres |
| --- | --- | --- | --- |
| Orchestrateur | Claude Code (session principale, Opus 5.5) | Lit `CLAUDE.md`, `canon.md`, `plan.md`, délègue | — |
| Agents spécialisés | `.claude/agents/*.md` + `review/review-desk.agent.md` | 14 rôles (gameplay, UI, IA, anim, son, musique, level, balance, producer, directeurs, coordinateur de machines) + Review Desk | 15 définitions |
| Mémoire partagée | `Agentic Documentation/canon.md`, `open-questions.md`, `art-direction.md`, `GDD-full.md` | La source de vérité de chaque règle et chiffre ; ce qui n'est pas tranché n'est jamais inventé | — |
| Accès au moteur, éditeur ouvert | MCP Unreal (`unreal-mcp`, plugin d'Epic) | Crée des Blueprints enfants et data assets, compile, sauve, lance PIE, lit le log | — |
| Accès au moteur, éditeur fermé | `UE5 Project/Tools/Python/*.py` via `run_ue_python.ps1` (UnrealEditor-Cmd headless) | Écrit directement des `.uasset` : data assets, imports de sons, d'icônes, d'animations, retarget, salles du niveau | 113 scripts (63 qui créent ou importent des assets) |
| Code généré | `Source/DarkTouch/` + plugin `Plugins/GameSystems/` (16 modules génériques, chacun avec README) | Tout le gameplay en C++, tous les chiffres en data assets | ~86 000 lignes C++, 266 .cpp |
| Juges automatiques | `run-tests.ps1` + tests d'automatisation UE | Chaque règle chiffrée a un test | 208 tests |
| Garde-fou | `.claude/hooks/verify.ps1` (hook Stop / SubagentStop) | Build du C++ modifié, rapports de crash, erreurs du log ; renvoie l'agent corriger, 3 essais max | `test-verify.ps1` : 11/11 |
| Humain dans la boucle | `review/inbox.js` + `review/index.html` + `decisions.md` | Une seule page pour toutes tes décisions | 181 items, 175 répondus |
| Multi-machines | `.claude/hooks/coordinator.sh` + agent machine-coordinator | Synchronise pc-fixe / pc-portable / téléphone par git | 254 commits depuis le 26/10 |
| Outils externes | ChatGPT (concepts), ElevenLabs (sons, `review/sons.csv`), Meshy / AccuRIG (persos), Mixamo | Les agents écrivent les prompts, toi tu génères, les scripts importent et branchent | 67 lignes de sons |
| Devoirs précédents | `Assignment-3` à `Assignment-6` | Équipe d'agents, pipeline de contenu (critic loop), agent de code orienté but, Style Guide Agent | coûts mesurés : 1,81 $ à 7,51 $ par run |

**Le meilleur exemple de flux « sortie d'agent → moteur, sans reformatage »** : les 26 variantes de sorts.
Tes réponses W2-GD-05/06 → `canon.md` → `make_variants.py` (écrit par l'agent) → `run_ue_python.ps1` lance
Unreal sans fenêtre → le script crée `DA_Variants` (classe C++ `UVariantCatalog` du plugin `Variants`) et
règle `DA_MainMenu` → l'écran Builds et les sorts lisent ce data asset en jeu → 7 tests
`DarkTouch.Variants.*` + `GameSystems.Variants.*` le vérifient → le hook `verify.ps1` bloque si erreur.
C'est le fil rouge proposé pour la vidéo et pour l'Integration Breakdown.

## 2. Le lien jouable (critère bloquant)

**Constat** : Unreal 5 n'exporte pas en WebGL/HTML5. Le projet n'a jamais été packagé. `Content/` pèse
603 Mo (dont des tests et des bancs d'essai qui ne doivent pas partir). La carte de démarrage du jeu est
`L_MainMenu`, l'éditeur ouvre `L_Graybox`.

### Option A — Build Windows packagé sur itch.io (recommandée)

- Page itch.io « Downloadable », un zip Windows. Le joueur clique Download, dézippe, double-clique
  `DarkTouch.exe`. C'est le format standard qu'un correcteur connaît.
- **Pour tenir les 2 minutes** :
  - Build *Shipping*, compression Oodle des paks, ne cuire que `L_MainMenu` + la carte jouée (pas les bancs
    de test, le VFX lab, `Content/DarkTouch/Tests`). Objectif : zip **≤ 600 Mo** (≈ 1 min 30 à 50 Mbit/s).
    À mesurer au premier package : si c'est plus gros, on coupe encore.
  - Cocher « Include app-local prerequisites » : pas d'installeur Visual C++ à lancer.
  - Le jeu doit s'expliquer tout seul : au premier lancement, une carte des contrôles (touches, clic,
    sorts) en surimpression, et « Jouer » mène directement au niveau. C'est une petite fonctionnalité à
    construire complète (C++, UI, test) avant le package.
  - Sur la page itch : une ligne « Windows 10/11 · Download · unzip · run DarkTouch.exe », 3 captures, un GIF.
    Ce n'est pas une instruction d'installation, c'est le minimum de toute page itch.
- **Risques** : un correcteur sur Mac ne peut pas jouer ; Windows SmartScreen affiche « Windows a protégé
  votre PC » pour un exe non signé (il faut cliquer « Informations complémentaires → Exécuter quand même ») ;
  une connexion lente dépasse les 2 minutes. Parade : le dire en une ligne sur la page, mettre la vidéo
  de gameplay en tête de page.
- **Coût** : 0 €. Compte itch.io gratuit (c'est toi qui le crées). Upload par le navigateur jusqu'à
  1 Go par fichier, au-delà avec l'outil `butler` d'itch.
- **Lien permanent** : il marche tant que la page existe, même si la correction a lieu dans 3 semaines.

### Option B — Pixel Streaming (le jeu tourne sur un serveur, le joueur le voit dans son navigateur)

- Vrai « clic et joue », marche sur Mac et même sur téléphone.
- **Mais** : il faut une machine avec GPU allumée en permanence pendant toute la période de correction
  (date inconnue), un serveur de signalisation, souvent un serveur TURN, et une instance par joueur
  simultané. Sur AWS une instance GPU d'entrée de gamme coûte de l'ordre de 0,5 $/h, soit ~12 $/jour,
  ~370 $/mois (prix à vérifier au moment de choisir). Les services gérés (Arcware, Vagon Streams, PureWeb…)
  évitent la mise en place mais ont des quotas d'essai limités en minutes.
- Si l'instance s'arrête, le lien est cassé → note plafonnée à 50 %. Latence d'entrée sensible pour un jeu
  d'action à visée.

### Recommandation

**Option A**, avec la vidéo de gameplay en haut de la page itch. Elle est gratuite, permanente, et un lien
qui ne casse pas pèse plus que le confort du navigateur. Pixel Streaming seulement si tu sais que les
correcteurs n'ont pas Windows : dans ce cas, un service géré avec essai gratuit, comme lien secondaire.

**Étapes (après ton accord, W2-PROD-01)** :
1. Carte des contrôles au premier lancement (fonction complète : C++, widget, test, vérifiée en PIE).
2. Réglages de package : cartes à cuire, exclusions, Shipping, prérequis locaux (config ini, commit).
3. Package via `RunUAT BuildCookRun` (script `.claude/scripts/package.ps1` à écrire, dans la boucle de
   vérification comme les autres), test du zip sur une session Windows propre : chronomètre de
   « clic sur le lien » à « je contrôle le héros ».
4. Toi : créer le compte itch.io et la page (je prépare le texte, les captures et le GIF), uploader.
5. Test final : quelqu'un qui ne connaît pas le jeu ouvre le lien, chronométré.

## 3. Le dépôt GitHub

**Constat** : `Charles7598/DarkTouch` est **privé** (l'API GitHub renvoie 404 sans connexion). Le rendre
public pose deux problèmes : `Content/` contient des animations Mixamo importées et des assets dont la
licence interdit de republier les fichiers (W1-ANIM-41), et le dépôt fait plusieurs centaines de Mo.

**Recommandation : un dépôt public dédié au pipeline**, par exemple `darktouch-ai-pipeline`, copié (pas
déplacé) depuis le dépôt du jeu :
- `.claude/agents/`, `.claude/hooks/`, `.claude/scripts/`, `CLAUDE.md` ;
- `review/` (la page, l'inbox, decisions.md, review-desk.agent.md, sons.csv) ;
- `UE5 Project/Tools/Python/` (les scripts headless) ;
- `UE5 Project/Plugins/GameSystems/` (le C++ générique, sans contenu binaire) ;
- `Agentic Documentation/` (canon, GDD) et les dossiers `Assignment-4` à `Assignment-7` ;
- un README qui montre le flux et renvoie vers la page itch et la vidéo.
Un script de synchronisation (copie + vérification qu'aucun `.uasset`/`.fbx` ne part) le garde à jour.
Alternative : laisser le dépôt du jeu privé et inviter le correcteur comme collaborateur, mais il faudrait
connaître son identifiant GitHub.

Décision : **W2-PROD-02**. Création du dépôt et push seulement sur ton « oui ».

## 4. La vidéo

Script complet dans [video-script.md](video-script.md) : 4 min 30 environ, 6 scènes, fil rouge les
variantes de sorts (de ta réponse dans l'inbox au sort qui change en jeu, tests verts). Tu enregistres
avec OBS (ou la Xbox Game Bar, Win+Alt+R). Je prépare l'état de départ (un data asset à régénérer, une
branche de démo) pour que tout ce qui s'affiche soit réel.

## 5. L'audit et l'analyse des coûts (> 20 pages)

Plan dans [audit/pipeline-audit.md](audit/pipeline-audit.md), les 4 premiers chapitres sont déjà écrits,
avec les vrais chiffres. Sources de coûts :
- **Tokens Claude mesurés** dans les journaux de Claude Code de ce PC (1er nov. – 1er déc.) :
  1 755 appels, 1,67 M de tokens générés, 737 M lus en cache → **~288 $ en équivalent API** pour ce qu'il y
  a sur pc-portable. Les sessions de pc-fixe ne sont pas sur ce PC : à mesurer là-bas avec le même script
  (`audit/tools/usage.py`). Ce que tu paies réellement dépend de ton abonnement : **à me donner** (W2-PROD-03).
- **Run de Review Desk** : ~65 000 tokens, ~0,20 à 0,65 $ en équivalent API sur Sonnet selon la part en cache.
- **Devoirs 4 à 6** : coûts mesurés par run (1,81 $ ; 6,09 $ ; 6,26 / 7,51 / 7,48 / 2,01 $).
- **ChatGPT** (concepts) et **ElevenLabs** (sons) : il me faut ton abonnement (prix/mois) et, si tu l'as,
  le nombre d'images et de crédits utilisés. Je ne les invente pas.
- **Ton temps** : le coût caché principal (les réponses dans l'inbox, les tests en jeu).

## Ce qu'il me faut de toi

Dans l'inbox (`review/index.html`) :
- **W2-PROD-01** : itch.io (A) ou Pixel Streaming (B) — et sais-tu si les correcteurs ont Windows ?
- **W2-PROD-02** : dépôt public dédié, ou rendre DarkTouch public, ou invitation privée.
- **W2-PROD-03** : valider le plan de l'audit + le script vidéo, et me donner tes abonnements (Claude,
  ChatGPT, ElevenLabs, autres) pour les coûts réels.

## Décisions (2026-12-01)
- **W2-PROD-01 → A** : itch.io, zip Windows. Prochaines étapes : carte des contrôles au premier lancement,
  réglages de package, `package.ps1`, test chronométré du zip. Le compte et la page itch.io : toi.
- **W2-PROD-02 → A** : dépôt public dédié au pipeline. Prochaine étape : script de copie (aucun `.uasset` ni
  `.fbx`), puis création du dépôt et push sur ton go.
- **W2-PROD-03 → Validé**. Abonnements : Claude Pro, Meshy Pro ; ChatGPT gratuit (30 images), ElevenLabs
  gratuit (2 000 crédits) ; 20 h par semaine. Reporté dans l'audit (4.4). Reste : les prix exacts de Claude Pro
  et Meshy Pro sur tes factures, et `usage.py` sur pc-fixe.
- Prix (2026-12-01) : Claude Pro 20 $ par mois en mensuel (17 $ par mois en annuel), hors taxes, d'après
  claude.com/pricing ; Meshy Pro 19 € (toi). Reporté dans l'audit (4.4).
- Sessions de pc-fixe : inaccessibles pour longtemps (toi, 2026-12-01). L'audit présente les tokens de
  pc-portable comme un échantillon mesuré, sans extrapoler, avec le nombre de commits par machine pour
  donner l'échelle. Le coût réellement payé n'en dépend pas (un seul abonnement pour les deux PC).

## Avancement (2026-12-01, soir)
- Fait : carte des contrôles (C++ `DTControlsCard`, page Controls du menu pause, ouverture au premier jeu, 3 tests
  `DarkTouch.Controls.*`, 211/211), réglages de package dans `DefaultGame.ini`, `.claude/scripts/package.ps1`.
- Premier package : 30 min, **zip de 482 Mo** (`UE5 Project/Saved/Package/DarkTouch-Windows.zip`, hors git).
- Reste : ton test chronométré du zip (W2-PROD-04), puis la page itch.io (texte : `itch-page.md`) et l'upload par toi.
- 2026-12-01 : page itch.io en ligne (blocage : Visibility). **Test chronométré : 1 min 20** du clic sur Download au
  héros (50 s de téléchargement, puis dézipper et jouer), sous la limite de 2 min. W2-PROD-04 validé.
- Page itch.io : https://logoshelio.itch.io/dark-touch

## Avancement (2026-12-01, 20h)
- Effets visibles dès la première fois : module `EffectWarmUp` (plugin GameSystems), précompilation au lancement du
  niveau, bouton « Preparing effects... » sur la carte. Mesuré en build packagé. Bouton Play de la carte corrigé.
  Texte de debug coupé. 213 tests verts. **Nouveau zip à remettre sur itch.io** (W2-PROD-05).
- Audit terminé : `audit/pipeline-audit.md` et **`audit/pipeline-audit.pdf` (22 pages)**.
- Export public prêt (`Documents/GitHub/darktouch-ai-pipeline`, vérifié) : il faut le dépôt GitHub (W2-PROD-06).
- **Il ne reste que : la vidéo (toi, `video-script.md`), le nouvel upload itch, le dépôt GitHub, puis coller les
  textes de `submission-texts.md`.**
