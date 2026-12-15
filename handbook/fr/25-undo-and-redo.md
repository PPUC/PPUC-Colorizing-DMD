# Annuler et rétablir

Le menu `Édition` a deux paires :

- `Annuler` (`Ctrl/Cmd+Z`) et `Rétablir` (`Ctrl/Cmd+Shift+Z`, aussi `Ctrl+Y` sous Windows)
  parcourent tout le projet : `Annuler` reprend la modification la plus récente, quels que soient
  la frame, l'enregistrement ou le mode dans lesquels elle a été faite, comme le fait l'unique
  liste d'annulation de l'éditeur Win32. Quand elle appartient à une frame, l'éditeur va d'abord à
  cette frame (et, pour une modification de pixels, à son plan SD ou HD), afin que le changement
  soit visible. Répété, il remonte les modifications du projet dans l'ordre où elles ont été
  faites : après un collage dans une autre frame, par exemple, il annule le collage puis les
  modifications faites avant lui sur la frame d'où l'on a copié. `Rétablir` rétablit la
  modification annulée le plus récemment, où qu'elle soit. Un masque de comparaison, un
  arrière-plan, un sprite ou une palette n'est pas sélectionné pour cela ; sa modification est
  annulée là où elle se trouve.
- `Annuler ici` (`Ctrl/Cmd+Alt+Z`) et `Rétablir ici` (`Ctrl/Cmd+Alt+Shift+Z`) s'en tiennent à ce
  qui est affiché : les historiques du contexte d'édition courant (voir ci-dessous). Les
  modifications faites sur d'autres frames ou dans d'autres modes restent telles quelles, de sorte
  que le travail sur une frame peut être repris sans reprendre le travail fait depuis sur une
  autre.

Avant la version 3.99.43, `Ctrl/Cmd+Z` était `Annuler ici` et `Ctrl/Cmd+Alt+Z` l'annulation de
tout le projet. Les deux touches peuvent être attribuées à l'une ou l'autre entrée dans
`Réglages -> Raccourcis`.

Chaque objet modifié a son propre historique d'annulation/rétablissement. `Annuler ici` et
`Rétablir ici` agissent sur les historiques qui appartiennent au contexte d'édition courant ; une
nouvelle modification n'efface le rétablissement que dans l'historique où elle est enregistrée.

Historiques :

- Pixels de frame colorisée : par frame et par résolution SD/HD.
- Réglages de frame : par frame, pour les deux résolutions ensemble. Cet historique contient les
  modifications de l'ID du masque de comparaison, du mode forme, de l'ID d'arrière-plan, du
  déclencheur (déclencheur PUP, scène, replis monochromes) et de la durée de la frame, ainsi que
  ses `Créer HD` et `Retirer HD`.
- Masques de comparaison : par masque. Les frames qui partagent un masque partagent son
  historique.
- Masques dynamiques, couleurs dynamiques et ombres dynamiques : trois historiques séparés par
  frame. Ils appartiennent au plan sur lequel les données dynamiques sont éditées, qui est unique
  par projet (voir "Masques dynamiques") : un projet ordinaire n'a pas d'historiques pour les
  données dynamiques HD, qui ne peuvent pas être éditées.
- Masques d'arrière-plan : par frame et par résolution SD/HD.
- Images d'arrière-plan : par arrière-plan et par résolution SD/HD.
- Images de couleur des sprites : par sprite et par résolution SD/HD.
- HD du sprite : par sprite, pour les deux résolutions ensemble. Il contient `Créer le sprite HD`
  et `Retirer le sprite HD`.
- Couleurs de palette : par palette.
- Enregistrements : un historique pour le projet. Il contient la suppression de frames et l'ajout
  et la suppression de sprites, d'arrière-plans et de masques de comparaison.
- Couleurs d'édition et jeux de couleurs : un historique pour le projet. Il contient les
  modifications des couleurs d'édition (sélecteur, couleurs déposées, `Dyn > Édition`) et
  `Enregistrer`, `Charger`, le renommage et `Désactiver` des jeux de couleurs. Chaque étape
  restaure les couleurs d'édition et les jeux de couleurs dans leur ensemble, de sorte que
  l'annulation remet chaque octet en place.

