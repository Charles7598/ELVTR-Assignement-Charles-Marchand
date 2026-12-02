# La vidéo du devoir 7, étape par étape

**Ce que le correcteur doit voir :** un agent IA qui produit quelque chose (ici, des données de jeu), ce résultat
qui arrive tout seul dans Unreal, et qui marche dans le jeu. Ce n'est pas une vidéo de gameplay : c'est une
capture de ton écran pendant que le pipeline travaille. Durée visée : 3 à 4 minutes.

**L'exemple choisi :** la variante « Executioner's Lance » se débloque aujourd'hui au niveau 10. Pendant la vidéo,
tu demandes à Claude de la débloquer au niveau 1. Claude modifie le script, Unreal régénère le data asset sans
fenêtre, les tests passent, et tu montres la variante qui apparaît dans l'écran Builds. C'est un vrai changement,
visible à l'écran, et on l'annule après.

---

## A. Préparer (10 minutes, avant d'enregistrer)

1. **Ferme Unreal** (le script qui écrit le data asset a besoin que l'éditeur soit fermé).
2. **Installe OBS Studio** (gratuit, obsproject.com) si tu ne l'as pas. Dans OBS : Sources → + → « Capture
   d'écran » ; Paramètres → Sortie → format mp4 ; vérifie ton micro dans le mixeur audio.
   Plus simple encore : Win + Alt + R (Xbox Game Bar), mais elle n'enregistre qu'une fenêtre à la fois.
3. **Ouvre ces fenêtres** et range-les pour passer de l'une à l'autre :
   - Claude Code (l'app desktop), une **nouvelle session** dans le dossier DarkTouch ;
   - `review/index.html` dans ton navigateur (l'inbox) ;
   - l'Explorateur Windows ouvert sur `UE5 Project\Content\DarkTouch\Data` (on y verra `DA_Variants.uasset`
     changer d'heure) ;
   - le texte de la voix off (`video-script.md`) sur ton téléphone ou un second écran.
4. **Cache ce qui est personnel** : ferme les onglets du navigateur qui n'ont rien à voir, ton e-mail, etc.

## B. Enregistrer (lance OBS : « Démarrer l'enregistrement »)

**Plan 1 — l'équipe (30 s).** Dans Claude Code ou l'Explorateur, montre le dossier `.claude/agents` (la liste
des agents), puis `CLAUDE.md`. Dis la voix off de la scène 2 de `video-script.md`.

**Plan 2 — la décision humaine (20 s).** Dans le navigateur, ouvre l'inbox, clique le filtre **« Répondu »** en
haut (la page ne montre que « À traiter » par défaut), puis Ctrl+F `W2-GD-06` : montre cet item (tes variantes,
dont la « Lance du bourreau » = Executioner's Lance). Dis : « I only answer on this page; this answer became the rules the agents build from. »

**Plan 3 — l'agent génère (1 min 30, le cœur).** Dans Claude Code, tape exactement :

```
Pour la vidéo du devoir 7 : dans UE5 Project/Tools/Python/make_variants.py, passe le niveau de déblocage
de UnholyImpale.Executioner de 10 à 1. Régénère DA_Variants en headless avec run_ue_python.ps1, puis lance
run-tests.ps1 -Filter Variants. Montre-moi la sortie de chaque étape.
```

Laisse tourner sans couper (tu accéléreras au montage). On voit :
- Claude modifier le script (le diff `10` → `1`) ;
- Unreal qui tourne **sans fenêtre** et les lignes `LogPython` ;
- dans l'Explorateur, **l'heure de `DA_Variants.uasset` qui change** : montre-la ;
- les tests `Variants` verts.

Voix off : scène 3 puis scène 4 de `video-script.md`.

**Plan 4 — ça marche dans le jeu (1 min).** Ouvre Unreal (ou demande à Claude : « ouvre l'éditeur »), clique
Play. Dans le menu principal : **Builds** → la lance « Executioner's Lance » est maintenant disponible au niveau 1,
avec sa pastille « new ». Survole-la. Si tu peux l'équiper, équipe-la, lance une run et tire la lance.
Voix off : scène 5.

**Plan 5 — la fin (20 s).** Montre `Tools/Python` (la liste des scripts `make_*`), puis la première page de
l'audit (`Assignment-7/audit/pipeline-audit.pdf`). Voix off : scène 6. **Arrête l'enregistrement.**

## Sans voix : les sous-titres

Pas de voix off ni de micro nécessaires. Les explications sont dans `video-subtitles.en.srt` (14 sous-titres en
anglais, calés sur les durées ci-dessus : 0:00 équipe, 0:30 décision, 0:50 génération, 2:20 jeu, 3:05 fin).
- Dans OBS, coupe le micro (icône haut-parleur barrée sur « Mic/Aux ») pour ne pas enregistrer de bruit.
- Après l'upload sur YouTube : **Sous-titres** → **Ajouter une langue** (anglais) → **Ajouter** → **Importer un
  fichier** → « Avec minutage » → choisis `video-subtitles.en.srt` → **Publier**.
- Si les temps ne tombent pas juste : donne-moi l'heure de début de chaque étape dans ta vidéo (ex. « décision à
  0:41, génération à 1:02 ») et je recale le fichier ; ou fais glisser les blocs dans l'éditeur de sous-titres de
  YouTube.

## C. Après

1. **Remets la vraie valeur** : dans Claude Code, tape
   `Annule le changement de la vidéo : remets UnholyImpale.Executioner au niveau 10 et régénère DA_Variants.`
2. **Montage** (facultatif) : coupe les attentes longues et écris « accéléré » à l'écran. Clipchamp (fourni avec
   Windows) suffit.
3. **Mets la vidéo en ligne** : YouTube → Créer → Importer, visibilité **Non répertoriée** (seuls ceux qui ont
   le lien la voient). Copie le lien.
4. **Donne-moi le lien** : je le mets dans `submission-texts.md`, le README du dépôt et la page itch.

## Si quelque chose coince pendant l'enregistrement

- « Error saving » dans la sortie de Claude : Unreal est encore ouvert. Ferme-le et redemande.
- Une erreur rouge : pas grave, c'est aussi le pipeline. Laisse Claude la corriger ; tu pourras couper au montage
  ou la garder (la boucle de vérification qui attrape une erreur, c'est un bon moment de démonstration).
- Tu peux tout refaire : la régénération est faite pour être lancée plusieurs fois.
