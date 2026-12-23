# Se repérer

## La fenêtre

- **Le canevas**, au milieu : la frame colorisée en haut, la frame originale en dessous. Vous
  peignez sur la frame colorisée ; l'originale est votre référence, et les masques se dessinent
  dessus.
- **La bande de frames**, en bas : chaque frame avec sa vignette (colorisée en haut, originale en
  bas), son numéro et une ligne d'indicateurs comme sa durée, `HD`, `Dyn` ou son arrière-plan. La
  molette de la souris la déplace d'une frame par cran.
- **La barre latérale gauche** : les masques de comparaison, arrière-plans, sprites et scènes du
  projet.
- **L'Inspecteur**, à droite : des sections pour la frame courante (`Frame`,
  `Masque de comparaison`, `Arrière-plan`, `Sprite`, `Jeux dynamiques`, `Palette`,
  `Rotations de couleurs`, `Jeux de couleurs`). Un clic sur un en-tête ouvre ou ferme une
  section ; plusieurs peuvent être ouvertes à la fois. `Actions rapides`, la première, contient
  sous forme de boutons les entrées de menu que vous utilisez le plus ; `Choisir...` y permet de
  les choisir. Avec un second écran, faites glisser l'en-tête d'une section hors de la fenêtre
  principale : elle obtient sa propre fenêtre. `Affichage -> Fenêtre des sections` ouvre une seconde
  fenêtre où disposer plusieurs sections.
- **La barre d'outils** : les outils de dessin, les quatre couleurs favorites et la couleur de
  dessin, les modes (`SD`, `HD`, `Masque`, `Dynamique`, `Arrière-plan`), la lecture et le
  commutateur `Runtime`.
- **La rangée des couleurs d'édition** sous la barre d'outils : une couleur par nuance de
  l'original.

## Se déplacer dans les frames

- Un clic sur une frame de la bande en fait la frame courante. `Left` et `Right` parcourent les
  frames.
- `Ctrl/Cmd`+clic ajoute une frame à la sélection ou l'en retire, `Shift`+clic sélectionne une
  plage. La plupart des modifications s'appliquent à toutes les frames sélectionnées : peinture,
  masques, déclencheurs, durées. Un simple clic sur une frame à l'intérieur de la sélection garde
  la sélection et affiche seulement cette frame, pour que vous puissiez vérifier chacune d'elles.
  `Esc` réduit la sélection à la frame affichée.
- Les boutons `<` et `>` de la barre d'outils reculent et avancent dans ce que le canevas a
  affiché, comme un navigateur web.
- Le filtre de frames à l'extrémité gauche de la bande n'affiche que certaines frames : celles
  avec HD, avec une zone dynamique, avec des sprites, avec des déclencheurs, les `Inactives`, les
  frames qui utilisent le masque, l'arrière-plan ou le sprite sélectionné à gauche
  (`Utilisant l'élément sélectionné`), et d'autres encore.

## Sections

Un jeu a des parties : le mode attract, le début d'une bille, les modes, le match. Nommez-les.
Allez à la première frame d'une partie et appuyez sur `Nom` à l'extrémité gauche de la bande. La
liste des sections permet alors d'aller à n'importe quelle partie, et la bande affiche le nom sur
la frame qui la commence. Les sections ne servent qu'à vous : libserum ne les utilise pas.

## Regarder les frames bouger

`Lire` parcourt les frames visibles avec leurs durées enregistrées ; `Boucle` recommence à la
fin. `Rester` garde la frame courante et ne joue que ses rotations de couleurs et sa scène
d'arrière-plan, pour que vous puissiez les regarder pendant que vous peignez.

## Zoomer

`Ctrl/Cmd++` et `Ctrl/Cmd+-` zooment sur le canevas, `Ctrl/Cmd+0` affiche à nouveau la frame
entière. Avec `Ctrl/Cmd`, la molette de la souris zoome autour de la souris, tout comme un
pincement sur un trackpad. Maintenez `Space` et faites glisser pour déplacer la vue.

## Comparer avec l'originale

Appuyez sur `Tab` sur le canevas pour voir l'originale à la place de votre colorisation, et à
nouveau sur `Tab` pour revenir. Cela aide à aligner une image collée sur l'originale.

## Réglages

`Réglages` contient l'aspect des pixels du DMD (`Forme des pixels`, `Taille des pixels`), la
langue, votre nom, les raccourcis clavier et plus encore. Chaque raccourci des menus peut y être
modifié.

Manuel : "Canevas", "Liste des frames", "Sections", "Lecture", "Réglages", "Raccourcis clavier".
