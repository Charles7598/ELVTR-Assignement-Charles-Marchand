# W2-GP-36 — Reap et Raise, première version complète

Objectif : dans le graybox, tu tues des Guards, tu **Reap** leurs cadavres pour du Spirit ou de la vie,
et tu **Raise** les cadavres en soldats qui se battent pour toi. Tout en une première version jouable,
sur toutes les couches (code + tests, HUD, effets, animation, son placeholder, niveau), avec un seul
candidat par élément. Le polish (3 candidats, effets finaux) vient après.

## Ce que dit déjà le canon (rien à redécider)
- **Spirit** : max 100 au niveau 1 (+20 par niveau). Ne remonte jamais tout seul. +50 en entrant dans
  une section, +5 par Reap. Seul Raise coûte du Spirit.
- **Coût du Raise** : Shadow 50, Asset 75, Ace 110, General 150 (±10 par grade S/B : pas encore de
  grades, donc ignoré en v1). Relever un de tes soldats morts coûte 60 % de son prix.
- **Reap** : vise un cadavre, GCD propre de 0,5 s. Après la touche, tu choisis avec la souris :
  - clic gauche : instantané, +5 Spirit (petite explosion de Spirit, aspirée vers toi) ;
  - clic droit : cast de 2 s, immobile, recul aux coups : +20 % de tes PV max (la morsure mange le
    cadavre, qui saigne puis explose doucement).
  - Dans les deux cas : buff de base de 10 s, chaque soldat soigne 1 % de ses PV par seconde.
    Le cadavre est consommé.
- **Raise** : visé, temps de cast, il faut être proche. Le mob monte lentement dans une fumée qui
  tourbillonne, lévite 2 s pendant que son matériau passe à la palette d'invocation et que l'aura
  apparaît, puis retombe et devient fonctionnel. Motif de violoncelle au son.
- **Armée** : 10 places. Pas d'ordres : les soldats attaquent le premier ennemi qu'ils voient
  (les groupes de commande Attaque / Protège / Bouge viendront plus tard).
- Un soldat mort redevient un cadavre, relevable pour 60 % de son prix.

## Ce que je construis
1. **Module générique `Army`** (plugin GameSystems) : la liste des soldats, la limite de 10, l'ajout,
   le retrait. Testé seul.
2. **Spirit** : une deuxième réserve à côté des Souls, sa barre au HUD, +50 au début du graybox.
3. **Visée des cadavres** : le viseur accroche le cadavre le plus proche du rayon (même aide à la visée
   que pour les ennemis vivants). Le cadavre visé est mis en évidence (son aura plus forte).
4. **Reap** : sort sur la barre, le choix clic gauche / clic droit, les deux effets, le buff de 10 s.
5. **Raise** : sort sur la barre, coût selon le rang, refus clair si pas assez de Spirit ou trop loin,
   la séquence de lévitation, puis le Guard change de camp.
6. **Soldat** : même Guard (mêmes PV, mêmes dégâts), palette froide + aura de son rang, IA de soldat
   (voir W2-AI-01). Les ennemis peuvent le frapper ; il peut mourir et être relevé.
7. **Tests** pour chaque règle chiffrée (coût par rang, 60 %, +5, +20 %, buff 1 %/s pendant 10 s, limite
   de 10, cadavre consommé, refus sans Spirit...).
8. **Son** : placeholders (pas encore de violoncelle) ; lignes ajoutées au tracker des sons.

## Ce qu'il me faut de toi
- W2-AI-01 : comment les soldats se comportent en v1.
- W2-GP-37 : la portée et le temps de cast du Raise, et la portée du Reap.
- W2-GP-38 : General à 150 alors que le Spirit max est de 100 au niveau 1.

Estimation : gros morceau (un module, deux sorts, une IA, des effets). Je le livre en une fois,
jouable, avec un point d'étape si un choix imprévu se présente.
