# Canevas

Le canevas central montre :

- La zone de la frame colorisée active.
- La zone de la frame originale/de référence en dessous. Elle montre toujours chaque pixel de la
  frame originale et a la même taille à l'écran que la frame SD : 128x32 pixels, ou 256x64 pixels
  de moitié moins grands dans un projet avec des frames originales en 256x64, où la zone colorisée
  au-dessus est toujours le plan 256x64. Dans un projet avec des frames originales en 192x64, les
  deux zones font 192x64 pixels de cette demi-taille, elles sont donc larges des trois quarts.

Le canevas ne dessine ni étiquettes de texte ni contours blancs de frame par-dessus les données de
l'image.

## Glisser-déposer sur le canevas

Un masque de comparaison glissé depuis la liste `Masques de comparaison`, ou un arrière-plan depuis
la liste `Arrière-plans`, et déposé sur le canevas est attribué à toutes les frames sélectionnées,
comme le font `Attribuer masque` et `Attribuer le fond` ;
une scène déposée là devient la scène que démarrent les frames sélectionnées (voir "Scènes et mise
à l'échelle").
Tant qu'il se trouve au-dessus du canevas, la barre d'état dit ce que fera le dépôt. Il peut être
annulé comme ces boutons : une seule étape, sa part de chaque frame dans l'historique des réglages
de cette frame, de sorte qu'Annuler le retire sur toutes (voir "Annuler et rétablir"). Les frames
sans données d'arrière-plan sont ignorées pour un arrière-plan.
Rien d'autre ne peut être déposé sur le canevas.

## Précédent et suivant

Les boutons `<` et `>` de la barre d'outils reculent et avancent dans ce que le canevas a montré,
comme dans un navigateur web : frames, arrière-plans en cours d'édition et sprites dans l'éditeur
de sprites (`Cmd+[` et `Cmd+]` sur macOS, `Alt+Left` et `Alt+Right` ailleurs ; aussi
`Affichage -> Précédent` et `Affichage -> Suivant`). Une
frame compte dès qu'elle est restée affichée un quart de seconde, de sorte que parcourir les frames
ne note que l'endroit où l'on s'est arrêté ; la lecture ne note rien. Un
arrière-plan ou un sprite compte une fois, quelle que soit la frame courante entre-temps ; y
revenir le montre avec la frame qui était courante. Un emplacement comprend la timeline et le
filtre des frames (avec la scène pour les frames d'une scène) : après un double clic sur une scène,
`<` revient à la frame et à la timeline d'avant, et changer le filtre est une étape à part. Tant que
la bande liste les frames d'une scène, `Quitter la scène` sous le filtre des frames revient en une
seule étape à la dernière frame et à la timeline hors de la scène, quel que soit le nombre de ses
frames visitées (toutes les frames, si l'historique n'en a aucune d'avant). Aller à un endroit
nouveau supprime les emplacements suivants, comme le fait un navigateur. Les frames, arrière-plans
et sprites supprimés sont sautés. Ouvrir un projet démarre un
nouvel historique.

## L'originale à la place de la frame colorisée

`Tab` montre l'originale là où se trouve la frame colorisée, à la même taille, et `Tab` à nouveau
montre la frame colorisée (le `Tab` de l'éditeur Win32). Basculer de l'une à l'autre montre
aussitôt où elles diffèrent. `Original` dans la barre d'outils et
`Affichage -> Afficher l'originale à la même place` font de même ; tant que le bouton est enfoncé, la
moitié supérieure montre l'originale. La moitié inférieure la montre toujours.

- `Tab` agit sur le canevas, ou avec la souris au-dessus de lui quand aucun champ de texte n'a le
  focus du clavier.
- Le zoom, la partie affichée, SD ou HD, la sélection, les superpositions et les lignes d'aide
  restent. L'affichage reste actif quand une autre frame est choisie.
- Un collage flottant est dessiné par-dessus l'originale : déplacez-le jusqu'à ce qu'il soit
  aligné, apposez-le, puis appuyez sur `Tab` pour voir le résultat.
- `Sél.` et `Ctrl/Cmd`+glisser y sélectionnent, pour reprendre une forme de l'originale. Les autres
  outils ne peignent pas tant que l'originale est affichée, car leurs traits ne se verraient pas ;
  le bouton droit peint toujours les zones dynamiques.
- Indisponible dans la vue Runtime, dans l'éditeur de sprites et pendant l'édition d'un
  arrière-plan.

## Zoom

Le canevas est divisé en deux moitiés, l'une au-dessus de l'autre : la frame colorisée en haut,
l'original en bas. À `100%`, chaque frame remplit sa moitié (en pixels d'écran entiers par pixel
DMD). En zoomant, jusqu'à `3200%`, les frames dépassent leurs moitiés, et les deux moitiés montrent
la même partie, de sorte que l'auteur voit toujours les mêmes pixels dans les deux. Les clics de
dessin, de sélection, de masque et de pipette touchent le pixel
affiché sous la souris, quel que soit le zoom.

- `Affichage -> Zoom avant` (`Ctrl/Cmd++` ou `Ctrl/Cmd+=`) et `Zoom arrière` (`Ctrl/Cmd+-`)
  zooment d'un quart autour du
  milieu de la partie affichée ; `Affichage -> Afficher la frame entière` (`Ctrl/Cmd+0`) revient à
  `100%`. La
  barre d'outils a `-`, le zoom (un clic revient directement à la frame entière) et `+`.
- `Ctrl/Cmd` avec la molette de la souris, ainsi qu'un pincement sur un trackpad, zooment autour de
  la souris : le pixel situé dessous reste à sa place.
- Quand la frame est plus grande que sa moitié, des barres de défilement en bas et à droite du
  canevas déplacent la partie affichée ;
  la molette de la souris (avec `Shift` pour aller sur le côté) et deux doigts sur un trackpad le
  font aussi.
- Maintenez `Space` avec la souris au-dessus du canevas, comme dans les éditeurs d'images : le
  pointeur devient une main ouverte, et faire glisser avec le bouton gauche déplace la partie
  affichée au lieu de dessiner. Relâcher
  `Space` revient à l'outil de dessin. `Space` ne fait cela que lorsqu'aucun champ de texte n'a le
  focus du clavier.
- Le zoom et la partie affichée restent quand la frame, le plan ou la vue change ; ouvrir ou
  créer un projet démarre sur la frame entière.

Les aperçus de dessin sont des superpositions temporaires. Ils ne modifient les données du projet
qu'au relâchement de la souris ou à la validation du clic.

La zone originale/de référence montre les nuances de la frame ROM sur une gamme ambre allant du
sombre au clair : 4 niveaux dans un projet à 4 couleurs originales, 16 dans un projet à 16 (les
nuances 0, 5, 10 et 15 sur 16 ont les couleurs des nuances 0 à 3 sur 4). Un pixel éteint (nuance 0)
est d'un gris très foncé (`Pixels éteints` dans
les réglages), afin de le distinguer facilement de la plus basse nuance allumée. Les miniatures des
frames et l'original de l'éditeur de sprites
utilisent les mêmes couleurs.

Utilisez le bouton bascule `Masque` de la barre d'outils pour afficher le masque de comparaison
attribué à la frame courante par-dessus la zone originale/de référence.
Quand `Masque` est actif, les clics sur la zone originale/de référence ajoutent des pixels au masque
de comparaison attribué.

Utilisez le bouton bascule `Dynamique` de la barre d'outils pour afficher et éditer les pixels du
masque dynamique par-dessus la frame colorisée.
Les zones dynamiques appartiennent au plan qui a la taille de la frame originale ; dans un projet
ordinaire, c'est le plan SD, et le bouton est désactivé en mode HD. Voir "Masques dynamiques".

Utilisez le bouton bascule `Arrière-plan` de la barre d'outils pour afficher et éditer les pixels du
masque d'arrière-plan de la frame courante par-dessus la frame colorisée active.
La superposition du masque d'arrière-plan et ses modifications suivent le mode SD/HD actif.

L'extrémité droite de la barre d'état montre le pixel sous la souris sur le canevas :
`Original : 34, 12`
sur la frame originale, `SD : 34, 12` ou `HD : 68, 24` sur la frame colorisée (dans un projet avec
un seul plan, la taille de ce plan au lieu de SD ou HD), toujours dans les pixels de la frame sur
laquelle se trouve la souris, comptés à partir de 0 en haut à gauche. Pendant un glissement (une
forme, une sélection), elle ajoute l'endroit où le glissement a commencé et la taille de la zone
glissée, `| depuis 30, 10 : 5x3`. Ainsi, un endroit peut être mesuré, et retrouvé sur une autre
frame.

À côté, `Temps : projet 113:19:06 / session 00:00:19` compte le temps passé sur le projet et dans
cette session : le temps pendant lequel vous y travaillez. Les deux horloges s'arrêtent quand il
n'y a eu aucune saisie (souris, touches, molette) dans les fenêtres de l'éditeur pendant une
minute, et affichent `(en pause)` ; la saisie suivante les relance. Une lecture en cours compte
comme du travail. (L'éditeur Win32 comptait tout le temps pendant lequel un projet
était ouvert.) Le temps du projet est enregistré avec le projet (dans son fichier de projet, aussi
par la sauvegarde automatique) et reprend à partir de là à la prochaine ouverture ; un projet créé
à partir d'un dump démarre à 0. Le décompte ne marque pas le projet comme modifié.

Le temps est aussi tenu par auteur, sous le nom qu'un enregistrement vous donne
(`Réglages -> Projets -> Votre nom`, dans un projet d'équipe sans nom votre login GitHub) ;
l'infobulle de l'horloge liste le temps de chaque auteur. Dans un projet d'équipe, votre temps va
aux partenaires avec vos modifications partagées, et le leur arrive avec une fusion : le temps du
projet est alors le temps que vous avez tous passé (voir "Travailler en équipe").

La barre latérale gauche est le navigateur visuel des composants (les frames défilent en bas de la
fenêtre, sous elle et sous le canevas, voir "Liste des frames" ; la barre latérale droite prend
toute la hauteur). Le choix au-dessus de ses listes dit ce qu'elles montrent : `Tous` les
enregistrements ; `Utilisés par la frame courante`, seulement le masque de comparaison,
l'arrière-plan, les sprites et la scène qu'utilise la frame courante, en suivant la frame courante
dès qu'elle est restée un quart de seconde, afin que le défilement dans les frames reste rapide ;
`Tous, ceux de la frame courante en premier`, chaque enregistrement, ceux qu'utilise la frame
courante étant placés en haut de chaque liste et encadrés dans la couleur de mise en évidence, les
listes défilant vers le haut chaque fois qu'une autre frame devient courante (après le même quart
de seconde) ; ou `Utilisés par aucune frame`, les masques de comparaison, arrière-plans et sprites
qu'aucune frame ne nomme et les scènes qu'aucune frame du jeu ne démarre (les frames propres d'une
scène ne comptent pas), pour trouver ce qui peut être supprimé. Quel que soit le choix, un masque de
comparaison, un arrière-plan ou un sprite qu'aucune frame ne nomme a une miniature estompée avec le
badge `Inutilisé` dans son coin inférieur droit : `Exporter le .cROMc...` le laisse de côté (voir
"Enregistrer"). Le choix est conservé pour le prochain démarrage. À côté de `Nouveau` et
`Supprimer`, chaque liste indique combien il y en a, `Total : 255`, et tant que seuls certains sont
listés, combien elle en montre, `2 sur 255`. Comme dans
la bande des frames, chaque ligne montre la miniature avec sa légende en dessous (le numéro et le
nom, `(HD)`, ou les détails d'une scène), renvoyée à la ligne selon la largeur de la barre latérale,
de sorte qu'une barre latérale étroite la montre quand même en entier.

- `Masks` montre les miniatures des masques de comparaison ; en sélectionner une sélectionne ce
  masque dans la rubrique `Masque` de l'Inspecteur pour l'attribution. La sélection ne modifie
  aucune frame, et elle reste quand une autre frame devient courante.
- `Arrière-plans` montre les miniatures des arrière-plans ; en sélectionner une sélectionne le même
  arrière-plan dans l'Inspecteur pour l'attribution ou l'édition. Un double clic l'ouvre sur le
  canevas pour l'éditer, comme le fait `Éditer le fond` de l'Inspecteur.
- `Sprites` montre les miniatures des sprites ; en sélectionner une sélectionne le même sprite dans
  l'Inspecteur. Un double clic l'ouvre sur le canevas du sprite pour l'éditer, comme le fait
  `Éditer sprite` de l'Inspecteur.
- `Scènes` liste les scènes du projet (voir "Scènes et mise à l'échelle") ; avec une scène
  sélectionnée, `Utilisant l'élément sélectionné` du filtre des frames liste les frames qui la
  démarrent, et un double clic liste les frames propres de la scène.
- `Effets lumineux` liste les effets de lumière de haut-parleur (voir "Lumières de haut-parleur") ;
  avec un effet sélectionné, `Utilisant l'élément sélectionné` liste les frames qui le démarrent.

Les métadonnées de frame, les couleurs dynamiques et les contrôles de sprites se trouvent dans des
rubriques sélectionnables de l'Inspecteur, à droite :

- `Frame` contient l'attribution frame/arrière-plan, les ID de déclencheur, les réglages de rendu
  DMD et les actions de frame HD (`Créer la frame 256x64` seul dans un projet avec des frames
  originales en 256x64, aucune dans un projet avec des frames originales en 192x64).
- `Masque` contient l'attribution du masque de comparaison, le mode de comparaison et un raccourci
  vers l'édition du masque.
- `Fond de la frame` contient l'ID de l'arrière-plan sélectionné, son attribution aux frames, la
  copie entre frame et arrière-plan, et `Éditer le fond` ; `Arrière-plan`, affiché pendant
  l'édition de l'arrière-plan, son import, son export et son image HD (voir "Arrière-plans").
- `Dynamique` contient le sélecteur de jeu dynamique et les échantillons de couleurs dynamiques. En
  mode HD d'un projet ordinaire, il montre les couleurs et les ombres du plan SD, avec une note qui
  le signale.
- `Rotation` contient les emplacements de rotation de couleurs pour la frame courante et le mode
  SD/HD actif.
- `Palette` contient le nom de la palette cRP sélectionnée et les 64 couleurs de la palette.
- `Sprites de la frame` contient les emplacements de sprites de la frame, l'attribution, la
  capture, les limites et
  `Éditer sprite` ; `Sprite`, affiché dans l'éditeur de sprites, le nom du sprite, les zones de
  détection, le mode forme, les jeux dynamiques et les données HD (voir "Sprites").

L'Inspecteur ne montre que les sections qui servent le canevas affiché, pour leur laisser la place :

- Sur le canevas de la frame, toutes les sections sauf `Arrière-plan` et `Sprite` ; `Scène`
  seulement pour une frame
  d'une scène (voir "Scènes et mise à l'échelle"), et elle s'ouvre quand elle apparaît. Pour une
  frame d'une scène,
  `Masque de comparaison`, `Sprites de la frame` et `Jeux dynamiques` sont masqués : libserum
  identifie une telle
  frame par son marqueur, n'y trouve aucun sprite et ne prend aucune zone dynamique de son original.
- Pendant l'édition d'un arrière-plan (`Éditer le fond`) : `Arrière-plan`,
  `Palette`, `Jeux de couleurs` et `Lignes d'aide`. `Retour à la frame` à cet endroit, ou un double
  clic sur une
  frame dans la bande des frames, revient à la frame.
- Dans l'éditeur de sprites (`Éditer sprite`) : `Sprite`, `Palette`, `Jeux de couleurs` et
  `Lignes d'aide`.
  `Retour à la frame` à cet endroit, ou un double clic sur une frame, revient à la frame.

Une section masquée reste ouverte ou fermée comme elle l'était et revient ainsi quand le canevas de
la frame revient.

La section `Frame` propose :

- `ID d'arrière-plan` attribue l'arrière-plan partagé à toutes les frames sélectionnées. Les frames
  sélectionnées sans
  données d'arrière-plan sont ignorées.
- Une frame a trois déclencheurs, chacun avec son propre champ, et peut déclencher les trois à la
  fois : un déclencheur PUP, une scène qu'elle démarre et un repli monochrome (libserum 2.99.9 et
  ultérieure ; une libserum plus ancienne en prend un seul, la scène d'abord).
  - `ID de déclencheur PUP` : un déclencheur pour un pack PuP, de 0 à 49999. `Aucun` l'efface ; `0`
    est un ID de déclencheur ordinaire.
  - `Scène` : démarre une scène du projet, de 50000 à 61999 (voir "Scènes et mise à l'échelle").
    Seules les scènes du projet peuvent être choisies ; une frame dont l'ID ne nomme aucune scène du
    projet l'affiche comme `(scène inexistante)`.
  - `Repli monochrome` (ID de déclencheur `65432`) : à partir de cette frame, libserum affiche les
    frames en monochrome.
  - `Repli monochrome basé sur la palette` (ID de déclencheur `65431`) : à partir de cette frame,
    libserum affiche les frames dans les couleurs de la palette de cette frame. Une frame a au plus
    l'un des deux replis : cocher l'un efface l'autre.

  Une frame qui fait passer l'affichage en monochrome déclenche aussi son déclencheur PUP et démarre
  aussi sa scène.
  Tant que l'affichage est monochrome, les frames sans repli propre ne déclenchent rien, comme
  auparavant.
  Un champ agit sur toutes les frames sélectionnées et laisse leurs autres déclencheurs intacts ;
  effacer l'un des
  replis l'efface sur les frames qui ont celui-là. Les nouvelles frames démarrent sans déclencheurs.
  Les projets de l'éditeur Win32 et des éditeurs antérieurs à 3.99.17 gardaient un seul ID par
  frame : il est réparti
  selon sa plage à l'ouverture du projet (un ID jusqu'à 49999 qui est aussi l'ID d'une scène du
  projet est ce déclencheur PUP et démarre la scène, comme libserum le jouait). Une valeur
  monochrome d'aucun type (d'un ancien projet) est nommée sous les champs et conservée jusqu'à ce
  qu'un autre repli soit choisi.
- `Durée` modifie la durée `.cRP` par frame pour toutes les frames sélectionnées.
- `Tags` nomme les groupes dont fait partie la frame, séparés par des virgules ; une modification
  ajoute ou retire ces tags sur toutes les frames sélectionnées (voir "Liste des frames").
- `Événements DOF` liste ce que la frame envoie à DOF quand elle s'affiche, comme `S5=255 L12=1;0` ;
  une modification les remplace sur toutes les frames sélectionnées (voir "Événements DOF").
- Les modifications de `ID d'arrière-plan`, du déclencheur et de `Durée` peuvent être annulées,
  voir "Annuler et rétablir".
- `Voir le fond` rend la couche d'arrière-plan attribuée dans l'aperçu de la frame colorisée et est
  activé par défaut.
- `Voir les sprites`, à côté, dessine les sprites que libserum trouve sur la frame par-dessus la
  frame colorisée, activé par défaut ; désactivé, la frame s'affiche sans eux, pour voir ou peindre
  ce qui se trouve sous un sprite. Il est disponible quand un sprite se trouve dans l'un des
  emplacements de la frame. Les deux décident aussi de ce que montrent la sortie DMD et l'export en
  GIF animé ; la vue Runtime montre toujours l'image de libserum.
- `Importer une image` place une image dans la sélection des frames sélectionnées (voir "Importer
  des images et des clips vidéo" dans "Enregistrer").

La façon dont les pixels DMD sont dessinés (`Forme des pixels`, `Taille des pixels`) se trouve dans
les Réglages, voir "Réglages".

La rubrique `Arrière-plan` propose :

- Les arrière-plans se sélectionnent visuellement dans la barre latérale gauche.
- L'onglet montre l'ID de l'arrière-plan sélectionné.
- `Attribuer le fond` attribue l'arrière-plan sélectionné à toutes les frames sélectionnées. Glisser
  un arrière-plan
  depuis la liste `Arrière-plans` sur le canevas fait la même chose ; voir "Glisser-déposer sur le
  canevas".
- `Retirer le fond` retire l'arrière-plan de toutes les frames sélectionnées (elles n'en ont alors
  plus ; l'arrière-plan
  lui-même reste). Il est disponible tant que l'une des frames sélectionnées a un arrière-plan, et
  peut être annulé.
  Mettre `ID d'arrière-plan` de l'Inspecteur sur `Aucun` fait la même chose.
- `Éditer le fond` fait passer les outils de dessin ordinaires sur l'image d'arrière-plan
  sélectionnée. Si l'éditeur de sprites
  est ouvert, il est d'abord fermé (`Éditer sprite` est désactivé). Un arrière-plan n'appartient à
  aucune frame :
  pendant qu'il est édité, la moitié du canevas réservée à la frame originale reste noire, sans les
  superpositions de la frame.
- `Frame -> fond` remplace l'image d'arrière-plan sélectionnée par l'image de la frame courante
  dans le mode SD/HD actif.
- `Fond -> frame` copie l'image d'arrière-plan sélectionnée dans toutes les frames sélectionnées
  dans le mode SD/HD actif.
- `Importer une image` place une image dans l'arrière-plan sélectionné (voir "Importer des images
  et des clips vidéo" dans "Enregistrer").
  En mode HD, un arrière-plan sans données HD reçoit son image HD de l'import ; annuler l'import
  retire de nouveau cette image HD.
- `Exporter le fond` écrit l'image d'arrière-plan sélectionnée en PNG en utilisant les réglages
  actuels de rendu DMD en points/carrés.
