# Couleurs

## Couleur de dessin, favoris et couleurs d'édition

La couleur de dessin active est celle avec laquelle `Point`, les formes et `Remplir` peignent en
mode une couleur. Elle est affichée dans la case au bout des pastilles favorites de la barre
d'outils, dont l'infobulle indique sa valeur. Elle se règle par un clic sur un favori, une couleur
de palette, une couleur d'édition ou avec l'outil `Pipette`, ou en déposant une couleur sur la
case. Faites glisser la case sur une couleur de palette, un favori ou une couleur d'édition pour
lui donner la couleur de dessin ; double-cliquez dessus pour voir et modifier la couleur de dessin
dans le sélecteur de couleur.

- **Favoris** : quatre pastilles de la barre d'outils (rouge `0xf800`, vert `0x07e0`, bleu
  `0x001f`, noir `0x0000`). Un clic en fait la couleur de dessin ; faites glisser une couleur de
  palette dessus, double-cliquez dessus ou utilisez son menu contextuel `Modifier la couleur...`
  pour la changer. Les favoris ne sont pas enregistrés dans le projet.
- **Couleurs d'édition** : la rangée sous la barre d'outils affiche les couleurs d'édition du
  projet, les 16 couleurs que conserve le `.cRP` (`acEditColorsS` de l'éditeur Win32). Un projet à
  4 couleurs affiche 4 pastilles, un projet à 16 couleurs 16 : une par nuance des frames
  originales. Sous chaque pastille, une bande dans la couleur propre de la nuance (la rampe ambre
  de la frame originale) indique quelle nuance la couleur d'édition représente en mode de
  remplacement par jeu de couleurs.
  - Cliquez sur une pastille pour la sélectionner : sa couleur d'édition devient la couleur de
    dessin, et reste la couleur de dessin quand la couleur d'édition change (annulation, jeu de
    couleurs chargé, `Dyn > Édition`). Choisir une autre couleur de dessin (favori, palette,
    `Pipette`) ne laisse aucune pastille sélectionnée.
  - Double-cliquez sur une pastille, ou utilisez son menu contextuel `Modifier la couleur...`, pour
    modifier la couleur d'édition dans le sélecteur de couleur. Faites glisser une couleur de
    palette sur une pastille pour la définir. Faites glisser une pastille sur une autre pour
    échanger les deux couleurs d'édition, en une étape d'annulation. Avec `Shift` maintenu au
    moment de l'appui, le glisser crée plutôt un dégradé, comme dans l'éditeur Win32 : les
    couleurs d'édition entre les deux passent progressivement de la couleur glissée à celle sur
    laquelle elle est déposée, qui gardent toutes deux leurs couleurs ; une étape d'annulation.
    Pendant qu'un tel glisser survole une couleur, les couleurs intermédiaires montrent déjà le
    dégradé, les deux extrémités sont marquées d'un contour en tirets et la pastille glissée
    s'estompe ; un glisser d'échange ne montre rien de tout cela. Il en va de même pour la
    palette, les couleurs dynamiques et les rotations de couleurs. Une pastille glissée ailleurs
    (un favori, une couleur dynamique) donne sa couleur comme le fait une couleur de palette.
  - L'infobulle indique la couleur, la nuance qu'elle remplace et sa touche.
- Les couleurs d'édition sont des données du projet : elles sont enregistrées dans le fichier de
  projet, et chaque modification peut être annulée (voir "Annuler et rétablir").

## Modes de couleur de dessin

