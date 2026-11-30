# Lignes d'aide

Les lignes d'aide sont des lignes horizontales et verticales nommées au-dessus du canevas, pour
aligner des éléments sur plusieurs frames et pour mesurer : la ligne de base d'un score, la
colonne dans laquelle roule une bille, le bord d'un logo. Elles sont les mêmes sur chaque frame et
appartiennent au projet : enregistrées dans son fichier de projet, invisibles pour libserum et pour
une machine.

La section `Lignes d'aide` de la barre latérale droite les liste :

- `Afficher les lignes` affiche les lignes cochées sur le canevas ou les masque toutes à la fois,
  sans changer leurs cases à cocher ; identique à `Affichage -> Afficher les lignes d'aide`
  (`Ctrl/Cmd+Shift+H`). L'éditeur conserve le réglage pour la prochaine fois.
- `Horizontale` et `Verticale` ajoutent une ligne. Elle commence à la rangée ou à la colonne que
  la souris a pointée en dernier sur le canevas (avant cela, le milieu de la frame), donc pointer
  un endroit puis ajouter une ligne la place là ; la fenêtre qui s'ouvre prend son nom, sa
  direction et sa position.
- La case à cocher d'une ligne l'affiche ou la masque sur le canevas.
- `Modifier` (ou un double clic) renomme ou déplace la ligne sélectionnée, `Supprimer` la retire.

Une ligne est donnée en pixels du plan qui était actif lors de son ajout (SD ou HD ; dans un
projet à un seul plan, ce plan) et se trouve sur la bordure avant ce pixel : une ligne horizontale
à 8 est le bord supérieur de la rangée 8, une ligne à 32 sur une frame de 32 rangées le bord
inférieur de la frame. Elle est dessinée en tirets vert clair au même endroit sur la frame
originale et sur les deux plans, à l'échelle de chacun, et dépasse un peu de la frame. Son nom est
écrit hors de la frame, pour que chaque pixel reste visible : à gauche d'une ligne horizontale,
au-dessus d'une ligne verticale. Tant que des lignes sont affichées, la frame laisse de la place
pour leurs noms à côté d'elle (elle est dessinée un peu plus petite) ; en zoom avant, là où la
frame remplit le canevas, un nom glisse le long de sa ligne et reste lisible au bord de la partie
visible ; une ligne sortie de la partie visible par défilement emporte son nom avec elle. Le pixel
sous la souris dans la barre d'état (voir "Canevas") donne les nombres à utiliser.

Une ligne peut être glissée à un autre endroit du canevas : saisissez-la par son nom ou par sa
partie hors de la frame (le pointeur de la souris devient une double flèche à cet endroit) ;
au-dessus de la frame, un clic peint comme d'habitude. Elle suit la souris de bordure de pixel en
bordure de pixel, la barre d'état montrant sa rangée ou sa colonne, et elle est déplacée quand le
bouton de la souris est relâché. `Esc` pendant le glisser la remet en place.

L'ajout, le déplacement, la modification, l'affichage, le masquage et la suppression de lignes
peuvent être annulés, dans un historique propre, et marquent le projet comme modifié. Afficher ou
masquer toutes les lignes à la fois est un réglage d'affichage, pas une modification du projet.