Les historiques qu'utilisent `Annuler ici` et `Rétablir ici`, selon le contexte. L'historique des
enregistrements appartient à chacun d'eux :

1. `Éditer sprite` actif avec un sprite sélectionné : l'historique de l'image de couleur du sprite
   sélectionné pour la résolution active (son historique SD quand le sprite n'a pas de données
   HD), son historique HD du sprite et l'historique des couleurs d'édition.
2. `Masque` actif : le masque de comparaison attribué à la frame courante, les réglages de la
   frame courante et son historique des pixels pour la résolution active (un collage fonctionne
   aussi dans ce mode).
3. `Dynamique` actif : les historiques de masque dynamique, de couleurs dynamiques et d'ombres
   dynamiques de la frame courante et l'historique des couleurs d'édition.
4. `Arrière-plan` actif : l'historique du masque d'arrière-plan de la frame courante pour la
   résolution active, les réglages de la frame courante et son historique des pixels pour la
   résolution active.
5. Sinon : l'historique des pixels de la frame courante pour la résolution active, les réglages de
   la frame courante, la palette sélectionnée, les historiques de couleurs dynamiques et d'ombres
   dynamiques de la frame courante (les mêmes en mode SD et en mode HD), l'historique de l'image
   de l'arrière-plan sélectionné pour la résolution active et l'historique des couleurs d'édition.
   C'est le même, que la frame ou un arrière-plan soit en cours d'édition, de sorte qu'une copie
   `Frame -> fond` ou une importation d'image d'arrière-plan peut être annulée sans
   `Éditer le fond`.

Dans un contexte, `Annuler ici` annule la modification faite le plus récemment parmi tous les
historiques du contexte, quel que soit l'historique où elle se trouve. Par exemple, après une
modification de pixels de frame suivie d'une modification de palette, `Annuler ici` annule d'abord
la modification de palette, puis la modification de pixels. `Rétablir ici` réapplique la
modification annulée le plus récemment, de sorte qu'une annulation suivie d'un rétablissement ne
change rien et que des rétablissements répétés rejouent les modifications dans l'ordre où elles
ont été faites à l'origine. Une modification qui vient d'être rétablie compte à nouveau comme la
modification la plus récente.

Seuls les historiques du contexte courant participent. Les modifications faites dans d'autres
contextes, sur d'autres frames ou dans l'autre mode SD/HD restent dans leurs propres historiques
et sont ignorées ; passez dans ce contexte pour les annuler avec `Annuler ici`, ou utilisez
`Annuler`. Changer de frame, de mode SD/HD, de mode d'édition, ou d'arrière-plan ou de palette
sélectionnés met à jour la disponibilité de `Annuler ici` et `Rétablir ici`.

**Une action est une étape.** Une action qui modifie plusieurs frames, ou plusieurs types de
données, est annulée et rétablie dans son ensemble : le dessin sur plusieurs frames sélectionnées
(aussi en mode `Remplacer (jeu)`), le collage, `Copie automatique...`,
`Remplissage auto de défilement...`, une image ou un clip vidéo importé dans de nombreuses frames,
`Recolorer`, `Noir d'origine en noir`, `Retirer les zones dynamiques`,
`Attribuer le jeu dynamique`, `Édition > Dyn`, les réglages d'ombre dynamique et de jeu et les
réglages de frame sur plusieurs frames, et toute autre modification. Un seul `Annuler` reprend
toute l'action sur chaque frame, et un seul `Rétablir` la ramène ; la barre d'état indique combien
de changements l'étape contenait.

Chaque frame enregistre néanmoins sa part dans son propre historique (son historique de pixels du
plan sur lequel l'action a été faite ou, en mode `Dynamique`, son historique de masque
dynamique), de sorte que `Annuler` atteint l'action depuis n'importe laquelle des frames qu'elle a
modifiées avec `Annuler ici`, et que `Annuler` l'atteint comme la dernière modification. Une frame
modifiée à nouveau après l'action conserve cette modification ultérieure : `Annuler` de l'action
laisse alors la part de cette frame telle quelle, et celle-ci est annulée plus tard avec les
propres étapes de la frame, après la modification ultérieure. Rien de ce qui a été fait après
l'action n'est jamais annulé avec elle. La sélection elle-même ne fait pas partie de
l'annulation ; elle a ses propres `Annuler la sélection` et `Rétablir la sélection` (voir
"Sélection").