Les deux boutons au début de la rangée choisissent comment `Point`, les formes, `Remplir` et les
modifications sur plusieurs frames colorent la frame (`IDC_1COLMODE` / `IDC_4COLMODE` de
l'éditeur Win32) :

- `1 couleur` : chaque pixel peint prend la couleur de dessin.
- `Remplacer (jeu)` (remplacement par jeu de couleurs, le "4 color mode" de Win32) : chaque pixel
  peint prend la couleur d'édition de **sa propre nuance originale** : un pixel dont le pixel de
  la frame originale a la nuance 2 prend la couleur d'édition 2. Dans un projet à 16 couleurs, les
  nuances 0 à 15 prennent les couleurs d'édition 0 à 15.
  - Sur plusieurs frames sélectionnées, chaque frame utilise sa propre frame originale, de sorte
    que le même trait peut donner à chaque frame des couleurs différentes. (L'outil `Point` de
    l'éditeur Win32 prend les nuances de la frame courante pour toutes les frames sélectionnées,
    ses formes et remplissages celles de chaque frame ; ici, tous les outils prennent celles de
    chaque frame.)
  - Sur le plan HD d'un projet ordinaire, un pixel HD prend la nuance du pixel original qu'il
    montre (celui situé à la moitié de ses coordonnées). Sur le plan 256x64 d'un projet avec des
    originales en 256x64 et sur le plan 192x64 d'un projet avec des originales en 192x64, le plan
    correspond à la frame originale pixel pour pixel.
  - `Remplir` remplit la même zone qu'en mode `1 couleur` : les pixels de la frame courante reliés
    au pixel cliqué qui ont sa couleur (le remplissage de Win32 ne dépend pas non plus du mode).
    Chaque frame sélectionnée reçoit ensuite dans cette zone les couleurs d'édition de ses
    propres nuances. Contrairement à `1 couleur`, un remplissage sur une zone qui a déjà la
    couleur de dessin s'exécute quand même.
  - Pendant l'édition d'un arrière-plan (`Éditer le fond`), l'arrière-plan prend les couleurs
    d'édition des nuances de la frame courante (un arrière-plan n'a pas de frame originale
    propre).
  - L'outil `Dégr.` et `Dégr. sél.` peignent toujours des dégradés de palette ; le troisième mode
    de l'éditeur Win32 (dégradé) correspond ici à cet outil. Le canevas du sprite peint toujours
    avec la couleur de dessin, comme dans l'éditeur Win32. L'aperçu pendant le glisser montre la
    forme dans la couleur de dessin.
  - `Shift` n'efface pas les pixels de la frame, quel que soit le mode.

Le mode est stocké dans le fichier de projet, comme l'éditeur Win32 le stocke dans le `.cRP`
(`DrawColMode`) : un projet enregistré en mode de remplacement par jeu de couleurs s'ouvre dans ce
mode. Une valeur stockée `2` (le mode dégradé de Win32) s'ouvre en mode `1 couleur`
comme le fait le chargeur de Win32, et est conservée dans le fichier jusqu'à ce que le mode soit
changé. Changer de mode n'est pas une modification : ce n'est pas annulable et cela ne marque pas
le projet comme modifié ; le prochain enregistrement l'écrit.

## Touches des couleurs d'édition

Tant que le canevas de la frame a le focus clavier (cliquez dessus), des touches sélectionnent un
emplacement de couleur d'édition. Les touches sont choisies selon leur place sur le clavier, comme
dans l'éditeur Win32 :

| Emplacements | QWERTY | AZERTY (noms Win32) |
|---|---|---|
| 0-3 | `1` `2` `3` `4` | `1` `2` `3` `4` |
| 4-7 | `Q` `W` `E` `R` | `A` `Z` `E` `R` |
| 8-11 | `A` `S` `D` `F` | `Q` `S` `D` `F` |
| 12-15 | `Z` `X` `C` `V` | `W` `X` `C` `V` |

Les lettres ne fonctionnent que dans les projets à 16 couleurs, et pas avec `Shift` ; aucune
touche ne fonctionne avec `Ctrl`, `Alt` ou `Cmd`. Aucune d'elles n'est un raccourci ailleurs dans
l'éditeur. La place d'une touche est lue à partir du code de touche natif là où la plateforme en
fournit un (la touche virtuelle macOS, le scan code Windows, le code de touche X11/Wayland) ;
ailleurs, la touche est prise d'après sa lettre sur une disposition QWERTY. Les touches ne sont
pas encore configurables.

## Jeux de couleurs

La section `Jeux de couleurs` de l'Inspecteur liste les 64 jeux de couleurs du `.cRP` (la boîte de
dialogue des jeux de couleurs de Win32) : le numéro, le nom et les couleurs de chaque jeu actif,
`(inactif)` pour les autres.

