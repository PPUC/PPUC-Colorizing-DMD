# Outils de dessin

Les outils sont les icônes de la barre d'outils : de gauche à droite `Point`, `Ligne`, `Rect`,
`Rect plein`, `Cercle`, `Cercle plein`, `Ellipse`, `Ellipse pleine`, `Dégr.`, `Sél.`, `Pipette`
et `Remplir`. Maintenez la souris au-dessus de l'un d'eux pour voir son nom. L'icône de l'outil
actif est sur la couleur d'accentuation.

Les outils de dessin agissent dans le mode SD/HD actif. `Point`, les formes et `Remplir` peignent
avec la couleur de dessin ou, en mode `Remplacer (jeu)`, avec la couleur d'édition de la nuance
originale de chaque pixel (voir "Modes de couleur de dessin" dans "Couleurs").

Avant un clic, le pixel sous la souris montre ce que le clic y peindrait : avec `Point` et les
formes (là où commence leur trait), dans la couleur de dessin sur la frame ou un arrière-plan,
dans la couleur du calque sur un masque ou une zone dynamique (sur la frame originale là où un
clic y peint ; avec `Shift`, qui efface, en sombre). Le pixel à atteindre est visible avant qu'il
ne change. `Remplir`, `Pipette` et `Dégr.` n'en montrent aucun, pas plus que la souris pendant que
`Ctrl/Cmd` est maintenu pour sélectionner, en mode collage ou pendant qu'un clic de
`Sélectionner par couleur` ou de `Recolorer` est en attente.

