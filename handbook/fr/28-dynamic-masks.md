# Masques dynamiques

Le bouton bascule `Dynamique` de la barre d'outils affiche les zones dynamiques de la frame courante
: en contour sur l'image colorisée, y compris là où deux zones de jeux différents se touchent, et
pleines sur l'original, comme l'est un masque de comparaison. Le jeu sélectionné (celui que
`Jeu dyn.` peint et modifie) est en jaune, les autres en cyan, tous deux sur un bord sombre pour
qu'ils ressortent sur n'importe quelle image. Chaque zone d'un jeu (ses pixels qui se touchent, y
compris seulement par un coin, de sorte qu'un trait diagonal forme une seule zone) porte le numéro
du jeu en haut à gauche dès qu'un pixel DMD fait au moins 5 pixels d'écran de large (zoomez pour
cela) ; la souris au-dessus d'une zone indique son jeu et son nombre de pixels. Les pixels restent
visibles dans les couleurs que le runtime leur donne : chacun dans la couleur de son jeu pour sa
nuance originale (le canevas les montre toujours ainsi), sans passer à la vue Runtime.

Avec `Dynamique` activé, les zones se peignent sur l'une ou l'autre image : les outils point, ligne,
rectangle, cercle et ellipse, le remplissage et la pipette fonctionnent sur l'original comme sur la
frame colorisée, dans le jeu sélectionné (avec `Shift` ils effacent), comme on peint les masques de
comparaison sur l'original. Les deux images montrent les mêmes pixels du plan sur lequel se trouvent
les zones.

