# Projets avec des frames originales en 256x64

La plupart des projets sont faits à partir de frames de ROM en 128x32. Un projet de révision 20
peut à la place être fait à partir de frames de ROM en 256x64 (indicateur d'en-tête cROM
"256x64 original"). La ligne d'état de la frame d'un tel projet indique
`Frame <n> | 256x64 | ...`.

L'éditeur n'appelle rien "HD" ou "SD" dans un tel projet : il y a un seul plan, `256x64`. Cette
section parle tout de même de "plan HD" et de "données HD" là où elle décrit les données
enregistrées, car c'est ainsi que le format de fichier et libserum appellent le plan 256x64.

La règle, qui est celle de libserum : tout se passe sur la frame de ROM à sa propre résolution.
Les sprites sont détectés sur l'original 256x64, l'image est rendue en 256x64, rien n'est réduit,
et un plan plus petit que la frame de ROM n'existe pas. Un tel projet a donc exactement un plan
rendu, le plan 256x64 que le format de fichier appelle "HD" ou "extra". Il correspond à la frame
de ROM pixel pour pixel : le pixel (x, y) du plan appartient au pixel (x, y) de l'original.

| Original | Plan SD | Plan HD |
| --- | --- | --- |
| 128x32 (projet ordinaire) | le pixel (x, y) est l'original (x, y) | le pixel (x, y) est l'original (x/2, y/2) |
| 256x64 | n'existe pas | le pixel (x, y) est l'original (x, y) |

## Ce qui est édité

Tout ce qu'utilise le runtime, entièrement sur la grille 256x64 :