`Rétablir ici` est l'exception : après qu'une action sur plusieurs frames a été annulée, il ne
ramène l'action que sur ce qui est affiché, la frame (et le mode) du contexte courant. Les parts
des autres frames restent annulées et forment toujours une seule étape : `Rétablir` les ramène
ensemble, et la barre d'état indique combien il en reste. Par exemple, pour ne garder un
rectangle tracé sur cinq frames sélectionnées que sur deux d'entre elles : `Annuler` le
rectangle, puis `Rétablir ici` sur chacune des deux.

Annuler `Créer HD` retire à nouveau la frame HD et restaure les données HD que les options de la
boîte de dialogue avaient écrasées : le masque d'arrière-plan HD de la frame et l'image HD de
l'arrière-plan qui était attribué à ce moment (ou son absence). Annuler `Retirer HD`
restaure les pixels HD qui avaient été retirés. Annuler et Rétablir ces deux actions ramènent le
canevas en SD quand la frame courante se retrouve sans données HD ; Rétablir `Créer HD` ne passe
pas en HD de lui-même. Il en va de même pour `Créer le sprite HD` et `Retirer le sprite HD`, qui
restaurent le masque HD et les couleurs HD du sprite.

Les historiques sont abandonnés quand les données auxquelles ils se rapportent sont remplacées
dans leur ensemble :

- L'ouverture d'un projet abandonne tous les historiques.
- L'ajout et la suppression d'enregistrements abandonnent les historiques qui nomment un
  enregistrement renuméroté, voir ci-dessous.
- `Retirer HD` abandonne l'historique des pixels HD de la frame.
- `Créer HD` abandonne l'historique des pixels HD de la frame. Chaque élément lié qui est
  agrandi dans la boîte de dialogue abandonne aussi son historique HD : le masque d'arrière-plan
  de la frame et l'image de l'arrière-plan attribué. Les historiques dynamiques ne sont pas
  touchés.
- `Créer le sprite HD` et `Retirer le sprite HD` abandonnent l'historique de l'image de couleur HD
  du sprite.
- Annuler ou rétablir l'une de ces quatre actions abandonne à nouveau les mêmes historiques, car
  les données HD sont remplacées dans leur ensemble dans les deux sens. Les modifications de
  pixels faites entre-temps sur les données HD ne peuvent donc plus être annulées séparément
  ensuite.
- `Capturer` d'un sprite abandonne les historiques des images de couleur SD et HD du sprite. La
  capture elle-même est une seule étape annulable (voir "Sprites" ci-dessous).

Tous les autres historiques restent disponibles. Importer une image dans un arrière-plan et
copier une frame vers un arrière-plan sont des modifications annulables ordinaires et
n'abandonnent aucun historique.

Ajout et suppression d'enregistrements :

