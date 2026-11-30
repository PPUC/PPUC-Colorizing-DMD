# Arrière-plans

L'application charge et enregistre les données d'arrière-plan des projets `.cROM` modernes.

Actuellement implémenté :

- Les données d'image d'arrière-plan SD et HD partagées sont conservées.
- Les ID d'arrière-plan par frame sont conservés.
- Les masques d'arrière-plan SD et HD par frame sont conservés.
- La ligne d'état du projet indique le nombre d'arrière-plans chargés.
- `ID d'arrière-plan` attribue l'arrière-plan partagé à toutes les frames sélectionnées qui ont
  des données d'arrière-plan. `Aucun` enregistre l'attribution historique sans arrière-plan.
- `Voir le fond` affiche la couche de l'arrière-plan attribué sur les pixels noirs de la frame
  originale, là où le masque d'arrière-plan SD/HD actif le permet.
  Le pixel original examiné est celui auquel appartient le pixel du plan : (x, y) en SD,
  (x/2, y/2) en HD, et (x, y) sur le plan unique d'un projet avec des frames originales en
  256x64 ou 192x64.
- Une frame qui démarre une scène d'arrière-plan (voir "Scènes et mise à l'échelle") montre à la
  place la première frame de la scène à travers son masque d'arrière-plan, fixe, pour que rien ne
  bouge pendant que vous dessinez ; en HD, elle est agrandie comme libserum l'agrandit lorsque la
  frame de la scène n'a pas d'image HD. Pendant que `Lire` tourne, la scène y est jouée, comme les
  rotations de couleurs : ses frames du groupe 1 l'une après l'autre, chacune pendant la durée de
  frame de la scène, en boucle. Les options de la scène s'affichent comme libserum les rend :
  avec `Ne garder que le contenu dynamique devant`, les pixels statiques allumés de la frame sous
  le masque montrent aussi la scène, et avec `Les pixels dynamiques noirs montrent la scène`, un
  pixel dynamique allumé dont la couleur du jeu est noire y montre la scène (et ne projette pas
  d'ombre), tandis qu'un pixel éteint dont le jeu a une couleur pour sa nuance garde cette couleur.
  Une telle frame n'a pas besoin d'arrière-plan propre : son masque peut être dessiné sans
  arrière-plan, et l'éditeur donne à libserum l'arrière-plan de substitution dont libserum a
  besoin pour elle. L'ouverture d'un projet retire de ces frames l'arrière-plan de substitution
  dont un éditeur antérieur avait besoin, et la barre d'état indique pour combien de frames ; la
  modification est enregistrée avec le projet. Un arrière-plan reste là où libserum le montre
  après la fin de la scène : une scène qui ne tourne pas en boucle et finit sur du noir ou sur la
  frame précédente.
- L'Inspecteur a deux sections d'arrière-plan, chacune affichée sur son propre canevas :
  `Fond de la frame` sur le canevas de la frame (l'arrière-plan sélectionné, `Attribuer le fond`,
  `Retirer le fond`, `Frame -> fond`, `Fond -> frame`, `Éditer le fond`) et `Arrière-plan`
  pendant l'édition de l'arrière-plan (l'arrière-plan sélectionné, `Importer une image`,
  `Exporter le fond`, `Créer HD`, `Retirer HD` et `Retour à la frame`, qui termine l'édition comme
  un nouveau clic sur `Éditer le fond`). Entrer dans l'édition de l'arrière-plan l'ouvre.
- `Éditer le fond` édite l'arrière-plan propre de la frame courante ; pour une frame qui n'en a
  pas, l'arrière-plan sélectionné dans la section. Un double clic sur un arrière-plan dans la barre
  latérale gauche édite celui-ci.
- `Éditer le fond` dans la section `Fond de la frame` de l'Inspecteur (ou un double clic sur un
  arrière-plan dans la barre latérale gauche) affiche l'image d'arrière-plan sélectionnée sur le
  canevas et édite cette image d'arrière-plan partagée avec les outils de dessin ordinaires ; le
  bouton reste enfoncé pendant ce temps. Cliquez à nouveau sur `Éditer le fond` pour revenir à la
  frame, comme `Éditer sprite` le fait pour un sprite, ou double-cliquez sur une frame dans le
  bandeau de frames pour éditer cette frame.
- `Créer HD` dans la section `Arrière-plan` donne à l'arrière-plan sélectionné son image HD : son
  image SD agrandie 2x avec le filtre choisi dans la fenêtre qui s'ouvre (le dernier utilisé, par
  n'importe quel `Créer HD`, est présélectionné ; `Plus proche` au départ). Pendant l'édition de
  l'arrière-plan, le canevas passe à sa nouvelle image HD. `Retirer HD` supprime l'image HD.
  Chacun est activé lorsqu'il s'applique, et les deux peuvent être annulés.
- Pendant l'édition d'un arrière-plan, `SD` et `HD` choisissent son image SD ou HD, que la frame
  affichée ait des données HD ou non ; un arrière-plan sans image HD est édité en SD. Un
  arrière-plan reçoit aussi son image HD avec `Créer HD` sur les frames qui l'utilisent
  ("Image d'arrière-plan attribuée") et avec `Importer une image` sur le plan 256x64.
- Le bouton bascule `Arrière-plan` de la barre d'outils affiche le masque d'arrière-plan de la
  frame courante sous forme de calque jaune semi-transparent sur la frame colorisée.
- `Arrière-plan` et `Dynamique` sont des modes d'édition mutuellement exclusifs, car tous deux
  écrivent sur la frame colorisée.
- En mode SD, `Arrière-plan` édite le masque d'arrière-plan SD.
- En mode HD, `Arrière-plan` édite le masque d'arrière-plan HD.
- Cliquez sur la frame colorisée pour mettre ce pixel du masque d'arrière-plan à `1`. La frame
  originale fonctionne de la même façon sur son plan (comme pour les zones dynamiques).
- Ligne, rectangle, rectangle plein, cercle, cercle plein, ellipse, ellipse pleine et remplissage
  éditent le masque d'arrière-plan SD/HD actif.
- Le remplissage prend sa zone dans la frame, pas dans le masque : les pixels reliés au pixel
  cliqué qui ont sa couleur dans l'image colorisée de la frame, ou sa nuance lorsqu'on clique sur
  la frame originale. Le masque y est mis (avec `Shift`, effacé), quel que soit son contenu
  précédent.
- Maintenez `Shift` en cliquant, en dessinant ou en remplissant pour remettre les pixels du
  masque d'arrière-plan à `0`.
- Le bandeau de frames suit les modifications du masque : l'endroit où l'arrière-plan apparaît
  modifie la vignette de la frame.
- Les modifications du masque d'arrière-plan peuvent être annulées (historiques par frame et par
  résolution ; une modification de plusieurs frames sélectionnées est une seule étape).

`Nouveau` et `Supprimer` au-dessus de la liste des arrière-plans de la barre latérale gauche
ajoutent un arrière-plan avec l'image de la frame courante et suppriment celui qui est
sélectionné, voir "Ajouter et supprimer des enregistrements".
Les opérations d'import/copie d'arrière-plan remplacent l'image d'un arrière-plan existant.
