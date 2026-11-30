# Distinguer les frames

## Le problème

libserum identifie une frame par un hash de son original. Une frame qui affiche un score de
1,250,000 et la même frame avec 1,260,000 sont pour lui deux frames différentes. Un jeu affiche
des millions de scores ; aucun projet ne pourrait contenir une frame pour chacun.

## Masques de comparaison

Un masque de comparaison cache des pixels à la comparaison. libserum ne compare alors que les
pixels que le masque laisse ouverts. Cachez le score, et chaque frame avec cette image est
trouvée, quel que soit le score qu'elle affiche. Une seule frame colorisée vaut pour toutes.

Un masque est partagé : de nombreuses frames peuvent utiliser le même. Les masques sont magenta
partout où l'éditeur les affiche.

## Créer et utiliser un masque

1. Dans la liste `Masques de comparaison` de la barre latérale gauche, appuyez sur `Nouveau` : un
   masque vide.
2. Sélectionnez la frame (ou les frames) à laquelle le masque est destiné et appuyez sur
   `Attribuer masque` dans la section `Masque de comparaison` de l'Inspecteur. Un masque glissé
   de la liste sur le canevas fait de même.
3. Appuyez sur `Masque` dans la barre d'outils (ou sur `Éditer masque`). Le masque s'affiche
   par-dessus la frame originale.
4. Peignez sur la frame originale avec n'importe quel outil : les pixels peints sont cachés.
   `Shift` efface. Couvrez toute la zone du score, y compris les chiffres qu'il pourrait
   afficher, pas seulement ceux qu'il affiche maintenant.
5. Appuyez à nouveau sur `Masque` pour revenir à la peinture des couleurs.

Les images des masques dans la barre latérale montrent l'original de la frame courante sous
chaque masque. Le masque qui convient à une nouvelle frame s'y trouve facilement.

## Frames identiques

La partie inférieure de la section `Masque de comparaison` répond à la question pour laquelle les
masques sont faits : quelles frames libserum ne peut-il pas distinguer ?

- `Frames identiques : N` compte les frames identiques à la frame courante sous son masque. La
  bande de frames les entoure en vert, et `Ctrl/Cmd+Left` et `Ctrl/Cmd+Right` les parcourent.
- `Supprimer identiques à la courante...` supprime ces frames : avec le masque, elles ne sont
  plus nécessaires, puisque la frame courante vaut pour elles.
- `Supprimer tous les doublons...` fait cela pour tout le projet.

La démarche habituelle : peindre un masque, regarder les frames identiques, les supprimer. Un
dump de milliers de frames de score se réduit aux quelques images réellement différentes.

## Trop ou trop peu

- Un masque qui cache trop peu laisse des frames qui ne correspondent jamais : le score affiche
  un chiffre hors de la zone cachée.
- Un masque qui cache trop rend identiques des images différentes : libserum affiche l'une des
  frames pour toutes. Vérifiez les frames identiques avant de les supprimer.

## Mode forme

`Forme` dans la section `Masque de comparaison` propose le `Mode forme` : les frames sont
comparées selon la forme de ce qui est allumé, et non selon ses nuances. Pour des images que le
jeu affiche avec plusieurs luminosités, un fondu ou un texte qui clignote, une seule frame vaut
alors pour toutes.

## Les pixels cachés ont quand même besoin de couleurs

Un masque décide quelles frames correspondent. Il ne colore pas les pixels qu'il cache : sous le
masque, la frame affiche toujours sa propre image colorée, avec le score de la frame que vous
avez peinte. Le chapitre suivant colore ce qui change.

Manuel : "Masques de comparaison", "Frames identiques et pixels communs".
