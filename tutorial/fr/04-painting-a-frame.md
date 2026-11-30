# Peindre une frame

## Choisir les couleurs

La couleur de dessin est la case au bout des couleurs favorites de la barre d'outils. Plusieurs
endroits lui donnent une nouvelle couleur :

- l'une des quatre **favorites** de la barre d'outils ;
- une couleur de la **palette** dans la section `Palette` de l'Inspecteur, 64 couleurs par
  palette ;
- une **couleur d'édition** dans la rangée sous la barre d'outils ;
- l'outil `Pipette`, qui prend la couleur d'un pixel du canevas.

Un double clic sur la couleur de dessin, une favorite, une couleur d'édition ou une couleur de
palette ouvre le sélecteur de couleur. Les couleurs se font glisser d'un endroit à un autre : une
couleur de palette sur une couleur d'édition, la couleur de dessin sur une couleur de palette.

## Deux façons de peindre

Les deux boutons au début de la rangée des couleurs d'édition choisissent comment les pixels
reçoivent leurs couleurs.

- **`1 couleur`** : chaque pixel peint prend la couleur de dessin. Pour les détails et les pixels
  isolés.
- **`Remplacer (jeu)`** : chaque pixel peint prend la couleur d'édition de sa propre nuance
  originale. Un pixel dont l'original a la nuance 2 devient la couleur d'édition 2. Les couleurs
  d'édition sont une couleur pour chaque nuance ; un seul trait sur toute une zone garde donc ses
  parties claires et sombres, simplement dans vos couleurs.

`Remplacer (jeu)` est la façon la plus rapide pour l'essentiel d'une frame. Réglez les couleurs
d'édition pour, disons, un personnage rouge (du rouge foncé au rouge clair), peignez sur le
personnage, puis réglez-les pour l'objet suivant.

Un dégradé sur les couleurs d'édition est rapide : maintenez `Shift`, appuyez sur la couleur
d'édition la plus sombre, faites glisser jusqu'à la plus claire et relâchez. Les couleurs
intermédiaires se fondent de l'une à l'autre. Cela fonctionne de même dans la palette, les
couleurs dynamiques et les rotations de couleurs. Un simple glisser d'une couleur sur une autre
échange les deux.

La section `Jeux de couleurs` stocke une rangée de couleurs d'édition sous un nom (`Enregistrer`)
et la rappelle (`Charger`, ou un double clic). Gardez un jeu par objet : le personnage rouge, le
score bleu, le logo jaune.

## Les outils

Les outils se trouvent dans la barre d'outils, de gauche à droite : `Point`, `Ligne`, `Rect`,
`Rect plein`, `Cercle`, `Cercle plein`, `Ellipse`, `Ellipse pleine`, `Dégr.`, `Sél.`, `Pipette`
et `Remplir`. Laissez la souris sur l'un d'eux pour voir son nom.

- `Point` peint un pixel, ou une ligne le long de la souris pendant un glisser.
- Les formes se dessinent d'un coin à l'autre ; avec `Alt` (`Option`) maintenu, depuis le centre.
- `Remplir` remplit les pixels reliés au pixel cliqué qui ont sa couleur.
- `Dégr.` peint un dégradé de couleurs de la palette (`De` et `À` dans la section `Palette`) dans
  une forme.
- `Sél.` sélectionne des pixels (voir le chapitre suivant).

Avant un clic, le pixel sous la souris montre ce que le clic peindrait.

Avec `Shift` maintenu, un clic, une forme ou un remplissage rend aux pixels leur aspect original :
la couleur ambre simple de leur nuance. C'est ainsi que vous retirez des couleurs.

## Peindre plusieurs frames à la fois

Une animation est souvent une suite de frames qui ne diffèrent que par une petite partie.
Sélectionnez-les dans la bande (`Shift`+clic sur la première et la dernière) et peignez : le
trait s'applique à chaque frame sélectionnée. En mode `Remplacer (jeu)`, chaque frame prend les
couleurs de ses propres nuances originales ; le même trait colore donc chaque frame correctement,
même là où les images diffèrent.

Un trait sur plusieurs frames est une seule étape d'annulation. Voir "Annuler".

## Une première frame, pas à pas

1. Choisissez une frame qui montre une grande image simple, par exemple un logo en mode attract.
2. Réglez les couleurs d'édition pour sa couleur principale : une couleur sombre et une claire,
   puis le dégradé entre elles avec `Shift`+glisser.
3. Choisissez `Remplacer (jeu)` et `Rect plein`, et tracez un rectangle sur le logo.
4. Passez à `1 couleur`, choisissez une couleur contrastée et peignez les détails avec `Point`.
5. Passez aux frames suivantes avec `Right`. Les frames qui montrent le même logo, en mouvement
   ou en fondu, peuvent être sélectionnées ensemble et peintes d'un seul coup.

Manuel : "Couleurs", "Outils de dessin", "Palettes", "Aides à la recoloration".
