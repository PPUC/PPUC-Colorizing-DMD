# Projets avec des frames originales en 192x64

Certaines ROM fournissent des frames en 192x64. L'éditeur Win32 enregistre un tel projet avec la
frame ROM en 192x64 comme plan original et un plan de moitié, en 96x32, comme plan supplémentaire.
La ligne d'état de la frame d'un tel projet indique `Frame <n> | 192x64 | ...`.

La même règle que pour les projets en 256x64 s'applique : tout se passe sur la frame ROM, dans sa
propre résolution, et un plan plus petit que la frame ROM n'est pas un plan à éditer. Le projet a
donc un seul plan dans l'éditeur, celui en 192x64. C'est la grille propre de la frame ROM : le
pixel (x, y) du plan appartient au pixel (x, y) de l'original. L'éditeur l'appelle `192x64`, jamais
SD ou HD.

## Ce qui est édité

Tout ce qui se trouve sur le plan 192x64, avec les coordonnées 0..191 et 0..63 :

- les frames originales et les masques de comparaison (l'identification d'une frame calcule le
  hash de tout l'original en 192x64 avec le masque de comparaison en 192x64),
- par frame : la frame colorisée, le masque dynamique, les couleurs et ombres dynamiques, les
  rotations de couleurs, le masque d'arrière-plan, le déclencheur, la durée, les réglages de masque
  et de forme,
- les images d'arrière-plan,
- les sprites : l'original du sprite, les couleurs du sprite, les zones de détection ; par frame les
  emplacements de sprites et leurs limites `X min`/`Y min`/`X max`/`Y max`, qui vont de 0..191 et
  0..63.

Le canevas, les miniatures, la liste des frames, la lecture, l'export PNG, l'import d'image (l'image
est mise à l'échelle en 192x64), `Frame -> fond`, `Fond -> frame`, l'édition des arrière-plans, les
modes `Masque`, `Dynamique` et `Arrière-plan`, `Sél. capture`, `Capturer` et `Voir limites`
fonctionnent tous sur ce plan. Un sprite est recherché sur l'original en 192x64 et dessiné pixel
pour pixel là où il a été trouvé. L'éditeur de sprites montre la même cellule de sprite en 256x64
que dans tout projet.

Sur le canevas, un pixel en 192x64 est aussi grand qu'un pixel d'une frame HD ou d'un original en
256x64 ; la frame est en 3:1 au lieu de 4:1, et les miniatures gardent cette forme.

Dans le `.cROMc` et dans un `.cRZ` exporté, une frame compte comme colorisée ("active") si sa frame
en 192x64 diffère des simples couleurs de l'original ou si elle a un contenu dynamique sur le plan
192x64, ou si elle dure 15 ms ou plus.

## Les données en 96x32 sont abandonnées

Le fichier a de la place pour un jeu complet de données en 96x32 : une frame colorisée, un masque
dynamique, des couleurs et ombres dynamiques, des rotations et un masque d'arrière-plan par frame,
des images d'arrière-plan, des masques de sprite, des couleurs de sprite et des données dynamiques
de sprite, ainsi que les indicateurs qui disent quelles frames, quels arrière-plans et quels sprites
ont de telles données.

L'éditeur abandonne tout cela à l'ouverture du projet et ne garde aucune donnée en 96x32. À
l'enregistrement, les blocs du plan supplémentaire sont écrits comme "pas de données
supplémentaires", dans les mêmes tailles qu'avant, de sorte que la disposition du fichier et
l'en-tête (192x64 avec 96x32) ne changent pas et que rien n'est complété ni converti :

| Données du plan supplémentaire | Écrites comme |
| --- | --- |
| indicateur "a des données supplémentaires" de chaque frame, arrière-plan et sprite | 0 |
| frames colorisées, images d'arrière-plan | 0 |
| masques dynamiques | 255 (non dynamique) |
| couleurs dynamiques, directions et couleurs des ombres dynamiques | 0 |
| rotations de couleurs | 0 (pas de rotation) |
| masques d'arrière-plan | 1 |
| masques de sprite | 255 (ne fait pas partie du sprite) |
| couleurs de sprite | 0 |
| masques dynamiques de sprite | 255 (non dynamique) |
| couleurs dynamiques de sprite | 0 |

Ce sont les valeurs que l'éditeur Win32 donne à une nouvelle frame, un nouvel arrière-plan ou un
nouveau sprite qui n'a pas de résolution supplémentaire.

Ce que cela signifie :

- Un projet qui n'a jamais eu d'images en 96x32 ne perd rien de visible. Un `.cRZ` exporté pour des
  éditeurs plus anciens peut tout de même différer des fichiers à partir desquels il a été ouvert,
  car l'éditeur Win32 laisse d'autres valeurs dans les blocs inutilisés (par exemple des couleurs
  dynamiques qu'il a copiées sur les deux plans, ou des masques d'arrière-plan à 0 dans un projet
  converti depuis un ancien format de fichier).
- Un projet qui utilisait des images en 96x32 (frames, arrière-plans ou sprites marqués comme ayant
  des données supplémentaires) ne les a pas dans son fichier de projet. Les fichiers à partir
  desquels il a été ouvert les gardent. Avant le premier enregistrement (aussi `Enregistrer sous`),
  l'éditeur indique combien de frames, d'arrière-plans et de sprites ont des images en 96x32 et
  n'enregistre qu'après `Enregistrer sans elles` ; `Annuler` n'écrit rien. Une fois le projet
  enregistré, il ne redemande pas.
- Tout ce qui se trouve sur le plan 192x64 est conservé tel qu'il a été chargé ou édité.

Un nouveau sprite ou un nouvel arrière-plan (`Nouveau` dans les sections `Sprites` et
`Arrière-plans`) n'a que des données en 192x64 et est écrit avec "pas de données supplémentaires"
comme tout autre enregistrement.

## Ce qui n'existe pas

- Pas de boutons `SD` et `HD` dans la barre d'outils.
- Pas de bouton `Créer HD`, `Retirer HD`, `Créer le sprite HD` ou `Retirer le sprite HD`, et donc
  pas de dialogue `Créer HD`.
- Pas d'indicateur, de badge, d'entrée de filtre ou de compteur `HD`, et pas de suffixe `(HD)` dans
  les listes des sprites et des arrière-plans.
- Les textes d'état et les noms de fichiers proposés disent `192x64` là où ils disent `SD` ou `HD`
  dans les projets ordinaires.

## État

Vérifié avec un projet réel enregistré par l'éditeur Win32 3.17.3 (`frankst1` : 11199 frames, pas
de sprites, pas d'arrière-plans, aucune image en 96x32 utilisée), et avec des projets construits
dans les tests automatisés et `tools/ui_dump` qui ont aussi des sprites, des arrière-plans et des
données en 96x32 utilisées. `frankst1` se charge, s'affiche et s'enregistre ; un export pour des
éditeurs plus anciens change deux blocs de son plan supplémentaire, les couleurs dynamiques (le
fichier y a des valeurs) et les masques d'arrière-plan (le fichier a 0, l'éditeur écrit 1), et rien
d'autre.

Rien n'est complété ni converti vers une autre géométrie.

L'image que l'éditeur donne du plan 192x64 est la même que celle de libserum, voir "Rendu de
l'aperçu" ; la vue Runtime montre celle de libserum elle-même.
