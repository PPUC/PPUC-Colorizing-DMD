# Lecture

La barre d'outils du haut contient des commandes de lecture propres à l'éditeur :

- `Lire` avance dans la liste des frames actuellement visible.
- `Pause` arrête la lecture.
- `Boucle` reprend à la première frame visible après la dernière frame visible.
- `Rester` maintient `Lire` sur la frame courante : la frame ne change pas, tandis que ses
  rotations de couleurs et sa scène d'arrière-plan tournent, pour les regarder ou pour dessiner
  pendant qu'elles bougent. Activé pendant la lecture, la lecture continue dans l'autre mode.
- `Durée fixe` affiche chaque frame pendant l'intervalle indiqué à côté ; décoché (par défaut),
  chaque frame est lue pendant sa propre durée (`Durée` dans la section Frame).
- Le champ d'intervalle règle l'intervalle d'avance de secours entre les frames, en millisecondes.

La lecture respecte le filtre de frames actuel de l'onglet `Frames` à gauche. Quand `Durée fixe`
est décoché, les frames dont la durée manque, est nulle ou anormalement grande utilisent
l'intervalle de secours.

Pendant la lecture, l'aperçu central fait avancer les emplacements de rotation de couleurs de la
frame affichée selon le délai enregistré de chaque emplacement, compté depuis le début de la
lecture. Les pixels qui tournent suivent libserum, voir "Rotations de couleurs". La scène
d'arrière-plan qu'une frame démarre est jouée de la même façon à travers son masque
d'arrière-plan (voir "Arrière-plans"). Il s'agit d'un aperçu de l'éditeur ; libserum reste la
référence au runtime, et c'est sa propre rotation, avec sa propre horloge, que montre la lecture
dans la vue Runtime.

Avec la vue Runtime activée, la lecture est assurée par libserum : les frames lui sont transmises
dans l'ordre de la liste, avec les mêmes durées, libserum fait tourner les couleurs et identifie
chaque frame comme il le ferait sur une machine, ce qui dépend des frames qui la précèdent. Les
scènes que les frames démarrent sont jouées, les scènes d'arrière-plan derrière les frames aussi.
Avec `Rester`, libserum ne reçoit que la frame courante et joue ses rotations et sa scène. Voir
"Vue Runtime".

La temporisation des rotations n'est pas une préférence visuelle. Le délai par emplacement
enregistré dans le projet régit à la fois le comportement au runtime et la lecture dans
l'éditeur ; une future interface d'édition des rotations doit donc garder les modifications de
temporisation explicites et doit être validée par rapport au comportement de lecture de libserum.
