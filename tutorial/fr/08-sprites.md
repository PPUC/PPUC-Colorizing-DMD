# Sprites

## À quoi sert un sprite

Un masque de comparaison et une zone dynamique gèrent un contenu qui change à un seul endroit. Un
sprite gère un objet qui se déplace : une bille, un personnage qui traverse l'écran, les chiffres
d'un score dans une police propre. libserum cherche l'image du sprite dans chaque frame, dans des
limites que vous fixez, et la dessine dans les couleurs que vous lui avez données partout où il
la trouve.

Un sprite a un original (les nuances par lesquelles il est trouvé) et des couleurs, et il existe
une seule fois dans le projet. Les frames l'utilisent par leurs emplacements de sprite : chaque
emplacement nomme un sprite et la zone de la frame où il est cherché.

## Capturer un sprite

1. Allez à une frame où l'objet est coloré comme vous le voulez.
2. Dans la section `Sprites de la frame` de l'Inspecteur, choisissez un emplacement dans le
   sélecteur d'emplacement (un emplacement vide pour un nouveau sprite) et appuyez sur
   `Sél. capture`. Peignez sur l'objet sur
   la frame originale avec les outils de dessin ; `Shift` efface. Seuls les pixels sélectionnés
   deviennent le sprite.
3. Appuyez sur `Capturer`. `Créer un nouveau` demande un nom et crée un nouveau sprite à partir
   des pixels sélectionnés, avec leurs couleurs, attribué à la frame courante.

Sans sélection de capture, `Capturer` prend le rectangle de l'emplacement sélectionné, et les
pixels originaux noirs deviennent transparents.

Un sprite est trouvé par une rangée d'au moins quatre pixels voisins. L'éditeur avertit quand un
sprite n'en a aucune.

## Le placer sur des frames

- Sélectionnez les frames et le sprite, et appuyez sur `Attribuer`. Chaque frame reçoit le sprite
  dans un emplacement.
- Les limites de l'emplacement (`X min` à `Y max`) restreignent l'endroit où le sprite est
  cherché. Des limites plus petites le trouvent plus vite et évitent les fausses détections.
- `Monter` et `Descendre` ordonnent les emplacements : là où des sprites se chevauchent, le
  dernier est dessiné par-dessus.
- `Retirer` enlève le sprite des frames sélectionnées.

Pour les dix chiffres d'un score : capturez les chiffres en dix sprites, configurez l'emplacement
d'une position de chiffre (ses limites) sur une frame, sélectionnez les neuf autres chiffres dans
la liste des sprites et appuyez sur `Attribuer`. Recommencez pour la position suivante du score.

Restez sous 32 sprites par frame. Une frame peut en contenir davantage, mais chaque sprite coûte
du temps à libserum sur chaque frame.

## L'éditeur de sprites

`Éditer sprite` ouvre le sprite sélectionné sur le canevas : ses couleurs en haut, son original en
bas. Peignez-y ses couleurs comme sur une frame. Dans la section `Sprite` :

- les zones de détection (`Voir zones dét.`) sont les parties du sprite que libserum recherche ;
  faites-en glisser une dans l'éditeur de sprites pour la définir ;
- le `Mode forme` trouve le sprite par sa forme plutôt que par ses nuances ;
- un sprite peut avoir ses propres jeux dynamiques : avec `Dynamique` actif, les traits placent
  des pixels du sprite dans le jeu choisi dans `Jeu`, et ces pixels prennent la couleur du jeu
  pour la nuance de la frame en dessous ;
- `Retour à la frame` (ou à nouveau `Éditer sprite`) revient à la frame.

`Voir les sprites` dans la section `Frame` et `Contour des sprites` montrent où les sprites sont
trouvés sur le canevas.

Manuel : "Sprites".
