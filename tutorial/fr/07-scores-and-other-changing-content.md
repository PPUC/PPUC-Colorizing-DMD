# Scores et autres contenus changeants

## Zones dynamiques

Une zone dynamique colore ses pixels selon leur nuance, quoi qu'ils affichent. Chaque zone
appartient à un jeu dynamique : une couleur pour chaque nuance de l'original. libserum dessine
l'image colorée de la frame puis, dans les zones, donne à chaque pixel la couleur de son jeu pour
la nuance que la machine a envoyée.

Placez une zone là où le masque de comparaison cache le score, et le score est coloré quoi qu'il
affiche : le masque fait correspondre la frame, la zone colore ce qui change.

Les zones dynamiques ont un second usage : du pixel art coloré par un jeu se recolore rapidement,
car modifier les couleurs du jeu recolore chacun de ses pixels.

## Peindre des zones

1. Appuyez sur `Dynamique` dans la barre d'outils. Les zones sont entourées sur la frame
   colorisée et affichées sur l'originale : le jeu sélectionné en jaune, les autres en cyan. En
   zoom, chaque zone porte le numéro de son jeu.
2. Choisissez le jeu dans `Jeu dyn.` de la section `Jeux dynamiques`.
3. Peignez la zone avec les outils de dessin, sur l'une ou l'autre image. `Shift` efface.
   `Remplir` s'arrête aux autres zones : cliqué dans une zone, il remplit à nouveau cette zone
   seule ; cliqué en dehors, il remplit les pixels de cette couleur qui ne sont encore dans
   aucune zone.
4. Appuyez à nouveau sur `Dynamique` pour peindre des couleurs.

Le bouton droit de la souris peint aussi des zones, quel que soit le mode actif, comme dans
l'éditeur Win32. Si vous venez de l'éditeur Win32,
`Réglages -> Apparence -> Zones dynamiques` fait peindre des couleurs au bouton gauche tandis que
`Dynamique` ne fait qu'afficher les zones.

Les zones dynamiques vivent sur l'image en 128x32. En mode HD, `Dynamique` est désactivé ;
passez en SD pour les voir et les peindre.

## Les couleurs du jeu

La section `Jeux dynamiques` affiche une case pour chaque nuance du jeu sélectionné. Un clic ouvre
le sélecteur de couleur ; une couleur de palette glissée sur une case prend sa place. La
modification s'applique à chaque frame sélectionnée qui a des données dynamiques. `Shift`+glisser
de la case la plus sombre à la plus claire crée un dégradé.

`Édition > Dyn` sous la barre d'outils copie les couleurs d'édition dans le jeu, `Dyn > Édition`
fait l'inverse : mettez au point les couleurs avec `Remplacer (jeu)` sur la frame, puis
transmettez-les au jeu.

## Ombres

Un score sur une image chargée se lit mieux avec une ombre. Les boutons de direction `↖` à `↘`
de la section `Jeux dynamiques` projettent une ombre des pixels du jeu vers leurs voisins, dans
la `Couleur d'ombre`.

## Aides

- `Édition -> Attribuer le jeu dynamique` (`Alt+A`) place les pixels sélectionnés dans le jeu
  sélectionné.
- `Édition -> Retirer les zones dynamiques` (`Ctrl/Cmd+E`) les en retire.
- Copier et coller emportent les zones et les couleurs des jeux avec les pixels.

## Un score, pas à pas

1. Trouvez une frame avec un score, et sélectionnez toutes les frames qui montrent la même image
   avec d'autres scores.
2. Créez un masque de comparaison sur la zone du score et attribuez-le (chapitre précédent).
   Supprimez les frames identiques dont vous n'avez pas besoin.
3. Appuyez sur `Dynamique`, choisissez le jeu 0 et peignez une zone sur la même zone.
4. Donnez ses couleurs au jeu : un dégradé du sombre au clair dans la couleur du score.
5. Vérifiez dans la vue Runtime ou le testeur de frames que d'autres scores sont trouvés et
   colorés (voir "Vérifier votre travail").

Manuel : "Masques dynamiques", "Réglages".
