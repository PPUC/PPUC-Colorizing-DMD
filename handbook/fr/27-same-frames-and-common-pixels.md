# Frames identiques et pixels communs

La partie inférieure de la section `Masque de comparaison` de l'Inspecteur. Elle répond à la
question pour laquelle on dessine un masque de comparaison : quelles frames le runtime ne peut pas
distinguer.

Deux frames sont "identiques" sous un masque de comparaison et un mode forme si leurs originaux ont
le même hash sous eux : sans les pixels que le masque couvre, et en mode forme avec chaque nuance
supérieure à 1 prise comme 1. C'est le hash par lequel libserum identifie les frames, donc
"identique" signifie exactement "le runtime identifie l'une comme l'autre". (L'éditeur Win32 compare
les pixels à la place ; les deux ne diffèrent que si deux images différentes ont le même CRC.)
Vérifié sur `afm_113b` avec libserum, avec une colorisation d'une seule frame : 45 combinaisons de
frame, masque et mode forme, la même liste de frames à chaque fois.

- `Frames identiques : N` est le nombre de frames identiques à la frame courante sous son propre
  masque et son propre mode forme. Il suit la frame, son `ID masque` et sa `Forme`, ainsi que chaque
  trait sur son masque. La liste à côté les énumère ; en choisir une mène à cette frame. À partir de
  10000, le libellé indique `>=10000` et la liste énumère les 10000 premières, comme dans l'éditeur
  Win32.
- La ligne d'état de la frame sous le canevas affiche le même nombre, `| N identique(s)`, où que
  soit la section : une fois qu'une frame est restée courante un moment (un défilement rapide des
  frames ne l'attend pas), ou immédiatement tant que la section est affichée.
- Tant que la section est affichée, les frames identiques sont entourées en vert dans la bande des
  frames, et la barre de défilement de la bande porte un repère vert à l'endroit où chacune se
  trouve dans le projet, de sorte qu'on peut faire défiler jusqu'à une partie contenant des frames
  identiques. Une frame que le filtre masque n'est pas marquée.
- `Ctrl/Cmd+Left` et `Ctrl/Cmd+Right` font défiler la bande jusqu'à la frame identique précédente et
  suivante et l'entourent plus fortement, depuis la bande ou le canevas. La frame courante et la
  sélection restent, de sorte que le canevas garde la frame dont le masque est dessiné pendant qu'on
  parcourt les frames identiques, par exemple avant `Supprimer identiques à la courante...`. Les
  touches peuvent être maintenues enfoncées. Aller à une autre frame repart de cette frame.
- `Actualiser la liste` compte les frames identiques de la frame courante sans masque et pour chaque
  masque du projet, chacune sous la forme `full comparison / shape N`. Cela aide à choisir un
  masque. La liste est vidée quand la frame ou quoi que ce soit dont dépend la comparaison change.
- `Supprimer identiques à la courante...` supprime les frames identiques à la frame courante.
- `Supprimer identiques à la sélection...` le fait pour chaque frame sélectionnée, chacune sous son
  propre masque et son propre mode forme.
- `Supprimer tous les doublons...` le fait pour chaque frame du projet, à partir de la première
  frame.
- `Garder les frames sélectionnées` : aucune des trois suppressions ne supprime une frame
  sélectionnée.

Les trois suppressions fonctionnent comme dans l'éditeur Win32 : les frames sont prises dans l'ordre
croissant, chacune qui est encore là retire toutes les autres frames qui lui sont identiques, et une
frame qui a été retirée ne retire rien. "Identique" n'est pas symétrique quand les frames ont des
masques différents, donc une frame peut en retirer une précédente. Au moins une frame reste
toujours. Chaque suppression demande d'abord confirmation, en nommant les frames, et constitue une
seule étape pour `Annuler`, comme toute suppression de frames (voir "Ajouter et supprimer des
enregistrements"). Contrairement à l'éditeur Win32, une suppression n'est pas limitée aux 10000
premières frames identiques d'une frame.

- `Repérer commun` marque en jaune, sur la région originale/de référence, les pixels dans lesquels
  les originaux des frames sélectionnées diffèrent. Avec moins de deux frames sélectionnées, rien
  n'est marqué. Le marquage suit la sélection.
- `« Repérer commun » marque` choisit quels pixels : `Pixels différents` (par défaut) ou
  `Pixels communs`, les pixels dans lesquels tous les originaux sélectionnés sont identiques, comme
  l'éditeur Win32 les teinte. Le choix est conservé pour tous les projets. `Commun -> masque` n'en
  dépend pas.
- `Commun -> masque` fait couvrir au masque de comparaison de la frame courante exactement ces
  pixels, en remplaçant ce que contenait le masque. Il faut au moins deux frames sélectionnées et un
  masque attribué à la frame courante ; `Repérer commun` n'a pas besoin d'être activé. Le bouton
  `Masque` est activé, et l'étape s'annule avec `Annuler` comme un trait sur le masque. Le masque
  est partagé : chaque frame qui l'utilise est comparée avec lui, et la barre d'état indique combien
  le font.

- `Commun -> nouveau masque` fait la même chose avec un nouveau masque : il ajoute un masque de
  comparaison qui couvre exactement ces pixels et l'attribue à toutes les frames sélectionnées,
  quels que soient leurs masques. Il faut au moins deux frames sélectionnées et aucun masque sur la
  frame courante. C'est une seule étape pour `Annuler`, qui retire le masque et rend aux frames les
  masques qu'elles avaient. Le nouveau masque est sélectionné et affiché.

  Un usage typique : sélectionnez les frames qui montrent la même scène avec un score qui change et
  appuyez sur `Commun -> nouveau masque`. `Frames identiques` les compte alors, et
  `Supprimer identiques à la courante...` en laisse une. (Avec `Commun -> masque`, il faut pour cela
  d'abord un masque ajouté avec `Nouveau` dans la section `Masques de comparaison` et attribué aux
  frames avec `ID masque`.)

- `Frames utilisant` énumère les frames auxquelles le masque choisi est attribué, ou aucun masque ;
  les entrées indiquent combien il y en a. Un clic sur une frame y mène. `Les sélectionner` les
  sélectionne dans la liste des frames.

Une frame que le filtre de frames masque ne peut pas être atteinte ni sélectionnée ; la barre d'état
l'indique.

Les frames identiques ne sont calculées que tant que la section `Masque de comparaison` est
affichée. La première question sur un masque lit chaque original une fois (une fraction de seconde
pour quelques milliers de frames) ; ensuite, les réponses sont conservées jusqu'à ce qu'un original,
un masque ou une attribution change. `Actualiser la liste` le fait pour chaque masque et peut
prendre des secondes dans un grand projet avec de nombreux masques.
