# Vérifier votre travail

Le canevas montre ce que vous éditez, avec des superpositions et des aides. Ce que voit un
joueur, c'est ce que libserum fait du projet. Deux outils montrent exactement cela.

## La vue Runtime

`Affichage -> Vue Runtime` (`Ctrl/Cmd+R`, ou `Runtime` dans la barre d'outils) affiche la frame
courante telle que libserum la rend : identifiée par son hash, avec son masque de comparaison, ses
zones dynamiques, ses sprites, son arrière-plan et ses rotations. L'édition est désactivée tant
qu'elle est active ; l'Inspecteur fonctionne toujours, et chaque modification s'affiche aussitôt.

Avec la vue Runtime active, `Lire` transmet les frames à libserum dans l'ordre de la bande, avec
leurs durées. Les scènes démarrent, les arrière-plans se jouent, et les frames sont identifiées
comme sur une machine.

## Le testeur de frames

`Affichage -> Testeur de frames...` (`Ctrl/Cmd+T`) transmet des frames à libserum avec tout le
projet chargé, comme le ferait une machine : les frames sélectionnées, ou toutes les frames d'un
dump (`Charger un dump...`). Utilisez un dump qui n'a pas servi à créer le projet, un nouvel
enregistrement du jeu, et le testeur montre ce qu'un joueur verra.

Le testeur affiche les images 128x32 et 256x64 de libserum avec la frame de ROM entre elles. La
ligne en dessous indique ce que libserum a fait : `identifiée comme frame N`, `non identifiée`,
une scène qui se joue, un déclencheur qu'il a signalé.

- `Suivante non identifiée` avance jusqu'à ce qu'une frame ne soit pas identifiée. C'est la frame
  qui manque à votre projet : une image que vous avez supprimée, un masque qui cache trop peu, un
  score hors de sa zone.
- `Vérifier le dump` liste les frames qui ne suivent pas la ROM ou ne sont pas identifiées. `Taguer
  la sélection` les met sur une liste à revoir : un tag par lequel vous pouvez filtrer la bande.
- `Chercher la frame` cherche une frame du projet dans le dump.
- `Montrer dans l'éditeur` va à la frame du projet qui a été identifiée, pour la corriger.

Parcourez un dump avec `Suivante non identifiée` jusqu'à ce qu'il atteigne la fin, et la
colorisation couvre ce que l'enregistrement a montré.

## La sortie DMD

Les couleurs sur un DMD ont un autre aspect que sur un moniteur. Avec un vrai afficheur branché,
`Affichage -> Sortie vers le DMD` (le bouton `DMD` à côté de `Runtime`) y affiche le canevas en
aperçu en direct : la frame que vous éditez, l'image de libserum dans la vue Runtime, ou la
dernière frame du testeur de frames.

Manuel : "Vue Runtime", "Testeur de frames", "Sortie DMD".
