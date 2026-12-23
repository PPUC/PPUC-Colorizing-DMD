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
  `Ouvrir dans sa propre fenêtre` et `Déplacer dans la fenêtre des sections` (voir plus bas),
  `Masquer ...` pour une section facultative, `Afficher ...` pour chaque section que vous avez masquée, et `Rétablir les sections` (l'ordre
  initial, toutes les sections affichées et dans la barre latérale).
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

## Des sections dans leur propre fenêtre

Une section peut quitter sa colonne pour une fenêtre à elle, par exemple sur un second écran :

- Faites glisser son en-tête hors de la fenêtre principale. Un aperçu indique où la fenêtre
  s'ouvrira ; elle s'ouvre là où vous relâchez. Quand la fenêtre principale remplit l'écran,
  faites un clic droit sur l'en-tête et choisissez `Ouvrir dans sa propre fenêtre`.
- Faites glisser l'en-tête, en haut de la fenêtre, pour déplacer la fenêtre, et un bord ou un coin
  pour la redimensionner. Une telle section est toujours ouverte.
- Pour remettre la section, faites glisser son en-tête sur la colonne d'où elle vient : la fenêtre
  devient translucide et une ligne indique où va la section. Le bouton de fermeture de l'en-tête,
  la fermeture de la fenêtre et `Remettre dans la barre latérale` (clic droit sur l'en-tête) la
  remettent à son ancienne place.
- `Affichage -> Remettre toutes les sections` remet toutes les sections des deux colonnes, y compris
  celles de la fenêtre des sections (voir plus bas).

Les raccourcis des menus, y compris l'annulation, fonctionnent dans ces fenêtres comme dans la
fenêtre principale. Une fenêtre se masque tant que le canevas affiché n'a pas l'usage de sa section,
et toutes se ferment avec la fenêtre principale. Le démarrage suivant les rouvre là où elles
étaient ; une fenêtre dont l'écran a disparu vient sur un écran présent. Sous macOS, elles sont
masquées tant qu'une autre application est active. Sous Linux avec Wayland, c'est le système qui
décide où une fenêtre s'ouvre, et une section se remet avec le bouton de fermeture ou le menu, pas
en la faisant glisser.

## La fenêtre des sections

`Affichage -> Fenêtre des sections` ouvre une seconde fenêtre vide, par exemple pour un autre écran,
où vous disposez côte à côte des sections des deux colonnes. C'est une fenêtre ordinaire avec la
barre de titre du système : la réduire emporte toutes ses sections, et la fenêtre principale reste
utilisable.

- Faites-y glisser l'en-tête d'une section, depuis une colonne ou depuis la fenêtre de la section,
  ou faites un clic droit sur l'en-tête et choisissez `Déplacer dans la fenêtre des sections`.
  Pendant le glissement, une grille et la place que prendra la section sont affichées.
- Une section reste où vous la mettez : elle est toujours ouverte, et aucune autre ne la déplace ni
  ne la redimensionne. Faites glisser son en-tête pour la déplacer sur la grille, un bord ou un coin
  pour la redimensionner, jusqu'à la section voisine.
- Les sections ne se chevauchent pas : une section déposée sur une autre va à la place libre la plus
  proche. Une section dont le canevas affiché n'a pas l'usage se masque mais garde sa place (le
  contour en tirets pendant le glissement) ; une section que vous masquez vous-même la libère.
- Quand la fenêtre est plus petite que son contenu, elle défile.
- Faites glisser un en-tête hors de la fenêtre pour donner à la section sa propre fenêtre, ou sur la
  colonne d'où elle vient pour l'y remettre ; le bouton de fermeture de l'en-tête et son menu
  contextuel le font aussi.
- Fermer la fenêtre, ou choisir de nouveau `Affichage -> Fenêtre des sections`, remet ses sections
  dans leurs colonnes. Rouverte, elle les reprend à leurs places.

Les raccourcis des menus fonctionnent aussi dans cette fenêtre. Elle se ferme avec la fenêtre
principale, et le démarrage suivant la rouvre avec ses sections, derrière la fenêtre principale là où
les deux se recouvrent. Sous Linux avec Wayland, utilisez le menu contextuel de l'en-tête pour
déplacer une section dans cette fenêtre ou la remettre dans sa colonne ; le glissement ne fonctionne
qu'à l'intérieur de la fenêtre.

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
