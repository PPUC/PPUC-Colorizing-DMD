# Palettes

Les fichiers `.cRP` hérités peuvent stocker 256 palettes de 64 couleurs RGB565 chacune, plus des
emplacements de nom de palette de 64 octets. Quand cette table existe, l'éditeur la charge dans le
projet et l'enregistre, avec chaque modification, dans le fichier de projet.

La section `Palette` de l'Inspecteur fournit un sélecteur de palette, le nom de la palette
sélectionnée et une grille de 64 couleurs :

- Modifiez le champ de nom pour renommer la palette sélectionnée. Les noms sont limités à 63
  caractères pour tenir dans l'emplacement de nom fixe du cRP.
- Cliquez sur n'importe quelle couleur de la palette pour en faire la couleur de dessin active.
- Faites glisser n'importe quelle couleur de la palette sur l'un des quatre emplacements de couleur
  favorite de la barre d'outils pour remplacer ce favori, ou sur un échantillon de couleur d'édition
  sous la barre d'outils pour définir cette couleur d'édition (annulable).
- Double-cliquez sur n'importe quelle couleur de la palette pour ouvrir un sélecteur de couleur pour
  cette entrée de palette RGB565.
- Faites glisser une couleur de la palette sur une autre couleur de la palette pour échanger les
  deux, une étape d'annulation.
- Avec `Shift` maintenu au moment d'appuyer, le glisser crée un dégradé à la place, comme dans
  l'éditeur Win32 : les couleurs entre les deux se fondent de la couleur glissée à celle sur
  laquelle elle est déposée, comme le fait `Appliquer le dégradé` de `De` à `À` ; une étape
  d'annulation.
- Déposez une couleur venant d'ailleurs sur une couleur de la palette pour lui donner cette couleur,
  une étape d'annulation : la couleur de dessin active (par exemple celle qu'a prise l'outil
  `Pipette`), une couleur d'édition ou une couleur dynamique.
- Les cases de couleur de la palette et les contrôles `De`/`À` sont affichés de `1` à `64`.
- `Ctrl+drag` (`Cmd+drag` sur macOS) à travers les couleurs définit `De` et `À` (avec `Shift` dans
  l'autre sens), voir "Dégr." dans "Outils de dessin".
- Utilisez `De`, `À` et `Appliquer le dégradé` pour remplir une plage de la palette en interpolant
  entre les couleurs des extrémités. Inverser `De` et `À` inverse la plage de palette générée. Les
  composantes RGB565 rouge, verte et bleue sont interpolées séparément et arrondies à la valeur la
  plus proche ; les deux couleurs des extrémités elles-mêmes ne sont jamais modifiées.
- Utilisez `Forme`, `Motif` et `Direction` pour contrôler l'outil de dessin `Dégr.` du canevas.
- Les modifications de couleurs de la palette et les remplissages en dégradé sont annulables par
  palette.
- Les modifications de couleur ou de nom de la palette marquent le projet comme modifié et sont
  enregistrées dans le fichier de projet.

Le moteur de rendu de frames actuel n'utilise pas encore ces palettes pour la lecture des rotations
de couleurs ni pour les aperçus de remplissage en dégradé en dehors de l'éditeur de palette.
L'édition des palettes est la base de stockage et d'interface pour ces prochaines étapes.