- les frames originales et les masques de comparaison (l'identification des frames calcule le
  hash de l'original 256x64 entier avec le masque de comparaison 256x64),
- par frame : la frame colorisée HD, le masque dynamique HD, les couleurs et ombres dynamiques,
  les rotations de couleurs HD, le masque d'arrière-plan HD, le déclencheur, la durée, les
  réglages de masque et de forme,
- les images d'arrière-plan HD,
- les sprites : l'original du sprite (ce qui est détecté), les zones de détection, le mode forme,
  le masque de sprite HD (ce qui est dessiné) et les couleurs de sprite HD,
- par frame : les emplacements de sprite et leurs limites.

Le canevas, les vignettes, la liste des frames, la lecture, l'export PNG, l'import d'image,
`Frame -> fond`, `Fond -> frame`, l'édition des arrière-plans, les modes de masque `Dynamique` et
`Arrière-plan` ainsi que les pages de rotation et de zones dynamiques fonctionnent tous sur ce
plan.

## Ce qui est ignoré

Le format de fichier a toujours de la place pour des données "SD" 128x32, et l'éditeur Win32 les
remplit : une frame colorisée SD, un masque dynamique SD, des couleurs et ombres, des rotations SD
et un masque d'arrière-plan SD par frame, des images d'arrière-plan SD, des couleurs de sprite SD
et des données dynamiques de sprite SD. libserum les charge et ne les lit jamais. L'éditeur fait
de même :

- Elles sont chargées et réécrites sans modification, avec leurs tailles habituelles, et ne sont
  jamais affichées ni éditées. La disposition du fichier ne change pas.
- Rien n'en est dérivé : pas d'agrandissement des données SD en HD, pas de repli sur SD pour un
  élément HD manquant.
- Là où l'éditeur crée lui-même une image de sprite (`Capturer`), il remet les données SD
  inutilisées de ce sprite à un contenu neutre : couleurs de sprite SD toutes à 0, masque
  dynamique de sprite SD tout à 255 ("non dynamique"), couleurs dynamiques de sprite SD toutes à
  0. `Créer HD` laisse telles quelles les données SD de la frame, de l'arrière-plan ou du sprite.
- Dans le `.cROMc` et un `.cRZ` exporté, une frame compte comme colorisée ("active") si sa frame
  HD diffère des couleurs originales brutes ou si elle a un contenu dynamique HD. La frame SD ne
  compte pas.

## Pas de mode SD

Les boutons `SD` et `HD` de la barre d'outils sont masqués : il n'y a rien à basculer. Chaque
endroit où un projet ordinaire se rabat sur SD quand des données HD manquent signale à la place
les données 256x64 manquantes dans la barre d'état et ne fait rien (export PNG d'une frame ou d'un
arrière-plan, `Frame -> fond`, `Fond -> frame`, `Éditer le fond`, `Capturer` d'un sprite). Les
messages désignent les données par leur taille, par exemple
`Frame 4 has no 256x64 frame: there is no picture to export`.

## Les données 256x64 sont requises partout

libserum ne rend une frame d'un tel projet que si la frame a des données HD, que son arrière-plan
attribué (s'il y en a un) a des données HD et que chaque sprite qui lui est attribué a des données
HD. Sinon, il identifie quand même la frame et signale son déclencheur, mais ne produit aucune
image : l'affichage garde ce qu'il montrait auparavant. Il n'y a rien sur quoi il pourrait se
rabattre.

Par conséquent :

- Il n'y a pas de bouton `Retirer`, ni pour une frame, ni pour un sprite, ni pour un
  arrière-plan : les boutons `Retirer HD` et `Retirer le sprite HD` du projet ordinaire sont
  masqués.
- Un projet dans lequel ces données manquent s'ouvre quand même. Chaque frame concernée est
  signalée :
  - un badge rouge `pas d'image` sur sa vignette,
  - des lignes `pas d'image`, `Fond : pas d'image` et `Spr : pas d'image` dans l'élément de la
    liste des frames, avec la raison complète (quel arrière-plan, quels sprites) comme info-bulle
    de l'élément, par exemple
    `Pas de rendu au runtime : l'arrière-plan 1 n'a pas d'image 256x64; sprite 1 sans image 256x64`,
  - `| pas de rendu` à la fin de la ligne d'état de la frame, avec la raison comme info-bulle,
  - la ligne d'état du projet les compte : `..., 3 sans rendu au runtime`,
  - le filtre `Pas de rendu` de la liste des frames n'affiche que ces frames,
  - la page des sprites liste un sprite attribué sans ses données 256x64 comme
    `pas d'image : frame sans rendu`, et les listes des sprites et des arrière-plans, le
    sélecteur d'arrière-plan et les lignes `Sélection :` marquent ces enregistrements comme
    `(pas d'image)`.
- Une frame sans sa frame 256x64 est dessinée comme un plan noir avec la note
  `Pas de frame 256x64 : le runtime n'affiche rien pour cette frame. Utiliser Créer la frame
  256x64.`,
  et on ne peut pas peindre dessus. Sa zone originale/de référence, son masque de comparaison et
  ses réglages restent modifiables.
- Attribuer à une frame un arrière-plan ou un sprite sans données 256x64 est permis et signale la
  frame de la même façon ; `Attribuer` le dit dans la barre d'état.

Réparer :

- `Créer la frame 256x64` dans la section `Frame` (le `Créer HD` du projet ordinaire) est activé
  pour une frame à laquelle il manque quelque chose. Pour une frame sans sa frame 256x64, il crée
  cette frame à partir de l'original 256x64, chaque pixel dans la couleur brute de l'indice de
  couleur de son original : la même image qu'a une frame non colorisée. Il n'agrandit rien ; le
  masque dynamique de la frame, les couleurs dynamiques, le masque d'arrière-plan et les
  rotations restent tels qu'ils sont enregistrés.
- `Créer la frame 256x64` est aussi activé quand seul l'arrière-plan attribué n'a pas son image
  256x64. Il demande alors d'abord, en nommant les arrière-plans : `Donner une image noire` donne
  à chacun une image 256x64 noire, que chaque frame qui l'affiche montre jusqu'à ce que
  l'arrière-plan reçoive une image ; `Frames seulement` (proposé quand des frames n'ont pas non
  plus leur frame 256x64) ne crée que celles-ci ; `Annuler` ne crée rien. Une image d'arrière-plan
  existante n'est jamais remplacée. `Créer l'arrière-plan 256x64` dans la section `Arrière-plan`
  donne aussi à l'arrière-plan sélectionné une image 256x64 noire, et son `Importer une image` lui
  donne une image.
- `Créer le sprite 256x64` dans la section `Sprite` crée le sprite 256x64 du sprite sélectionné à
  partir de l'original du sprite : son masque prend la forme de l'original du sprite, ses
  couleurs sont les couleurs brutes de ses indices de couleur.
- Les trois peuvent être annulés.
- Un bouton est désactivé quand il n'y a rien à créer.

Un sprite ajouté avec `Nouveau` a ses données 256x64 dès le départ (vides), et un arrière-plan
ajouté avec `Nouveau` prend l'image 256x64 de la frame courante, si bien qu'aucun des deux ne
rend une frame "sans rendu". `Nouveau` dans la section `Arrière-plans` nécessite une frame
courante qui a sa frame 256x64. Voir "Ajouter et supprimer des enregistrements".

## Sprites

Les coordonnées des sprites sont des pixels de l'original 256x64. Cela vaut pour l'original du
sprite, les zones de détection, les dwords de détection et pour les limites
`X min`/`Y min`/`X max`/`Y max` de l'emplacement de sprite d'une frame, qui vont ici de 0..255 et
0..63.

- Un sprite est recherché sur l'original 256x64, à chaque position à l'intérieur des limites de
  l'emplacement, lignes et colonnes impaires comprises.
- Un sprite trouvé est dessiné un pour un là où il a été trouvé : le pixel (i, j) du sprite HD
  arrive sur le pixel (x trouvé + i, y trouvé + j) du plan. Le masque de sprite HD indique quels
  pixels sont dessinés, les couleurs de sprite HD avec quoi. Les deux correspondent à l'original
  du sprite pixel pour pixel, tout comme l'éditeur de sprites : le sprite colorisé en haut est
  aussi grand que le sprite original en dessous. (Dans un projet ordinaire, le sprite HD fait le
  double de la taille de son original.)
- `Voir limites` dessine les limites telles quelles sur l'original.
- `Sél. capture` marque des pixels isolés de l'original 256x64.
- `Capturer` prend les pixels marqués, ou les limites de l'emplacement, de l'original 256x64
  comme original du sprite, les couleurs HD des mêmes pixels du plan comme couleurs de sprite HD,
  et règle le masque de sprite HD sur la forme capturée. Le sprite a ensuite des données HD.
  `Capturer` nécessite une frame avec des données HD.

## Sur un afficheur 128x32

Il n'existe pas de version 128x32 d'une telle colorisation. Un hôte qui demande à libserum une
sortie de 32 lignes seulement n'obtient pas d'image (les frames sont quand même identifiées et
les déclencheurs signalés) ; un hôte qui demande une sortie de 32 lignes "avec repli", une sortie
de 64 lignes ou les deux obtient l'image 256x64. Savoir si et comment elle est affichée sur un
panneau 128x32 relève de l'hôte, pas de la colorisation.

## Ce que les autres parties de l'éditeur font différemment

- La zone originale/de référence montre tous les pixels originaux 256x64, avec la même taille à
  l'écran que pour un original 128x32. Un pixel original est exactement aussi grand qu'un pixel du
  plan au-dessus de lui.
- La superposition du masque de comparaison et tous les outils du masque de comparaison
  travaillent sur les pixels 256x64 de cette zone.

## État

Vérifié uniquement avec des projets construits (les tests automatisés et `tools/ui_dump`) ; aucun
projet réel avec des frames originales en 256x64 n'était disponible. Le modèle suit libserum
(branche `native_hd`, "The ROM frame, and `is256x64` projects" dans son `AGENTS.md`), qui fait
référence. La façon dont l'éditeur Win32 traite ces projets n'est pas une référence : il traite
les données 128x32 comme un plan actif, ce que le runtime ne fait pas.

Là où l'image de l'éditeur peut encore différer de celle de libserum pour ces projets :

- Une frame avec des données HD dont l'arrière-plan ou le sprite n'a pas de données HD est quand
  même dessinée, sans cet arrière-plan ou ce sprite, afin de pouvoir être éditée. Le runtime ne
  dessine rien pour elle. La frame est signalée comme décrit ci-dessus.
- La vue Runtime montre l'image propre de libserum pour une telle frame, c'est-à-dire son message
  indiquant qu'il n'y en a pas, voir "Vue Runtime".