Le bouton droit peint aussi les zones, dans tous les modes et avec les mêmes outils, sur l'image
colorisée (et sur l'original tant que les zones y sont affichées), `Shift` effaçant, comme dans
l'éditeur Win32. Il peint avec les outils point, ligne, rectangle, cercle et ellipse et le
remplissage ; avec la pipette, il prend le jeu sous le curseur. `Sél.` et le dégradé ne peignent pas
de zones. `Alt` avec un clic droit du remplissage (Win32) met chaque pixel de la couleur du pixel
cliqué dans le jeu sélectionné, sur chaque frame sélectionnée, où que soient les pixels ; il refuse
un pixel dynamique, car il travaille sur le contenu statique. Un clic droit pendant que les zones
sont masquées les affiche (`Dynamique` s'active) et ne peint encore rien. L'éditeur de sprites peint
aussi les zones d'un sprite avec le bouton droit (voir "Sprites"). Le bouton droit ne peint pas de
zones de frame en mode HD, pendant l'édition d'un arrière-plan et en mode collage ; la barre d'état
indique pourquoi là où ce n'est pas évident.

Le fonctionnement du bouton gauche se règle dans `Réglages -> Apparence -> Zones dynamiques` :

- `Peint les zones dynamiques` (par défaut) : avec `Dynamique` activé, le bouton gauche peint les
  zones comme décrit ci-dessus. Les couleurs se peignent avec `Dynamique` désactivé. `Masque` et
  `Dynamique` s'excluent l'un l'autre.
- `Peint les couleurs (Dynamique affiche seulement les zones)` : la manière de l'éditeur Win32.
  `Dynamique` ne fait qu'afficher les zones ; le bouton gauche peint toujours les couleurs, et le
  bouton droit peint les zones. `Masque` peut être activé à côté de `Dynamique` : l'original affiche
  et peint le masque de comparaison, l'image colorisée affiche les zones et peint les couleurs avec
  le bouton gauche et les zones avec le bouton droit. `Annuler` reprend ce qui a été fait en
  dernier.

`Afficher et peindre les zones aussi sur la frame originale` (activé par défaut) dessine aussi les
zones sur l'original. Désactivé, elles ne sont affichées et peintes que sur l'image colorisée. Tant
que le masque de comparaison est affiché, l'original n'affiche que le masque.

La section `Jeux dynamiques` énumère les jeux que la frame utilise : pour chaque jeu, une image de
la frame avec les zones de ce jeu dans leurs couleurs et le reste assombri, son numéro et son nombre
de pixels. Un clic sélectionne le jeu, comme le fait `Jeu dyn.` ; la liste suit un jeu choisi là ou
pris sur le canevas. La dernière ligne, `Nouveau jeu (n)`, sélectionne le plus petit jeu que la
frame n'utilise pas encore, pour peindre une nouvelle zone. Chaque modification du masque dynamique,
chaque annulation et chaque rétablissement redessine aussi la vignette de la frame et son indicateur
`Dyn` dans la liste des frames.

**Les zones dynamiques appartiennent à un seul plan : celui qui a la taille de la frame originale.**
C'est le plan 128x32 (SD) dans un projet ordinaire, le plan 256x64 dans un projet avec des frames
originales en 256x64 et le plan 192x64 dans un projet avec des frames originales en 192x64. C'est le
plan dont le runtime les tire. Dans un projet ordinaire, libserum rend l'image de 64 lignes en
couches : la frame HD et l'arrière-plan HD tels quels, et le contenu dynamique en 128x32, avec le
masque dynamique SD et les couleurs dynamiques SD, agrandi et posé par-dessus. Il ne lit pas du tout
le masque dynamique HD ni les couleurs dynamiques HD (libserum, `Colorize_Framev2` : avec une
requête de 64 lignes, une colorisation 128x32 s'exécute toujours en "layer mode", où
`frameHasDynamicExtra` est forcé à false ; AGENTS.md de libserum, "Resolution scaling and the
two-layer renderer" : "HD dynamic masks are ignored outright").

Ainsi, dans un projet ordinaire :

- Les zones dynamiques sont affichées et peintes en mode SD. En mode HD, le bouton `Dynamique` est
  désactivé et son infobulle indique
  `Les zones dynamiques sont définies sur le plan 128x32 : passer en SD pour les voir et les
  peindre`.
  Passer en HD pendant que `Dynamique` est activé le désactive, avec un message dans la barre
  d'état. Les zones ne sont pas dessinées sur la frame HD : au double de la taille, elles
  ressembleraient à quelque chose qui peut y être peint, et l'image HD sur le canevas montre déjà ce
  qu'elles font.
- La section `Jeux dynamiques` fonctionne dans les deux modes et affiche et modifie toujours les
  couleurs dynamiques et les ombres du plan SD, qui sont celles qu'utilisent les deux images. En
  mode HD, une note en haut de la page l'indique. Une modification faite là en mode HD apparaît
  immédiatement dans l'image HD et s'annule depuis l'un ou l'autre mode.
- Le canevas d'édition et `Frame -> fond` en mode HD rendent le plan HD comme le fait libserum : les
  pixels dynamiques ont la couleur du jeu SD pour la nuance de l'original, chaque pixel SD doublé.
  libserum arrondit les bords de cet agrandissement (Scale2x) ; la vue Runtime avec
  `Plan runtime : 64 lignes` montre l'image exacte.
- Les masques, couleurs et ombres dynamiques HD qu'un projet contient (l'éditeur Win32 les écrit,
  sous la forme d'une copie des SD aux lignes doublées) sont retirés à l'ouverture du projet, et la
  barre d'état indique pour combien de frames ; le projet compte alors comme modifié. Rien ne les
  utilise : l'image HD tire ses zones, couleurs et ombres du plan SD, et libserum 2.99.5 et versions
  ultérieures les ignorent aussi. (libserum prenait autrefois une ombre HD pour un jeu sans
  direction d'ombre SD ; une telle ombre sur la seule image HD ne peut plus être créée.)
- La règle d'enregistrement qui écrit les pixels colorisés sous un masque dynamique comme 0 ne vaut
  que pour le plan SD, voir "Enregistrer".

### Jeux qui ne colorent que l'image SD

Les zones dynamiques servent à deux choses : le contenu que le jeu modifie (score, numéro de bille,
multiplicateur de bonus) et le pixel art statique coloré par un jeu, parce qu'un jeu est facile à
recolorer. Sur une frame dont l'image HD est une image ou une vidéo importée, la zone agrandie d'un
tel pixel art recouvre l'image importée. `Seulement dans l'image SD` sous l'ombre dans la section
`Jeux dynamiques` marque le jeu sélectionné à cet effet :

- Le jeu colore toujours l'image SD, ombre comprise.
- Dans l'image HD, ses zones montrent à la place la frame HD de la frame (ou l'arrière-plan HD, là
  où l'original est éteint sous le masque d'arrière-plan HD), et il n'y projette pas d'ombre. Les
  autres jeux de la frame restent dans l'image HD, de sorte qu'un score garde ses couleurs sur un
  clip importé.
- Cela s'applique à une frame qui a une frame HD et, si elle a un arrière-plan, un arrière-plan avec
  une image HD. Sur une frame sans elles, l'image HD est l'image SD agrandie, et le jeu est agrandi
  comme n'importe quel autre.
- Comme l'ombre, cela s'applique à toutes les frames sélectionnées qui ont des données dynamiques,
  en une seule étape annulable. Le canevas, la vue Runtime et le testeur de frames l'affichent.

Aides du menu `Édition`, sur chaque frame sélectionnée et sur le plan dynamique uniquement (en mode
HD d'un projet ordinaire, elles sont refusées avec un message), dans la sélection s'il y en a une
sur le plan et sinon sur toute la frame (l'éditeur Win32 prend toujours toute la frame) :

- `Retirer les zones dynamiques` (`Ctrl/Cmd+E`, `Alt+D`) : les pixels quittent leurs zones (masque
  `255`) et prennent la couleur simple de leur nuance originale, comme dans l'éditeur Win32.
- `Attribuer le jeu dynamique` (`Alt+A`) : les pixels rejoignent le `Jeu dyn.` de la page
  `Dynamique`.
- Copier et coller emportent le masque dynamique ainsi que les couleurs et l'ombre des jeux utilisés
  ; `Coller le masque dynamique seul` colle le masque seul ; la copie automatique et le remplissage
  défilant copient le masque avec les couleurs. Voir "Copier et coller" et "Copie automatique et
  remplissage défilant".

Règles :

- Le champ `Jeu dyn.` dans la rubrique `Dynamique` de l'Inspecteur choisit le jeu dynamique écrit
  par les outils de dessin.
- L'Inspecteur affiche des échantillons de couleurs dynamiques modifiables pour la frame active et
  le jeu dynamique sélectionné.
- Il y a un échantillon par couleur originale du projet : 4 dans un projet à 4 couleurs originales,
  16 dans un projet à 16 (un jeu a une couleur pour chaque nuance).
- Cliquez sur un échantillon de couleur dynamique pour choisir une couleur RGB565 de remplacement
  pour cet indice de couleur originale.
- Ou faites glisser une couleur de la section `Palette` sur un échantillon, comme sur une couleur
  d'édition : l'échantillon la prend, une modification annulable comme une couleur choisie.
- La couleur va à cet échantillon du `Jeu dyn.` sélectionné dans toutes les frames sélectionnées qui
  ont des données dynamiques, y compris là où leurs jeux diffèrent : seule cette couleur change, les
  autres couleurs du jeu de chaque frame restent telles quelles. La barre d'état indique dans
  combien de frames elle a changé.
- Faites glisser un échantillon sur un autre pour échanger les deux couleurs. Chaque frame
  sélectionnée avec des données dynamiques échange ses propres deux couleurs du jeu, une étape
  d'annulation par frame. Avec `Shift` maintenu au moment d'appuyer, le glisser crée un dégradé à la
  place (Win32) : les couleurs entre les deux se fondent de la couleur glissée à celle sur laquelle
  elle est déposée, dans chaque frame sélectionnée avec des données dynamiques entre ses propres
  deux couleurs.
- Le masque dynamique est rendu par-dessus la frame colorisée de son plan.
- `Masque` et `Dynamique` s'excluent l'un l'autre, sauf si le bouton gauche peint les couleurs (voir
  ci-dessus).
- Cliquez sur la frame colorisée pour mettre ce pixel du masque dynamique dans le `Jeu dyn.`
  sélectionné.
- Avec l'outil `Pipette`, cliquez sur la frame colorisée pour sélectionner le jeu dynamique
  enregistré sous le curseur.
- Ligne, rectangle, rectangle plein, cercle, cercle plein, ellipse, ellipse pleine et remplissage
  modifient le masque dynamique. Les formes peignent par-dessus toute zone qu'elles couvrent. Le
  remplissage ne déborde pas sur d'autres zones :
  - cliqué en dehors des zones, il prend les pixels reliés au pixel cliqué qui ont sa couleur (sur
    la frame originale : sa nuance) et ne sont dans aucune zone ;
  - cliqué dans une zone, il prend la surface de cette zone : les pixels de son jeu reliés au pixel
    cliqué. De deux boîtes séparées d'un même jeu, seule celle cliquée change ;
  - avec `Shift`, il efface cette même surface.
- Le remplissage tire sa surface de la frame, pas du masque : les pixels reliés au pixel cliqué qui
  ont sa couleur dans l'image colorisée de la frame, ou sa nuance quand on clique sur la frame
  originale. Ils reçoivent le jeu sélectionné (avec `Shift`, aucun), quoi qu'ils contenaient avant.
- Maintenez `Shift` en cliquant, dessinant ou remplissant pour remettre les pixels du masque
  dynamique à `255`.
- Les modifications du masque dynamique et des couleurs dynamiques sont annulables ; une
  modification de plusieurs frames sélectionnées est une seule étape.
- Les modifications de direction et de couleur de l'ombre dynamique s'appliquent à toutes les frames
  sélectionnées qui ont des données dynamiques, en une seule étape annulable.
- `Édition > Dyn` sous la barre d'outils copie les couleurs d'édition dans le `Jeu dyn.` sélectionné
  de toutes les frames sélectionnées qui ont des données dynamiques, en une seule étape annulable ;
  `Dyn > Édition` copie le jeu de la frame courante dans les couleurs d'édition (voir "Couleurs
  d'édition et jeux dynamiques" sous "Couleurs").
- Les échantillons de couleur et `Couleur d'ombre` ouvrent le sélecteur de couleur de l'éditeur
  (voir "Sélecteur de couleur").

Les ombres dynamiques sont chargées depuis les blocs d'ombres dynamiques du `.cROM` hérité et y sont
enregistrées. Le canevas et les vignettes rendent les ombres après le remplacement des couleurs
dynamiques et avant la composition des sprites. Les pixels d'ombre ne sont écrits que dans les
pixels voisins qui ne sont pas eux-mêmes dynamiques, conformément au comportement du moteur de rendu
hérité. Sur le plan HD d'un projet ordinaire, une ombre fait un pixel HD de large autour de la zone
doublée, comme libserum la génère à cet endroit.

La rubrique `Dynamique` de l'Inspecteur fournit les contrôles d'ombre du jeu dynamique actif :

- Les boutons de direction `↖`, `↑`, `↗`, `←`, `→`, `↙`, `↓` et `↘` activent ou désactivent les
  directions dans lesquelles les ombres sont projetées.
- `Stern`, au milieu, projette l'ombre comme Stern dessine ses ombres : à gauche, à droite, en haut
  et en bas, sans les coins, en une seule étape. Il apparaît enfoncé tant que l'ombre est exactement
  celle-là ; un clic retire alors l'ombre.
- `Couleur d'ombre` ouvre un sélecteur de couleur pour la couleur d'ombre du jeu actif.
- Les modifications de l'ombre s'appliquent à toutes les frames sélectionnées qui ont des données
  dynamiques.