- L'annulation remet exactement ce qui était là : les enregistrements avec leur contenu, leurs
  numéros, les références des frames (emplacements de sprite à leurs anciennes places,
  attributions d'arrière-plan et de masque), les sections, les tables de sprites et les noms de
  masques du `.cRP`, et les palettes importées. Annuler un ajout retire à nouveau l'enregistrement
  et l'enlève aux frames qui l'ont reçu entre-temps ; Rétablir le ramène avec ces attributions et
  avec ce qui a été modifié dessus.
- Rétablir une suppression supprime les enregistrements tels qu'ils sont alors, de sorte que les
  modifications qui leur ont été apportées après l'annulation ne sont pas perdues si la
  suppression est à nouveau annulée.
- Ces opérations sont annulées dans l'ordre inverse de celui où elles ont été faites, quel que
  soit le contexte : elles se trouvent toutes dans l'unique historique des enregistrements.
- L'ajout des frames d'un dump est une telle opération : Annuler retire exactement les frames
  ajoutées, Rétablir les ajoute à nouveau à la fin avec ce qui a été modifié dessus entre-temps.
  La suppression de frames identiques est une suppression de frames comme une autre.
- Les autres historiques désignent les enregistrements par leur numéro. Chaque fois que l'une de
  ces opérations s'exécute (quand elle est faite, annulée ou rétablie), tout historique qui nomme
  un enregistrement dont le numéro change ou qui apparaît ou disparaît est abandonné, afin
  qu'aucune modification ne puisse jamais être annulée sur un autre enregistrement que celui sur
  lequel elle a été faite :
  - frames : les historiques des frames supprimées et de toutes les frames situées après la
    première frame supprimée (pixels, réglages, masque dynamique, couleurs et ombres, masque
    d'arrière-plan). Les historiques des frames situées avant elle restent ;
  - un sprite : les historiques d'image de couleur et HD de ce sprite et de tous les sprites
    situés après lui ;
  - un arrière-plan : les historiques d'image de cet arrière-plan et de tous ceux situés après
    lui, ainsi que l'historique des réglages de chaque frame qui contient une attribution
    d'arrière-plan à l'un d'eux ou un `Créer HD` qui a agrandi l'un d'eux ;
  - un masque de comparaison : les historiques de ce masque et de tous ceux situés après lui,
    ainsi que l'historique des réglages de chaque frame qui contient une attribution de l'un
    d'eux ;
  - l'historique des réglages de chaque frame qui a perdu son masque ou son arrière-plan du fait
    de la suppression.
  Un historique abandonné par une suppression reste abandonné quand la suppression est annulée.
  Une modification faite entre une opération et son annulation sur un enregistrement dont le
  numéro a changé ne peut donc plus être annulée seule ensuite ; la modification elle-même reste.
- Un enregistrement supprimé est conservé par l'historique jusqu'à ce que l'historique soit
  abandonné (ouverture d'un projet) ou que l'étape ne puisse plus être rétablie. Rien n'est copié
  pour cela ; la mémoire des frames supprimées n'est simplement pas libérée avant. Une frame
  supprimée contient ce qu'elle contenait dans le projet (ses images originale et colorisée et
  toutes les autres parties qui ont été modifiées), typiquement de 12 à 45 Ko.
- Les étapes d'ajout et de suppression conservent au plus 1 Go d'enregistrements supprimés. Quand
  une étape dépasse cette limite, les étapes d'ajout et de suppression les plus anciennes sont
  abandonnées (jamais celle qui vient d'être faite, quelle que soit sa taille) : elles ne peuvent
  plus être annulées, et la barre d'état l'indique après le résultat de l'étape, par exemple
  `3000 frame(s) supprimée(s), il en reste 2 (l'annulation garde au plus 1024 Mo
  d'enregistrements supprimés : les 1 plus anciennes étapes d'ajout ou de suppression ne peuvent
  plus être annulées)`. Les étapes restantes s'annulent exactement comme avant. Les autres
  historiques ne conservent que les modifications et ne sont pas limités.

Quand une modification ne peut pas être annulée ou rétablie parce qu'elle ne correspond plus au
projet (elle lève une exception), le projet reste tel qu'il était, l'étape reste à sa place dans
son historique, et la barre d'état indique
`Échec de l'annulation, l'étape reste dans l'historique : <raison>`. En particulier, une
suppression dont l'annulation échoue reste annulable : elle n'est pas abandonnée, et ne devient
donc jamais définitive de cette façon.

Également annulables : l'attribution, le retrait et les limites des emplacements de sprite et les
réglages de rotation de couleurs (dans l'historique de chaque frame qu'ils modifient, une étape
pour tous), la capture de sprite (une étape dans l'historique de la frame sur laquelle elle a été
faite : l'image du sprite, la zone de détection `0`, la frame source et l'emplacement de la frame
ensemble), les zones de détection de sprite et les noms de sprite (dans l'historique du sprite
sélectionné, que l'annulation atteint tant que ce sprite est sélectionné).

Non annulables : les noms de palette et le mode de couleur de dessin (un réglage, voir "Modes de
couleur de dessin").
Les boîtes `Longueur` et `Délai` de rotation comptent une valeur saisie comme une seule
modification quand elle est confirmée (Enter ou en quittant la boîte) ; chaque clic sur une flèche
est une modification à part entière.
