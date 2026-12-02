# Animations semaine 1 : candidats (phase recherche, rien telecharge ni importe)

Statut : review. Un candidat par besoin (premiere version), alternative si utile.
Regle : aucun lien/licence/prix invente. "A verifier" = non confirme (les pages Fab/itch/Epic renvoient 403 a mon outil, listes de contenu non lues).
Contexte : course avant 640 cm/s, pas de backpedal (demi-tour puis course), pas de controle en l'air, saut ~1,5 m, mouvement instantane.

## Source A (principale) : Game Animation Sample Project (GASP), Epic
- Lien : page Fab via https://www.unrealengine.com/en-US/blog/game-animation-sample ; doc UE 5.8 : https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine
- Prix : gratuit. Licence : usage uniquement avec Unreal Engine, commerce autorise (source : presse CGW/CGChannel 2024 ; la doc Epic ne donne pas de licence ; le texte exact est sur la fiche Fab, a lire).
- Squelette : 500+ animations, compatibles Mannequin UE5 (retarget runtime) ; mise a jour pour UE 5.8 (blog tech Epic). Format mocap, motion matching.
- Contenu confirme par la doc : locomotion, starts, stops, pivots (bases dediees), turn in place (> 50 degres), atterrissages leger/lourd, saut/vaults, strafe. Detail des noms de clips : A VERIFIER dans l'editeur apres telechargement.
- Fréquence d'images / root motion : non confirme (mocap, a lire dans les assets).
- Retarget : le projet est livre avec le squelette Manny : probablement migration directe des AnimSequences ; copier les clips, pas le Blueprint d'anim complet.
- Limite : pas de lancer de sort ni de reaction aux coups confirmes.

## Besoins -> candidat
| Besoin | Candidat | Alternative |
|---|---|---|
| idle | GASP (idle) | Mixamo "idle" (a verifier) |
| course avant 640 cm/s | GASP run (a regler : vitesse de lecture au play-rate ; 640 cm/s est rapide, verifier la vitesse native du clip) | Mixamo run (in place) |
| strafe G/D | GASP strafe | Mixamo strafe run (a verifier) |
| run start / stop (optionnel) | GASP starts/stops | rien (instantane) |
| demi-tour 180 en course (pivot) | GASP pivot | Mixamo turn 180 en course (a verifier) |
| turn in place 90/180 | GASP turn in place | Mixamo turn 90 G/D (a verifier) |
| jump start / fall loop / land | GASP jump + landing leger/lourd | Mixamo jump (a verifier) |
| cast loop + release une main | Rokoko "Free magic-themed animations" (voir ci-dessous) | itch.io kevdev "Human Spellcasting Animations (free)" |
| hit reaction (pushback) | itch.io kevdev (1 hit reaction annoncee) | Mixamo hit reaction (a verifier) |
| stun (optionnel) | Mixamo (a verifier) | rien |

## Sorts : Rokoko free magic-themed animations
- Lien : https://www.rokoko.com/resources/rokoko-mocap-free-magic-themed-animations
- Licence : "any animation, VFX, game, 3D art or other 3D project ... including for commercial use" (texte de la page ; pas de licence separee).
- Gratuit, FBX, 30 FPS, exports Mixamo / Unreal (UE4 et UE5) / HumanIK, pret au retarget. Liste des clips non detaillee sur la page : A VERIFIER.
- Telechargement : formulaire (prenom, nom, email, role...) et consentement marketing : le designer doit le faire lui-meme.
- Retarget : squelette UE annonce, donc probablement Manny direct ou retarget leger ; a verifier a l'import.

## Sorts alternative : kevdev "Human Spellcasting Animations (free)"
- Lien : https://kevdev.itch.io/human-spellcasting-animations-free (page 403 pour moi ; contenu vu via un moteur de recherche : enter casting, casting idle, exit casting, 5 attaques magiques, 1 hit reaction)
- Licence : NON CONFIRMEE (page illisible) : ne pas utiliser avant lecture. Squelette : non confirme (un utilisateur signale un probleme avec le modele masculin).

## Mixamo (repli, retarget necessaire)
- https://www.mixamo.com ; Adobe : usage libre de redevances, y compris jeux video (https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html). Interdit : redistribuer les fichiers bruts (packs, DLC, asset stores).
- Connexion compte Adobe par le designer. Squelette Mixamo : retarget via IK Retargeter obligatoire. Noms exacts des clips (pivot, turn, magic) non verifies par mes recherches.

## Payants (proposes, designer decide, prix NON verifies)
- Caster - Animation Pack (Fab) : casts, loops, transitions, compatible squelette Epic. Prix inconnu.
- Spell/Magic Combat Animation V1 (Fab) : 227 animations, Manny + Mixamo. Prix inconnu.
- Turning Animations Pack (Fab) : turns 45/90/180/360 sur Manny, payant, prix inconnu.
- Rapa Motion Mage Abilities (itch/gumroad) : plutot Mixamo-compatible, payant.
- Free Animation Pack (Fab 8de31c5d-93bc-4bd4-9606-ca789ce91b99) : 24 anims mocap Manny/Quinn, annonce gratuit usage commercial, 120 FPS, root motion + in place ; contenu (saut, turn) NON confirme.

