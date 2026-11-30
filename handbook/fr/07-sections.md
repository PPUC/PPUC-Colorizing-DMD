# Sections

Les listes d'éléments à gauche (`Masques de comparaison`, `Arrière-plans`, `Sprites`) et
l'Inspecteur à droite (`Actions rapides`, `Frame`, `Masque de comparaison`, `Arrière-plan`,
`Sprite`, `Jeux dynamiques`, `Palette`, `Rotations de couleurs`, `Jeux de couleurs`, et `Équipe`
dans un projet d'équipe) sont des sections placées les unes sous les autres, chacune avec un
en-tête qui l'ouvre et la ferme (un clic sur l'en-tête). Plusieurs peuvent être ouvertes à la
fois : les sections ouvertes se partagent la hauteur de leur colonne (une seule en prend toute la
hauteur, deux environ la moitié chacune au départ), chacune faisant défiler son propre contenu là
où il ne tient pas, et les en-têtes des sections fermées restent visibles. Sous une section
ouverte suivie plus bas d'une autre section ouverte se trouve une fine poignée : la faire glisser
déplace la limite entre les deux (les autres gardent leur taille, et une section garde au moins
40 pixels de haut) ; un double clic sur une poignée redonne à toutes les sections ouvertes la même
part. Les sections ouvertes, et leurs parts, sont conservées pour le prochain démarrage ; au
départ, `Masques de comparaison` et `Frame` sont ouvertes.

La molette de la souris fait défiler le contenu d'une section même au-dessus d'une liste
déroulante, d'un champ numérique ou d'un curseur : leurs valeurs ne changent avec la molette
qu'après un clic dedans (quand ils ont le focus clavier), si bien que faire défiler une section
ne modifie pas ses réglages par accident.

## Organiser les sections

Chaque colonne peut être organisée selon vos besoins, et l'organisation est conservée pour le
prochain démarrage :

- Faites glisser l'en-tête d'une section vers le haut ou le bas pour déplacer la section ; une
  ligne indique où elle va. Le glissement ne l'ouvre ni ne la ferme.
- Un clic droit sur un en-tête propose `Monter` et `Descendre` (au-delà des sections affichées),
  `Masquer ...` pour une section facultative, `Afficher ...` pour chaque section que vous avez
  masquée, et `Rétablir les sections` (l'ordre initial, toutes les sections affichées).
- Sont facultatives les sections que toutes les colorisations n'utilisent pas : à gauche
  `Scènes` et `Effets lumineux`, à droite `Actions rapides`, `Rotations de couleurs`,
  `Jeux de couleurs`, `Lignes d'aide`, `Lumières de haut-parleur` et `Effet lumineux`. Une
  section masquée reste masquée quoi qu'affiche le canevas ; son contenu ne change pas.

Un en-tête peut afficher une cloche avec un nombre : quelque chose attend dans cette section (dans
la section `Équipe`, les modifications partagées des partenaires à fusionner).

L'éditeur masque aussi, de lui-même, les sections dont le canevas affiché n'a pas l'usage (voir
les modes du canevas) ; une section s'affiche quand ni vous ni l'éditeur ne la masquez.

Les deux colonnes peuvent être élargies ou rétrécies en faisant glisser leur bord à côté du
canevas ; les largeurs sont conservées pour le prochain démarrage.

## Actions rapides

La section `Actions rapides`, en haut de la colonne de droite, présente sous forme de boutons les
entrées de menu que vous utilisez le plus, pour qu'elles restent visibles pendant que vous
travaillez dans les autres sections. Laissez-la ouverte à côté d'elles ; elle prend peu de place.

- Un bouton exécute son entrée de menu comme le fait le menu, et il est activé quand l'entrée
  l'est. Son info-bulle indique ce que fait l'entrée et son raccourci.
- `Choisir...` liste les entrées de menu (celles que liste `Réglages -> Raccourcis`) avec une
  case à cocher chacune ; celles qui sont cochées sont affichées, deux par ligne, dans l'ordre de
  la liste. `Restaurer les valeurs par défaut` coche de nouveau le choix initial.
- Deux entrées de la liste sont des groupes : `Ombre à côté de la sélection` et
  `Agrandir la sélection` avec toutes leurs directions, affichés comme un carré de boutons de
  direction (`↖` à `↘`) avec `Stern` (les quatre côtés sans les coins) au milieu et
  `Tout autour` en dessous, de sorte que plusieurs directions ne coûtent qu'un clic chacune.
- Au départ, elle affiche les directions d'ombre, `Attribuer le jeu dynamique`,
  `Retirer les zones dynamiques`, `Ne rien sélectionner` et `Inverser la sélection`.
- Le choix appartient à l'éditeur, pas à un projet : il est conservé pour tous les projets et
  pour le prochain démarrage.
