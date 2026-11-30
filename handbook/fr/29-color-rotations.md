# Rotations de couleurs

Les projets `.cROM` modernes stockent quatre emplacements de rotation de couleurs par frame et par
résolution SD/HD. Chaque emplacement contient une longueur, un délai en millisecondes et jusqu'à 62
couleurs RGB565.

La rubrique `Rotations de couleurs` de l'Inspecteur modifie les emplacements de rotation de la frame
active pour le mode SD/HD courant :

- `Empl.` choisit l'un des quatre emplacements de rotation.
- `Longueur` définit le nombre de couleurs actives dans cet emplacement. Une longueur de `0`
  désactive l'emplacement.
- `Délai` définit les millisecondes entre deux pas de rotation.
- La grille de couleurs montre toutes les couleurs de l'emplacement sélectionné à la fois. Un clic
  sur une couleur active ouvre un sélecteur de couleur ; les couleurs au-delà de la longueur active
  restent visibles mais désactivées.
- Faites glisser une couleur active sur une autre pour échanger les deux, par exemple pour changer
  l'ordre dans lequel la rotation les parcourt. Chaque frame sélectionnée dont l'emplacement
  contient les deux couleurs échange ses propres deux couleurs.
- Avec `Shift` maintenu au moment d'appuyer, le glisser crée un dégradé à la place (Win32) : les
  couleurs entre les deux se fondent de la couleur glissée à celle sur laquelle elle est déposée.
  Chaque frame sélectionnée dont l'emplacement contient les deux couleurs fait le dégradé entre ses
  propres deux couleurs.
- `Vider l'empl.` remet l'emplacement sélectionné entièrement à zéro.
- Sous les couleurs, une ligne indique combien de pixels colorés de la frame l'emplacement
  sélectionné fait tourner, par exemple
  `288 des 2102 pixels colorés de la frame ont une couleur de cet emplacement et tournent`, ou
  qu'aucun pixel n'a l'une de ses couleurs. Une rotation ne fait tourner que les pixels dont la
  couleur est exactement l'une des couleurs de l'emplacement. Une frame dessinée avec une palette
  modifiée ensuite (une autre rampe, d'autres couleurs) garde les anciennes couleurs, alors qu'un
  emplacement rempli à partir de la palette a les nouvelles ; alors peu de pixels, voire aucun,
  tournent, et redessiner avec la palette telle qu'elle est maintenant aide.

Les modifications de longueur, de délai, de couleurs de la grille et les vidages s'appliquent à
toutes les frames sélectionnées. Les données de rotation sont chargées depuis le `.cROM` et y sont
enregistrées. Le canevas statique montre les données de frame sans rotation ; la lecture applique un
aperçu de la rotation propre à l'éditeur.

Quels pixels une rotation fait tourner, au runtime et dans l'aperçu :

- Un pixel d'arrière-plan, statique ou de sprite dont la couleur figure dans un emplacement prend à
  chaque pas la couleur située autant de places plus loin dans l'emplacement. Une couleur qui figure
  plusieurs fois appartient au premier emplacement, et à la première place de celui-ci, qui la
  contient.
- **Le contenu dynamique ne tourne pas** : un pixel coloré par le jeu de couleurs d'une zone
  dynamique garde sa couleur même si une rotation contient cette couleur. Des chiffres de score
  blancs sur un arrière-plan dont les étoiles tournent en passant par le blanc restent blancs.
- **Une ombre dynamique ne tourne pas** non plus, quoi qu'elle couvre et quelle que soit sa couleur.
- Les pixels dynamiques d'un sprite tournent, comme le reste du sprite. C'est ce que fait libserum
  (`Colorize_Spritev2`).

L'aperçu de l'éditeur suit ces règles pixel par pixel ; un test automatisé fait avancer la rotation
de libserum et compare (voir "Testing Checklist"). Son minutage est celui de l'éditeur : chaque
emplacement avance à son délai à partir du moment où la lecture démarre, alors que libserum garde
une horloge par emplacement qui continue d'une frame à l'autre.
