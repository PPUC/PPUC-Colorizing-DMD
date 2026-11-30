# Arrière-plans et rotations de couleurs

## Arrière-plans

De nombreuses frames montrent quelque chose devant un espace vide et sombre : un texte, un
score, un personnage. Un arrière-plan remplit cet espace sombre avec une image : un champ
d'étoiles, un dégradé, un paysage. Il est stocké une seule fois et partagé par chaque frame qui
l'utilise.

Une frame n'affiche son arrière-plan que là où deux conditions sont réunies : son pixel original
est noir, et son masque d'arrière-plan laisse passer l'arrière-plan. Le masque est le moyen de
tenir l'arrière-plan à l'écart des endroits qui doivent rester noirs, l'intérieur d'une lettre
par exemple.

### En créer un

1. Allez à une frame dont l'image colorée est un bon point de départ, et appuyez sur `Nouveau`
   au-dessus de la liste `Arrière-plans` de la barre latérale gauche : un nouvel arrière-plan à
   partir de l'image de la frame courante.
   `Frame -> fond` dans la section `Fond de la frame` de l'Inspecteur copie plus tard une frame
   dans l'arrière-plan sélectionné.
2. `Éditer le fond` (ou un double clic sur l'arrière-plan dans la liste) affiche l'arrière-plan
   sur le canevas. Peignez-le avec les outils ordinaires, ou importez une image avec
   `Importer une image` dans la section `Arrière-plan`.
3. `Retour à la frame` (ou à nouveau `Éditer le fond`) revient à la frame.

### L'utiliser

1. Sélectionnez les frames et appuyez sur `Attribuer le fond`, ou faites glisser l'arrière-plan
   de la liste sur le canevas.
2. Appuyez sur `Arrière-plan` dans la barre d'outils. Le masque d'arrière-plan s'affiche en jaune
   sur la frame colorisée.
3. Peignez le masque là où l'arrière-plan peut apparaître ; `Shift` efface. `Remplir` prend sa
   zone dans l'image de la frame ; un clic dans une zone sombre masque donc exactement cette zone.
4. Appuyez à nouveau sur `Arrière-plan` pour revenir aux couleurs.

`Voir le fond` dans la section `Frame` affiche l'arrière-plan sur le canevas pendant que vous
peignez.

## Rotations de couleurs

Une rotation de couleurs fait défiler des couleurs pendant l'affichage d'une frame : un éclat qui
parcourt un logo, des flammes qui vacillent, des lumières qui se poursuivent. Chaque frame a
quatre emplacements de rotation. Un emplacement a une liste de couleurs et un délai ; à chaque
pas, chaque pixel dont la couleur figure dans la liste prend la couleur suivante de la liste.

### En créer une

1. Peignez la zone avec une suite de couleurs, par exemple un dégradé de la palette peint avec
   `Dégr.`.
2. Dans la section `Rotations de couleurs`, choisissez un `Empl.`, réglez sa `Longueur` (le
   nombre de couleurs) et son `Délai` en millisecondes.
3. Donnez à l'emplacement les mêmes couleurs dans le même ordre : cliquez sur les couleurs de la
   grille, ou faites `Shift`+glisser de la première à la dernière pour un dégradé.
4. Appuyez sur `Rester` à côté de `Lire` pour la regarder sur la frame courante.

Une rotation ne déplace que les pixels dont la couleur est exactement l'une des couleurs de
l'emplacement. La ligne sous la grille indique combien de pixels de la frame cela représente.
S'il n'y en a aucun, la frame a été peinte avec d'autres couleurs que celles de l'emplacement.

Le contenu dynamique ne tourne pas : un score dans une zone dynamique garde ses couleurs même
sur un arrière-plan en rotation.

Manuel : "Arrière-plans", "Rotations de couleurs", "Palettes", "Lecture".