- `Enregistrer` (`Set` de Win32) : le jeu sélectionné prend les couleurs d'édition et devient
  actif. Seules autant de couleurs que le projet en a sont stockées (4 ou 16) ; les autres entrées
  du jeu restent telles qu'elles étaient.
- `Charger`, ou un double-clic sur un jeu actif (Win32 : un clic) : les couleurs d'édition
  prennent les couleurs du jeu, là encore seulement autant que le projet en a.
- Le champ de nom (`Nom du jeu`) renomme le jeu actif sélectionné quand on le quitte ou qu'on
  appuie sur `Enter` (63 caractères au plus). Les jeux inactifs ne peuvent pas être renommés, comme
  dans la boîte de dialogue de Win32.
- `Désactiver` rend le jeu inactif et conserve ses couleurs et son nom ; `Enregistrer` le réactive.
  L'éditeur Win32 n'offre aucun moyen de désactiver un jeu.
- Toutes ces actions sont annulables. Les jeux, les noms et les indicateurs d'activité sont
  enregistrés dans le fichier de projet.
- Le `.cRP` stocke aussi le premier jeu qu'affichait la boîte de dialogue de Win32 : la liste
  défile jusqu'à lui à l'ouverture d'un projet, et faire défiler la liste à la main le met à jour
  (ce qui ne compte pas comme une modification, comme le mode de couleur de dessin). Le jeu
  courant que nomme le fichier est sélectionné à l'ouverture d'un projet ; l'éditeur Win32 ne
  change jamais cette valeur, et celui-ci non plus.

## Sélecteur de couleur

Partout où une couleur est choisie (couleurs d'édition, favoris, couleurs de palette, couleurs
dynamiques, couleur d'ombre dynamique, couleurs de rotation de couleurs), le sélecteur de couleur
de l'éditeur s'ouvre, à l'endroit et à la taille où il a été laissé. Il possède les champs du
sélecteur de Win32, tous synchronisés entre eux :

- un carré teinte/saturation et une barre de valeur,
- `RGB888` en six chiffres hexadécimaux,
- `R8 G8 B8` (0-255),
- `RGB565` en un nombre décimal (0-65535),
- `R5 G6 B5` (0-31, 0-63, 0-31), chacun ne changeant que sa propre composante,
- `T S V` : teinte en degrés, saturation et valeur en pour cent, avec une décimale,
- les 8 dernières couleurs choisies (la plus récente en premier ; un clic en prend une),
  conservées dans les réglages de l'application et partagées par tous les projets,
- `Palette` : une palette du projet et ses 64 couleurs en dessous ; un clic en prend une. Elle
  commence avec la palette sélectionnée dans la section `Palette` ; une autre peut être choisie,
- `Avant` et `Maintenant`.

Un double-clic sur l'une des dernières couleurs ou sur une couleur de palette la prend et ferme le
sélecteur, comme le fait `OK`.

Le résultat est la couleur RGB565 des champs. Une couleur affichée puis saisie à nouveau dans
n'importe quel champ redonne la même valeur RGB565 ; cela vaut pour les 65536 couleurs RGB565
(avec des nombres entiers pour T, S et V, comme les affiche le sélecteur de Win32, environ 10 000
couleurs reviendraient différentes).

## Couleurs d'édition et jeux dynamiques

`Édition > Dyn` (`IDC_COLTODYNA` de Win32) copie les couleurs d'édition dans le jeu dynamique
courant (`Jeu dyn.` dans la section `Jeux dynamiques`) de chaque frame sélectionnée qui a des
données dynamiques ; `Dyn > Édition` (`IDC_DYNATOCOL`) copie le jeu dynamique de la frame courante
dans les couleurs d'édition. Les deux utilisent le plan sur lequel les données dynamiques sont
éditées (voir "Masques dynamiques") et autant de couleurs que le projet en a. `Édition > Dyn` est
une seule étape annulable, sa part de chaque frame se trouvant dans l'historique des couleurs
dynamiques de cette frame ; `Dyn > Édition` est une étape de l'historique des couleurs d'édition.