## Manques
Pas de confirmation d'un cast une main + release, ni de hit reaction, avec licence verifiee. Sort le plus simple : Rokoko (a ouvrir). Sinon retomber sur Mixamo ou accepter une pose placeholder (le bras VFX porte le sort).

---
# MISE A JOUR 2026-10-28 (decisions du designer + inventaire)

Decisions : GASP (ajoute a sa bibliotheque Epic/Fab), Rokoko free magic ET Mixamo pour les casts une main, Mixamo "React" in-place pour les hit reactions (blend par os sur le haut du corps). Pas de pack payant.

## Rokoko : contenu reel (pack "Wingardium Leviosa Magic Mocap Pack", telecharge)
- Zip lu sans rien executer ; seul le dossier UE5Manny extrait dans `UE5 Project/SourceArt/Animation/Rokoko/MagicPack/UE5Manny/` (8 FBX, ~25 Mo, NON commite : a decider). Les dossiers Mixamo et UE4Manny du zip ne sont pas extraits.
- Chaque FBX = UN seul take nomme "clip", 30 fps annonce, squelette 82 noeuds dont ball_l/ball_r et ik_* = squelette UE5 Manny. Ce sont donc de longues compilations (plusieurs mouvements a la suite) : il faut les decouper dans l'editeur (Animation Sequence > trim / Create Sub-sequence) apres lecture a l'import. Durees et points de coupe : A MESURER dans l'editeur.
- Fichiers : DrStrangeMagic, Fireballs, GiantEnergyBlast, ForceLevitationProjectiles, MagicExplosion, MagicShields, MagicSnaps, WandSpells.
- Picks (a confirmer a la lecture dans l'editeur) : cast une main loop/release -> Fireballs et ForceLevitationProjectiles (lancers) ; MagicSnaps (cast bref) ; DrStrangeMagic (gestes continus, loop de charge potentielle). Pas de hit reaction ni stun dans ce pack.
- Mains : verifier les doigts (les compilations sont du mocap, doigts souvent captes).

## GASP : statut
Non trouve sur le disque (vault Epic : CommonPo..., FabLibrary sans GASP ; pas de projet GameAnimationSample). UE 5.8 installe en D:\EpicGames\UE_5.8.
Etapes designer : Epic Games Launcher > Fab Library (ou fab.com, connecte) > chercher "Game Animation Sample Project" > Create Project > version 5.8 > dossier hors du repo, ex. D:\UnrealProjects\GameAnimationSample. Ne pas l'ouvrir dans le repo. Me donner le chemin : je migrerai les AnimSequences voulues (Migrate vers le projet DarkTouch, dossier /Game/DarkTouch/Animation/) apres validation.

## Mixamo : liste a telecharger par le designer (connecte, je ne touche pas au compte)
Reglages : Format FBX for Unreal (.fbx) ; FPS 30 ; Skin : With Skin pour le 1er fichier, puis Without Skin pour les suivants ; Keyframe Reduction : none ; cocher "In Place" quand l'option apparait (reacts, casts). Personnage : n'importe lequel (ex. X Bot), le meme pour tout.
Dossier : `E:\GitHub\BB\DarkTouch\UE5 Project\SourceArt\Animation\Mixamo\` (le creer ; clips seuls, pas de dossier dans Downloads).
Recherches (noms de clips de memoire, NON confirmes par moi : verifier en recherchant) :
- Hit reactions : rechercher "react" puis "hit" -> "Standing React Small From Front / Back / Left / Right", "Standing React Large From ...", "Hit Reaction", "Head Hit".
- Stun / etourdi : rechercher "dizzy", "stunned", "stagger".
- Casts une main : rechercher "magic", "cast", "spell" -> clips du type "Standing 1H Magic Attack 01/02/03", "Standing 2H Magic Attack" (1H = une main), "Magic Spell Casting".
- Prendre 2 reacts avant (small/large) + gauche/droite/derriere si dispo ; 1 stun ; 2-3 casts 1H.
Licence Mixamo : usage commercial autorise dans un jeu ; ne pas redistribuer les fichiers bruts (donc ne pas les mettre dans un pack public ; le depot git doit rester prive).

## Plan d'import / retarget
1. Rokoko UE5Manny : import FBX en Skeleton existant SK_Mannequin (UE5), Import Animation seulement, pas de mesh. Decouper les compilations en clips A_Player_Cast_OneHand_* nommes par action generique. Verifier bras cursed (mesh separe, meme squelette) et mains.
2. GASP : migrate des AnimSequences ; sinon retarget runtime non requis (meme squelette).
3. Mixamo : import en squelette Mixamo, IK Retargeter (IK Rig Mixamo -> IK Rig Manny, chaines spine/bras/jambes alignees), Export en AnimSequences Manny ; controle glissement des pieds, mains, clipping bras maudit. In place deja fourni.
4. Hit reaction en couche : dans l'AnimBP, noeud "Layered blend per bone" a partir de spine_01 (blend depth ~ 0.1-0.2 s, mesh space rotation actif) sur un slot "UpperBody" ; la locomotion (course, backpedal/turn around via IsRunningBackwardTurned, IsTurningAround, GetFacingDeltaYaw, IsBackpedaling) reste en dessous. Le Gameplay Programmer possede l'AnimBP C++ : je lui fournis les AnimSequences/Montages (Slot UpperBody) et le nom de slot ; je ne modifie pas la logique. Hit reactions et stun : AnimMontage joues sur ce slot.
5. Nommage : A_<Character>_<Action> dans /Game/DarkTouch/Animation/Player/ ; source/licence consignees ici ; remise au Game Director.

---
# MISE A JOUR 2026-10-28 (inventaire Mixamo + GASP, import toujours BLOQUE sur W1-TD-42)
Fichiers seulement : rien execute, aucun plugin active, .uproject non touche, projet GASP non ouvert.

## Mixamo : inventaire (5 FBX copies dans `UE5 Project/SourceArt/Animation/Mixamo/`, source : `%USERPROFILE%\Desktop\Mixamo's DarkTouch Assets`)
| Fichier | Taille | Skin | Besoin couvert |
|---|---|---|---|
| Standing React Small From Front.fbx | 597 376 | sans skin | hit react petit, avant |
| Standing React Small From Left.fbx | 617 184 | sans skin | hit react petit, gauche |
| Standing React Small From Left (1).fbx | 610 080 | sans skin | DOUBLON probable de Left (taille differente : reglage different ? a comparer a l'import, garder un seul) |
| Standing React Small From Headshot.fbx | 530 640 | sans skin | hit react tete (bonus, utile pour coup fort/stun leger) |
| Standing React Large From Right.fbx | 713 152 | sans skin | hit react grand, droite |
- Lecture binaire FBX seule : aucun Geometry/Deformer, donc 5 fichiers "Without Skin" (le 1er devait etre "With Skin" : pas grave, le squelette est present dans chaque fichier).
- Squelette : 92 noeuds, noms Mixamo sans prefixe `mixamorig:` (Hips, Spine..Spine4, LeftArm, LeftHandIndex1..4, etc.) PLUS des os de style UE (thigh_twist_01_l, lowerarm_twist_01_l, index_metacarpal_l...). Ce n'est pas le squelette Manny : retarget IK obligatoire (chaines Hips/Spine*/bras/jambes a mapper ; doigts Mixamo 1-4 vs Manny 01-03 + metacarpal ; os twist a ignorer).
- Non lisible sans outil : framerate, duree, In Place (translation Hips) : "a verifier a l'import" (si root/Hips derive, cocher dans le retargeter ou re-telecharger avec In Place).
- MANQUENT : hit react Large From Front, From Back (Small et Large), From Right (Small), From Left (Large) ; stun (dizzy / stunned / stagger) ; casts une main (1H Magic Attack, etc.) ; eventuelle mort. Le designer doit les telecharger (memes reglages : FBX for Unreal, 30 FPS, Without Skin, Keyframe Reduction none, In Place, meme personnage). Alternative de repli : miroir gauche<->droite d'un react existant a l'import (Right depuis Left, etc.) et pas de react "back" tant que non telecharge.

## GASP : inventaire (`D:\Assets\GameAnimationSample`, `.uproject` : EngineAssociation 5.8, categorie Samples ; plugins : PoseSearch, Mover, ChaosMover, MotionWarping, Chooser, AnimationLocomotionLibrary, AnimationWarping, RigLogic, HairStrands, StateTree-like (SmartObjects, Locomotor, GameplayInteractions)...)
Meme version moteur que DarkTouch (5.8) : la migration est possible sans conversion de version.
Taille : 3 890 .uasset dans Content.

### Squelette : PAS Manny
- Toutes les animations pointent `/Game/Characters/UEFN_Mannequin/Meshes/SK_UEFN_Mannequin` (lu dans la table de noms des .uasset). C'est le squelette UEFN, different de `/Game/Characters/UE5_Mannequins/Meshes/SK_Mannequin` (squelette Manny/Quinn, 220 Ko). **Retarget requis** (IK Retargeter).
- GASP fournit ce qu'il faut : `/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin`, `/Game/Characters/UE5_Mannequins/Rigs/IK_UE5_Mannequin_Retarget`, et le retargeter `/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin` (source UEFN -> cible UE5 Manny). Le retarget d'animations en batch se fait donc sans creer de rig.
- Le projet DarkTouch a son propre `/Game/Characters/Mannequins/Meshes/SK_Mannequin` (+ CR_Mannequin_*, PA_Mannequin) mais aucun IK Rig/Retargeter : il faudra migrer IK_UEFN_Mannequin, IK_UE5_Mannequin_Retarget, RTG et verifier que leur mesh/squelette cible est bien le SK_Mannequin de DarkTouch (sinon le re-pointer : risque de squelette duplique SK_Mannequin dans /Game/Characters/UE5_Mannequins/).

### Choix (chemins dans `/Game/Characters/UEFN_Mannequin/Animations/`, prefixe M_Neutral_ = pose standard ; M_Relaxed_ = variante detendue, non retenue)
Marque "foot" : variantes `_Lfoot`/`_Rfoot` (selon le pied qui part) : prendre les deux ou une seule au debut.
- Idle : `Idle/M_Neutral_Stand_Idle_Loop` (2,5 Mo, loop). Breaks optionnels `M_Neutral_Stand_Idle_Break_v01..v06`.
- Course avant : `Run/M_Neutral_Run_Loop_F` (loop, 767 Ko). Vitesse native a MESURER a l'import (640 cm/s cible ; regler play rate ou stride warping).
- Course arriere : `Run/M_Neutral_Run_Loop_B` (le jeu fait demi-tour puis court avant : sert seulement si on garde un backpedal).
- Strafe G/D : `Run/M_Neutral_Run_Loop_LL`, `_LR` (gauche), `_RL`, `_RR` (droite) (LL/LR/RL/RR = convention GASP gauche/droite x pied, A CONFIRMER a la lecture), diagonales `Loop_FL/FR/BL/BR`, `Run_Circle_Strafe_L/R`.
- Demi-tour 180 en course (pivot) : `Run/M_Neutral_Run_Pivot_F_B_Lfoot` et `_Rfoot` (avant -> arriere) ; `Run/M_Neutral_Run_Turn_L_180_Lfoot/_Rfoot`, `Turn_R_180_*` (virages 45/90/135/180 en course) ; `Run/M_Neutral_Run_Reface_Start_F_L_180`, `_F_R_180` (demi-tour a l'arret puis depart).
- Turn in place : `Idle/M_Neutral_Stand_Turn_090_L/_R`, `M_Neutral_Stand_Turn_180_L/_R` (aussi 045 et 135).
- Jump : start `Jump/M_Neutral_Jump_F_Start_Stand_Lfoot/_Rfoot` (depart arrete), `M_Neutral_Jump_F_Start_Run_Lfoot/_Rfoot` (en course), `Jump/M_Neutral_Jump_F_Off_Run_Lfoot/_Rfoot` (quitte le sol en course) ; fall loop `Jump/M_Neutral_Jump_Loop_Fall` ; land leger/lourd : `Jump/M_Neutral_Jump_F_Land_Stand_Light_Lfoot/_Rfoot`, `..._Stand_Heavy_*`, `M_Neutral_Jump_F_Land_Run_Light_*`, `..._Run_Heavy_*` (plus Walk, Sprint, Roll, Stumble).
- Run start / stop : `Run/M_Neutral_Run_Start_F_Lfoot/_Rfoot`, `M_Neutral_Run_Stop_F_Lfoot/_Rfoot` (+ directions B, L, R, diagonales).
- Hors scope mais present : Walk, Sprint, Crouch, Slide, Traversal (vault, mantle...), Interactions (shoves, tackle, takedowns), Ragdoll, Poses, AimOffset (45 fichiers) : pas de hit react ni de cast.
- Ces dossiers contiennent aussi des assets PoseSearch (PSS_/PSD_/Mirror), Blend Spaces `BS_*`, a ne PAS migrer.

### Dependances d'une migration (lecture de la table de noms de 2 .uasset ; liste non exhaustive)
- Chaque AnimSequence : `SK_UEFN_Mannequin` (squelette, 107 Ko) ; `/Game/Misc/SandboxAnimCurveCompressionSettings` ; selon le clip : `BP_AnimNotify_FoleyEvent_Run_L/R` (notifies Foley, Blueprints GASP -> sons Audio/Foley, classes sandbox) ; reference a `ExperimentalStateMachineData/PSD_SM_CMC_Loops` / `_Idles` (base de donnees PoseSearch : si c'est une vraie dependance dure, elle tire PoseSearch + schemas + tout le jeu d'anims indexe -> migration enorme ; sinon simple tag).
- Pas de maillage requis par une AnimSequence seule (le squelette suffit). SKM_UEFN_Mannequin (3,3 Mo) et SKM_Manny (19,9 Mo) ne viennent que via les IK Rigs / retargeter (mesh de preview).
- Courbes : les courbes d'anim (variables internes GASP) sont stockees dans les clips ; elles seront retargetees telles quelles.
=> "Migrate" dans l'editeur GASP affichera la liste de fermeture exacte avant validation : c'est le controle a faire avant de confirmer.

## Plan pour chaque option de W1-TD-42
Commun : cible `/Game/DarkTouch/Animation/Player/` (Mixamo/Rokoko/GASP, nomme A_Player_<Action>) ; squelette cible = `/Game/Characters/Mannequins/Meshes/SK_Mannequin`. Verifier ensuite : log (Error|Warning), compile/save, glissement des pieds, doigts, bras maudit. Commit git avant (nouveau systeme/assets en masse).

### Option 1 : activer Python Editor Script Plugin (`Engine/Plugins/Experimental/PythonScriptPlugin` existe dans UE 5.8)
1. Designer ou moi (avec go) : ajouter `PythonScriptPlugin` dans `DarkTouch.uproject`, redemarrer l'editeur (close-editor.ps1 / launch-editor.ps1). Pas de C++.
2. Script `.claude/scripts/ue_import_anims.py` (a ecrire apres go) lance via `UnrealEditor-Cmd.exe DarkTouch.uproject -ExecutePythonScript=... -unattended -nullrhi` ou depuis la console `py`. Etapes : `unreal.FbxImportUI` (import_animations=True, import_mesh=False, skeleton=SK_Mannequin pour Rokoko ; skeleton importe pour Mixamo, anim_sequence_import_data.import_uniform_scale, frame rate source) -> `AssetImportTask`(automated=True, save=True) -> `AssetToolsHelpers.get_asset_tools().import_asset_tasks`.
3. GASP : script de retarget : `unreal.IKRetargetBatchOperation.duplicate_and_retarget(assets_to_retarget, source_mesh, target_mesh, ik_retarget_asset, search='', replace='', prefix='A_Player_', suffix='')` en pointant le RTG migre.
4. Mixamo : creer IK Rig Mixamo + RTG vers Manny (Python peut creer les assets mais le mapping des chaines est plus sur a la main/via `IKRigController`), puis le meme batch.
Risques : plugin experimental (stabilite), modifie le .uproject (config du designer), API Python des IK Rig partielle.

### Option 2 : import manuel par le designer (zero outil)
1. Content Browser > `/Game/DarkTouch/Animation/Player/` > Import ; choisir les FBX Rokoko (`SourceArt/Animation/Rokoko/MagicPack/UE5Manny/*.fbx`) : Skeleton = SK_Mannequin, Import Animations seulement, Import Mesh decoche, 30 fps.
2. Mixamo : importer un FBX (squelette Mixamo cree + mesh decoche si sans skin), creer IK Rig sur ce squelette, puis un IK Retargeter Mixamo -> Manny (chaines mappees), puis clic droit sur les clips > Retarget Animations (Export). Repeter pour les 5 FBX avec le meme rig.
3. GASP : Migrate (voir plus bas) puis retargeter `RTG_UEFN_to_UE5_Mannequin` : selectionner les clips > Retarget Animations > cocher "Duplicate" avec prefixe A_Player_.
4. Il me previent ; je verifie par MCP (lecture des assets, log) et renomme/range avec son go.
Cout : environ 30-60 min d'editeur pour lui ; aucun changement de projet.

### Option 3 : commandlet C++ d'import
1. Module editor-only dans `Source/` (ex. `DarkTouchEditor`) ou plugin `Plugins/GameSystems/AnimImport` (UncookedOnly/Editor), classe `UDarkTouchImportAnimCommandlet : UCommandlet`, `Build.cs` : AssetTools, UnrealEd, EditorScriptingUtilities, AnimationBlueprintLibrary/IKRig/IKRigEditor.
2. Import : `UAssetImportTask` + `UFbxImportUI` (bImportAnimations, Skeleton, bImportMesh=false) -> `FAssetToolsModule::Get().ImportAssetTasks`. Retarget : `UIKRetargetBatchOperation::DuplicateAndRetarget`.
3. Donnees (liste fichier -> nom) dans un DataTable/DataAsset (regle : pas de nombres en dur) ; test d'automatisation `DarkTouch.Animation.Import`.
4. Build complet (build.ps1), lancer `UnrealEditor-Cmd.exe DarkTouch.uproject -run=DarkTouchImportAnim -unattended`, relire le log.
Risques : le plus long (module + Build.cs + cycle verify), mais le plus reproductible, sans plugin experimental.

## Migration GASP : deux methodes
A. Editor "Migrate" depuis le projet GASP (clic droit sur l'asset > Asset Actions > Migrate, ou sur le dossier) vers `E:\GitHub\BB\DarkTouch\UE5 Project\Content`.
 + calcule la fermeture de dependances, copie les .uasset en conservant les chemins `/Game/...`, affiche la liste avant d'executer.
 - exige d'ouvrir le projet GASP dans l'editeur (non fait par moi), Migrate conserve les chemins GASP (`/Game/Characters/UEFN_Mannequin/...`, `/Game/Blueprints/AnimNotifies`, `/Game/Misc`) : pollue Content et peut dupliquer `UE5_Mannequins/SK_Mannequin` (collision de nom avec `/Game/Characters/Mannequins/` : pas le meme chemin donc pas d'ecrasement, mais deux squelettes Manny a reconcilier). Renommer/deplacer ensuite via l'editeur (redirectors) avec go du designer ; prevoir un dossier de staging.
B. Copie de .uasset avec leurs dependances, chemins preserves (robocopy dans `UE5 Project/Content/...` editeur ferme).
 + scriptable, pas d'editeur GASP necessaire ; je peux le faire de suite pour une liste de clips.
 - il faut calculer la fermeture moi-meme (les imports sont dans la table des .uasset, pas de lecteur fiable sans l'editeur) ; une dependance oubliee donne des refs cassees ; les .uasset 5.8 non verifiables sans ouverture ; ne pas toucher aux `.uexp/.ubulk` (verifier s'il y en a, les copier ensemble).
Recommandation : A pour une premiere passe (liste exacte de fermeture), en selectionnant seulement les ~40 clips + RTG, puis supprimer ce qui est tire en trop (avec go). Risques communs : dependances PoseSearch (PSD) tirees, BP_AnimNotify_* (Blueprints GASP qui referencent Audio/Foley), alerte "asset deja existant", et le squelette UEFN reste dans le projet (necessaire pour le retarget, supprimable apres export).

---
# MISE A JOUR 2026-10-28 (Python active, import + retarget faits ; Mixamo bloque sur 1 fichier)

Outils : `UE5 Project/Tools/Python/` (README). PythonScriptPlugin est dans le .uproject (il etait deja charge via ToolsetRegistry). Scripts lances en headless (`run_ue_python.ps1`), editeur ouvert ou ferme.
Squelette cible unique : `/Game/Characters/Mannequins/Meshes/SK_Mannequin` (aucun squelette Manny duplique ; verifie par deps_report : seules dependances hors dossier Animation = SK_Mannequin).
Dossiers : `/Game/DarkTouch/Animation/Player/` (casts ; hit reacts a venir), `.../Player/Locomotion/` (GASP), `.../Source/` (sources brutes importees), `.../Retargeting/` (IK rigs + RTG reutilisables).

## Table de correspondance (besoin -> asset) pour le Gameplay Programmer
Durees en s ; vitesse = vitesse horizontale native du root (cm/s). Le root motion est porte par l'os `root` (enable_root_motion vrai) sauf mention. Chemins relatifs a `/Game/DarkTouch/Animation/Player/`.
| Besoin | Asset | Duree | In place ? | Notes |
|---|---|---|---|---|
| Idle | Locomotion/A_Player_Idle | 10.0 | oui | loop |
| Course avant (640 cm/s) | Locomotion/A_Player_Run_F | 2.50 | non (root motion, 516 cm/s) | loop. Vitesse native 516 : play rate 640/516 = 1.24 (ou ignorer le root motion et piloter par la capsule) |
| Course arriere | Locomotion/A_Player_Run_B | 2.57 | non (310 cm/s) | seulement si backpedal garde ; rate 2.06 pour 640 : trop |
| Strafe gauche / droite | Locomotion/A_Player_Run_LL, _LR (gauche), _RL, _RR (droite) | 2.37-2.43 | non (361 cm/s) | convention GASP L/R = pied, a confirmer visuellement ; a 640 il faudrait rate 1.77 (deconseille : preferer Run_F + rotation) |
| Diagonales | Locomotion/A_Player_Run_FL, _FR (516), _BL, _BR (310) | 2.5 | non | loops |
| Demi-tour 180 en course (pivot) | Locomotion/A_Player_RunPivot_180_Lfoot / _Rfoot | 3.2 / 3.1 | non (decale ~2 m, 65-72 cm/s) | choisir selon le pied au sol ; clip long : couper ou accelerer si demi-tour instantane |
| Virage 180 en course | Locomotion/A_Player_RunTurn_L_180_Lfoot/_Rfoot, A_Player_RunTurn_R_180_* | 3.4-3.6 | non (7-8 m) | tres long, probablement trop pour 640 cm/s |
| Turn in place 90 / 180 | Locomotion/A_Player_TurnInPlace_090_L/_R, _180_L/_R | 2.0 / 2.17 | oui (derive < 6 cm) | |
| Depart course | Locomotion/A_Player_RunStart_F_Lfoot/_Rfoot | 2.6-2.8 | non (11-12 m) | |
| Arret course | Locomotion/A_Player_RunStop_F_Lfoot/_Rfoot | 4.07 | non (4.3 m) | long |
| Saut : depart arrete | Locomotion/A_Player_Jump_Start_Stand_Lfoot/_Rfoot | 2.4-2.5 | oui en XY | chute verticale dans le root |
| Saut : depart en course / quitte le sol | Locomotion/A_Player_Jump_Start_Run_*, A_Player_Jump_OffRun_* | 1.6-2.5 | non (~500 cm/s) | |
| Chute (loop) | Locomotion/A_Player_Fall_Loop | 3.33 | oui | le root descend de 31 m sur le clip : ne pas utiliser le root motion |
| Atterrissage leger | Locomotion/A_Player_Land_Stand_Light_*, A_Player_Land_Run_Light_* | 2.1-2.8 | stand : quasi ; run : non (13-15 m) | pas de version lourde |
| Cast une main : boucle | A_Player_Cast_OneHand_Loop_A (1.90), _Loop_B (1.00) | | oui (derive pelvis <= 10 cm) | main droite dominante |
| Cast une main : release | A_Player_Cast_OneHand_Release_A (1.03), _B (1.27), _C (1.93) | | oui | main droite dominante |
| Hit react petit (4 directions + tete) | Front 1.267 s, Left 1.200, Right 1.000, Back 1.267, Head 0.967 (`/Game/DarkTouch/Animation/Player/A_Player_HitReact_Small_Front/Left/Right/Back/Head`) | voir ci-dessous | pieds plantes, derive nette ~0, sway du corps 1.7-12.4 cm (pas du root motion) | Mixamo (Converter), importe direct sur SK_Mannequin |
| Stun | `A_Player_Stun` (Mixamo Dizzy Idle) | 4.533 s | pieds plantes, sway 14.4 cm | Mixamo (Converter) |
| Cast une main : sort | `A_Player_Cast_OneHand_Spell_01` (2.267 s), `A_Player_Cast_OneHand_Attack_01` (2.300), `_02` (2.200), `_03` (2.300) | | Spell_01 : pieds plantes ; Attack_01/02/03 : les pieds avancent 19-26 cm (petit pas) | Mixamo (Converter) ; gaucher/droitier : pose de depart main gauche tendue, a verifier a l oeil |

Notes GASP : les notifies Foley (les BP GASP ne sont pas dans ce projet) ont ete retires : plus aucun notify sur ces clips, a recreer si besoin (footsteps). Pas de montage ni d'AnimBP crees (le Gameplay Programmer cable l'AnimBP). Les clips GASP sont des clips de motion matching (longs, root motion, courbes internes GASP inutilisees).

## Casts Rokoko : decoupes (provisoires, a valider visuellement)
Source : `Source/Rokoko/Rokoko_<fichier>` (8 compilations importees, 30 fps, 22.9 a 37.3 s). Decoupe automatique par analyse du mouvement des mains (os hand_r / hand_l relatifs au pelvis) ; verification numerique : clips decoupes identiques image par image a la source (ecart 0), pelvis stable. Je n'ai pas pu les voir jouer.
| Clip | Source | Plage (s) | Pourquoi |
|---|---|---|---|
| Cast_OneHand_Loop_A | MagicSnaps | 13.30-15.20 | main droite active (gauche calme), meilleure paire de poses debut/fin (ecart 4.0) |
| Cast_OneHand_Loop_B | DrStrangeMagic | 26.00-27.00 | segment main droite dominante, boucle 1 s (ecart 4.5) |
| Cast_OneHand_Release_A | MagicSnaps | 16.50-17.55 | geste bref main droite (129 cm/s, gauche 21) |
| Cast_OneHand_Release_B | MagicSnaps | 24.65-25.95 | idem (119 / 19) |
| Cast_OneHand_Release_C | MagicSnaps | 9.45-11.40 | geste plus ample (94 / 38) |
Le bras maudit est le bras DROIT : coupes choisies main droite dominante. Licence Rokoko : usage commercial autorise (texte de leur page). Les 8 compilations completes restent importees pour re-decouper (tout est dans `Tools/Python/cut_rokoko.py`).

## GASP : source + licence
Game Animation Sample Project (Epic), 36 clips M_Neutral_* choisis par nom exact, retargetes UEFN -> Manny avec le RTG d'Epic (`Retargeting/RTG_UEFN_to_Manny`, rig cible IK_Manny_Retarget re-pointe sur SKM_Manny_Simple de DarkTouch). Licence : Epic, usage avec Unreal Engine uniquement, commerce autorise ; ne pas reutiliser hors Unreal (flag reutilisation). Migration par copie ciblee de .uasset : la fermeture de dependances complete = 1180 paquets / 1.07 Go (notifies Foley, PSD, AnimBP), non retenue. Staging supprime ; il reste `Source/GASP/SK_UEFN_Mannequin`, `SKM_UEFN_Mannequin`, `SandboxAnimCurveCompressionSettings` (necessaires aux retargets futurs, ~3.5 Mo).
Controles faits : squelette = SK_Mannequin pour les 36, durees, derive du root. Foot sliding / doigts / bras maudit NON regardes (je ne vois pas l'animation) : a verifier dans l'editeur (Game Director).

## Mixamo : DEBLOQUE (2026-10-28, Mixamo Converter, import direct sans retarget)
Fichiers copies dans SourceArt/Animation/Mixamo/ (git-ignore), depuis Telechargements (le dossier Bureau ne contenait que les 5 anciens) : Dizzy Idle, 1H Cast Spell 01, 1H Magic Attack 01/02/03, 2H Magic Attack 01, 2H Magic Area Attack 01, React Small From Back (+ variante "(1)"), React Small From Right (+ "(1)"), plus les 5 precedents (Large From Right ignore : decision "pas de Large").
Probleme : TOUS les FBX sont "Without Skin" (aucun mesh). UE ne peut pas creer le squelette Mixamo depuis un FBX sans mesh ("Failed to find any bone hierarchy" / "nothing to import"). J'ai tente de fabriquer un FBX stub avec un triangle skinne : UE le lit mais refuse ("StubMesh has no bones") ; arret apres 3 essais. De plus la pose de repos d'un FBX sans skin est l'image 0 de l'animation, pas une T-pose : un squelette fabrique donnerait un mauvais retarget.
Action designer (1 minute) : mixamo.com > personnage X Bot (ou Y Bot) > animation "T-Pose" > Download > FBX for Unreal, Skin "With Skin", 30 FPS > enregistrer en `UE5 Project\SourceArt\Animation\Mixamo\Mixamo_TPose_WithSkin.fbx`. Scripts prets : `import_mixamo.py "Mixamo_TPose_WithSkin.fbx"` puis `retarget_mixamo.py` (SKM_Mixamo + squelette, import des clips, IK Rig auto, retargeter, retarget, verrouillage du deplacement horizontal du Hips si > 5 cm, noms A_Player_HitReact_Small_Front/Left/Right/Back/Head, A_Player_Stun, A_Player_Cast_OneHand_Spell_01 et Attack_01..03). Non testes de bout en bout (seuls les appels IK Rig / Retargeter ont ete testes avec le rig UEFN).
Les variantes "(1)" (Left, Right, Back) ont une taille differente de l'original : sans doute In Place coche ou non ; le script importe les deux (_v2) pour comparer la derive.
Licence Mixamo : usage libre de redevances dans un jeu ; ne pas redistribuer les FBX bruts.

# MISE A JOUR 2026-10-28 (Mixamo Converter : import direct sur SK_Mannequin, plus de retarget)
Le designer a converti les FBX avec Mixamo Converter (squelette Manny, 161 os dont les os IK). Copies dans `SourceArt/Animation/Mixamo/Converted/` (git-ignore, 16 FBX : 1H x4, 2H x2 non importes dans le jeu, Large non retenu, React Small Back/Left/Right + variantes "(1)", Front, Headshot, Dizzy). Import via `Tools/Python/import_mixamo_converted.py` (importeur legacy, snap to frame, squelette SK_Mannequin, staging puis suppression), finalisation `finalize_mixamo_converted.py`, controle `check_mixamo_converted.py`.
Choix des doublons "(1)" : Back = original (6.9 cm contre 7.0, meme pose de depart que les casts), Left = original (6.5 contre 7.3), Right = "(1)" (1.7 cm contre 7.2). Front et Headshot : un seul fichier.
Controles : les 10 clips sont sur SK_Mannequin, 30 fps. Os : aucun os tordu (aucune rotation locale a l'image 0 a plus de 100 degres de la pose de reference), gauche/droite et orientation identiques a GASP/Rokoko, tete au-dessus du pelvis. Seule bizarrerie : l os IK `ik_hand_gun` tourne de 111 deg dans le groupe de 5 FBX (Front, Headshot, Back(1), Left(1), Right) : os IK sans peau, sans effet visuel tant qu aucun IK ne l utilise.
In place : le mouvement horizontal est porte par l os `root` (le pelvis ne bouge pas par rapport au root) ; la derive NETTE debut/fin est ~0 (< 0.5 cm) et le root motion est desactive, donc la capsule ne bouge jamais. Les pieds restent plantes pendant que le corps oscille (sway). J ai teste le verrouillage du root XY (clips > 5 cm) : il fait glisser les pieds de 6 a 25 cm, donc REFUSE, clips laisses tels quels (flag). Variable a regler au besoin : `LOCK` dans finalize_mixamo_converted.py.
Pose de depart : deux groupes de poses d image 0 (pied avant/arriere) : casts, Back, Left, Right = groupe A ; Front, Headshot = groupe B (pied droit plus en arriere de ~8 cm). Un blend de 0.1-0.2 s au debut les absorbe.
Non importes (2H, a titre d information) : Standing 2H Magic Attack 01 (2.700 s) et 2H Magic Area Attack 01 (2.967 s, utile pour un AoE / spin plus tard) ; React Large From Right (decision : pas de Large).
Foot sliding fin / doigts / bras maudit (mesh separe) : non vus a l ecran, a verifier dans l editeur. Licence Mixamo : usage libre de redevances dans un jeu, ne pas redistribuer les FBX bruts (aucun FBX committe).