Un glisser commence sur la frame mais peut se terminer à côté, au-delà du bord de la frame (comme
dans l'éditeur Win32) : la ligne, le rectangle, le cercle ou l'ellipse est alors plus grand que la
frame, et seule sa partie sur la frame est peinte. Un cercle ou une ellipse plein plus grand que
la frame, ou une forme en dégradé, donne une courbe ou un dégradé qui dépasse les bords de la
frame. La fin peut se trouver jusqu'à quelques tailles de frame plus loin.

Les rectangles, cercles et ellipses (pleins ou non, ainsi que les formes de `Dégr.` et de `Sél.`)
sont tracés d'un coin à l'autre, comme dans Photoshop. Avec `Alt` (`Option` sur Mac) maintenu
pendant le glisser, le pixel où le glisser a commencé est le centre de la forme et la forme
s'étend autant de chaque côté, comme l'éditeur Win32 traçait les cercles ; la touche peut être
enfoncée et relâchée pendant le glisser. Le canevas du sprite fait de même.

Sur la frame, les outils de dessin ordinaires modifient la frame colorisée active.

Maintenez `Shift` en cliquant, en traçant une forme ou en remplissant sur la frame pour rendre à
ses pixels leur aspect d'origine : chacun prend la couleur originale simple de sa propre nuance
originale, la couleur qu'affiche une frame non colorisée (la rampe ambre). L'aperçu montre un tel
trait en ambre. Cela fonctionne sur chaque frame sélectionnée, chacune avec sa propre originale,
et s'annule comme tout dessin.

Pendant l'édition d'un arrière-plan (`Éditer le fond` dans la section `Fond de la frame`), les
outils de dessin ordinaires modifient l'image d'arrière-plan partagée sélectionnée. `Pipette`
prélève dans cette image d'arrière-plan, le remplissage remplit l'image d'arrière-plan, et les
modifications sont enregistrées dans l'historique de cet arrière-plan et de cette résolution.

## Point

Cliquez sur un pixel pour le peindre avec la couleur de dessin active (en mode `Remplacer (jeu)` :
la couleur d'édition de sa nuance originale).

Faites glisser pour peindre à main levée le long du trajet de la souris, sans trous quand elle se
déplace vite. L'aperçu est affiché pendant le glisser, et le trait entier est validé au relâchement
comme une seule modification annulable. Cela fonctionne pour tout ce que `Point` peint sur le
canevas de la frame : frames, arrière-plans, masques et, avec `Ctrl` (`Cmd` sur macOS), la
sélection.

## Ligne

Appuyez, faites glisser et relâchez pour tracer une ligne.

L'aperçu est affiché pendant le glisser. La ligne entière est validée au relâchement comme une
seule modification annulable.

## Rect

Appuyez, faites glisser et relâchez pour tracer le contour d'un rectangle délimité par les pixels
de début et de fin.

L'aperçu est affiché pendant le glisser. Le rectangle entier est validé au relâchement comme une
seule modification annulable.

## Rect plein

L'outil avec lequel l'éditeur démarre. Appuyez, faites glisser et relâchez pour tracer un
rectangle plein délimité par les pixels de début et de fin. Un clic sans glisser peint ce seul
pixel, comme le fait `Point`.

L'aperçu est affiché pendant le glisser. Le rectangle plein entier est validé au relâchement comme
une seule modification annulable.

Sur la frame originale, tant que `Voir limites` est activé, `Rect` et `Rect plein` tracent à la
place la zone de recherche de l'emplacement de sprite sélectionné (voir "Sprites"). Un clic sans
glisser la laisse telle quelle.

## Cercle

Appuyez, faites glisser et relâchez pour tracer le contour d'un cercle.

Le glisser définit un carré allant du pixel de départ vers le curseur. L'axe de glisser le plus
court limite la taille du cercle.
L'aperçu est affiché pendant le glisser. Le cercle entier est validé au relâchement comme une
seule modification annulable.

## Cercle plein

Appuyez, faites glisser et relâchez pour tracer un cercle plein.

Le glisser définit un carré allant du pixel de départ vers le curseur. L'axe de glisser le plus
court limite la taille du cercle.
L'aperçu est affiché pendant le glisser. Le cercle plein entier est validé au relâchement comme
une seule modification annulable.

## Ellipse

Appuyez, faites glisser et relâchez pour tracer le contour d'une ellipse à l'intérieur du
rectangle délimité par les pixels de début et de fin.

L'aperçu est affiché pendant le glisser. L'ellipse entière est validée au relâchement comme une
seule modification annulable.

## Ellipse pleine

Appuyez, faites glisser et relâchez pour tracer une ellipse pleine à l'intérieur du rectangle
délimité par les pixels de début et de fin.

L'aperçu est affiché pendant le glisser. L'ellipse pleine entière est validée au relâchement comme
une seule modification annulable.

## Dégr.

Appuyez, faites glisser et relâchez pour remplir la `Forme` de palette sélectionnée avec un
dégradé de palette orienté.

Avec une sélection sur le plan du canevas (faite avec `Sél.` ou les autres aides à la sélection),
un glisser remplit plutôt la sélection d'un coup, comme le faisait le "Gradient draw" de l'éditeur
Win32 : sur chaque frame sélectionnée (ou l'arrière-plan sélectionné), en une étape d'annulation,
les pixels hors de la sélection restant intacts. Le `Motif` décide comment :

- `Linéaire` : du début du glisser à sa fin ; avant le début la première couleur, après la fin la
  dernière.
- `Cercle` : autour du début du glisser, jusqu'à la longueur du glisser.
- `Ellipse` : autour du début du glisser, avec la largeur et la hauteur du glisser comme rayons.

La `Direction` `Bord -> Centre` inverse un cercle ou une ellipse ; la direction linéaire est celle
du glisser. Pendant le glisser, la ligne (ou le cercle ou l'ellipse) est affichée. Pour choisir les
couleurs comme dans l'éditeur Win32, faites `Ctrl+glisser` (`Cmd+glisser` sur macOS) sur les
couleurs de la section `Palette` : cela règle `De` et `À` dans l'ordre du glisser ; avec `Shift`
maintenu, dans l'ordre inverse.

Les pixels remplis prennent les entrées réelles de la palette de `De` à `À` ; l'outil du canevas
ne recalcule pas de couleurs entre les extrémités. Les numéros de couleur de palette sont affichés
de `1` à `64`, tandis que les données cRP enregistrées restent inchangées en interne.

L'onglet Palette sépare le comportement du dégradé en :

- `Forme` : la zone sélectionnée à remplir, actuellement rectangle, cercle ou ellipse.
- `Motif` : la façon dont les couleurs sont réparties dans la zone sélectionnée, actuellement
  linéaire, cercle ou ellipse.
- `Direction` : l'ordre des couleurs utilisé par le remplissage. `Libre` est une démarche en deux
  étapes : tracez d'abord la forme ou la zone de sélection, puis tracez une ligne de direction
  virtuelle qui définit le vecteur du dégradé. Les directions linéaires fixes ignorent la
  direction du glisser de la souris et utilisent à la place les limites de la zone sélectionnée.
  Les motifs cercle et ellipse utilisent les limites de la zone sélectionnée pour les remplissages
  radiaux ; `Bord -> Centre` inverse les remplissages radiaux.

C'est actuellement implémenté pour les pixels de frame colorisée et les pixels de l'image
d'arrière-plan sélectionnée. Chaque remplissage en dégradé est validé comme une seule modification
annulable.

## Sél.

Utilisez `Sél.` pour créer une sélection persistante sur le canevas avant d'appliquer un dégradé
de palette à cette zone exacte.

Créer une sélection :

1. Ouvrez la section `Palette` de l'Inspecteur.
2. Choisissez la forme de la sélection dans `Forme` : rectangle, cercle ou ellipse.
3. Sélectionnez l'outil `Sél.` de la barre d'outils.
4. Appuyez, faites glisser et relâchez sur le canevas colorisé.
5. Les pixels sélectionnés sont affichés en surimpression cyan translucide.

`Sél.` sélectionne dans tous les modes, aussi pendant l'édition d'un masque ou de la capture du
sprite ; il ne peint jamais de masque.

Remplir une sélection avec un dégradé de direction fixe :

1. Créez une sélection.
2. Dans la section `Palette`, réglez `De` et `À`.
3. Réglez `Motif` sur `Linéaire`, `Cercle` ou `Ellipse`.
4. Réglez `Direction` sur une direction fixe comme `Gauche -> Droite`, `Haut -> Bas`,
   `Centre -> Bord` ou `Bord -> Centre`.
5. Cliquez sur `Dégr. sél.`.

Remplir une sélection avec un dégradé de direction libre :

1. Créez une sélection.
2. Dans la section `Palette`, réglez `De`, `À` et `Motif`.
3. Réglez `Direction` sur `Libre`.
4. Cliquez sur `Direction`.
5. Appuyez, faites glisser et relâchez sur le même canevas pour tracer la ligne de direction
   virtuelle du dégradé.
6. La ligne de direction enregistrée est affichée dans la surimpression cyan de la sélection.
7. Cliquez sur `Dégr. sél.`.

Effacer ou remplacer une sélection :

1. Cliquez sur `Effacer sél.` pour effacer la sélection courante.
2. Ou sélectionnez à nouveau `Sél.` et tracez une nouvelle sélection ; la sélection précédente et
   la ligne de direction enregistrée sont remplacées.

Les sélections sont effacées quand la frame, le mode SD/HD, la cible, l'arrière-plan sélectionné
ou le contexte de l'outil change. Les remplissages en dégradé de sélection sont annulables par les
mêmes historiques de frame/arrière-plan que les modifications de pixels ordinaires. Une sélection
peut aussi être créée et modifiée avec `Ctrl/Cmd`, le menu `Édition` et les autres aides, voir
"Sélection" ; `Dégr. sél.` remplit alors les pixels sélectionnés sur leur rectangle englobant.

## Pipette

Cliquez sur un pixel de frame colorisée pour régler la couleur de dessin active sur la valeur
RGB565 de ce pixel. La barre d'état indique la valeur (RGB565 et RGB888, comme les montrent les
champs du sélecteur de couleur), et la couleur rejoint les couleurs récentes du sélecteur de
couleur. Pour la conserver dans une palette, faites glisser la case de couleur de dessin de la
barre d'outils sur une couleur de palette (voir "Couleurs").

Maintenez `Shift` en cliquant pour sélectionner plutôt l'emplacement de couleur d'édition dont la
couleur est celle du pixel (le dernier si plusieurs le sont, comme dans l'éditeur Win32) ; la
couleur de dessin devient cette couleur d'édition. La barre d'état indique quand aucune couleur
d'édition n'a cette couleur. Sans `Shift`, l'éditeur Win32 écrit la couleur prélevée dans la
couleur d'édition sélectionnée ; ici, elle devient seulement la couleur de dessin.

Quand la surimpression `Dynamique` est activée, cliquez sur un pixel de la frame colorisée ou de
l'originale pour sélectionner plutôt le jeu dynamique stocké à ce pixel. C'est utile avant de
modifier les couleurs dynamiques ou les ombres du jeu.

`Pipette` prélève une seule fois : après le clic, l'outil choisi avant elle revient, de sorte
qu'un rectangle (ou tout autre outil) continue avec la couleur prélevée.

Cet outil ne modifie pas les données du projet et ne crée pas d'entrée d'annulation.

## Remplir

Cliquez sur un pixel de frame colorisée pour remplir la zone contiguë (quatre voisins) qui
correspond à la couleur actuelle du pixel cliqué.

Le remplissage utilise la couleur de dessin active. Toute la zone remplie est validée comme une
seule modification annulable. En mode `Remplacer (jeu)`, la zone est la même et chaque pixel prend
la couleur d'édition de sa nuance originale ; avec plusieurs frames sélectionnées, la zone vient
de la frame courante et chaque frame sélectionnée y est remplie avec ses propres nuances.

TODO : regrouper le dessin des frames, masques, arrière-plans et sprites derrière un pipeline
commun de surfaces modifiables, afin que les outils, les aperçus, le remplissage, l'annulation et
le rétablissement, et le rafraîchissement différé des vues dépendantes soient implémentés une
seule fois et réutilisés pour toutes les cibles du canevas.
