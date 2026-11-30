# Masques de comparaison

Le bouton bascule `Masque` de la barre d'outils affiche le masque de comparaison attribué sous la
forme d'une superposition magenta semi-transparente sur la région originale/de référence. Les
masques sont en magenta partout où l'éditeur les affiche, comme dans CDMD : dans la liste des
masques de la barre latérale gauche, sur le canevas et dans l'aperçu de dessin.

Un masque de comparaison a un pixel par pixel original. Dans un projet avec des frames originales en
256x64, les masques font 256x64, et la superposition, les outils, le remplissage, l'effacement et
l'annulation travaillent tous sur ces 256x64 pixels de la région originale/de référence. Dans un
projet avec des frames originales en 192x64, il en va de même pour ses masques en 192x64.

L'Inspecteur expose les métadonnées de comparaison de chaque frame :

- La section `Masque de comparaison` affiche le masque sélectionné visuellement dans la barre
  latérale gauche sous la forme `Sélection : <ID>`, avec `(attribué)` lorsqu'il s'agit du masque de
  la frame courante. Sélectionner un masque dans la barre latérale ne fait que le sélectionner, de
  la même manière que sélectionner un arrière-plan ou un sprite ; aucune frame n'est modifiée. La
  sélection commence avec le masque de la première frame, puis reste jusqu'à ce qu'un autre masque
  soit sélectionné.
- `Attribuer masque` attribue le masque sélectionné à toutes les frames sélectionnées.
- L'image d'un masque dans la barre latérale gauche montre l'original de la frame courante en gris
  sous le masque, les pixels que le masque cache teintés de magenta : le masque qui convient à une
  nouvelle frame est facile à trouver. Elle suit la frame courante une fois que la frame est restée
  un quart de seconde (pas à chaque pas d'un défilement rapide des frames), ainsi que chaque
  modification du masque, son annulation et son rétablissement (redessinée une fois quand l'éditeur
  est de nouveau inactif, pas à chaque pixel). Sans frame courante, elle montre le masque seul.
- `Éditer masque` active la superposition du masque et ramène le canevas à l'aperçu de la frame. Si
  l'éditeur de sprites est ouvert, il est d'abord fermé (`Éditer sprite` est désactivé). Il modifie
  le masque attribué à la frame courante, qui n'est pas forcément le masque sélectionné dans la
  barre latérale. Il fonctionne comme `Masque` dans la barre d'outils : il reste enfoncé pendant la
  modification du masque, et un clic dessus quitte alors le mode masque, y compris sur une frame
  sans masque.
- `ID masque` affiche le masque de comparaison attribué à la frame courante et attribue le masque
  saisi directement à toutes les frames sélectionnées. `Aucun` enregistre l'attribution héritée «
  sans masque ». Sa plage correspond aux masques du projet ; un numéro de masque qui n'existe pas
  est refusé, y compris par le projet lui-même
  (`comparison mask 5 does not exist; the project has 2`). Il en va de même pour l'ID `Arrière-plan`
  et les arrière-plans. Une frame chargée dont l'ID ne désigne aucun masque ou arrière-plan le
  conserve et est marquée `pb. de réf.` (voir "Liste des frames") ; le champ affiche alors `Aucun`,
  ce que fait le runtime avec elle.
- `Forme` choisit `Comparaison complète` ou `Mode forme` pour toutes les frames sélectionnées.
- Les deux champs sont enregistrés dans le `.cROM`.
- Les modifications de l'ID de masque et du mode forme peuvent être annulées, voir "Annuler et
  rétablir".
- `Nouveau` et `Supprimer` au-dessus de la liste des masques de la barre latérale gauche ajoutent un
  masque vide et suppriment celui qui est sélectionné, voir "Ajouter et supprimer des
  enregistrements". `ID masque` propose les masques du projet.
- Sous ces contrôles, la page contient les outils de comparaison : les frames identiques à la frame
  courante sous son masque, les pixels qui diffèrent entre les frames sélectionnées et un masque
  fait de ces pixels, et les frames qui utilisent un masque. Voir "Frames identiques et pixels
  communs". La page défile si la fenêtre est trop basse pour tout afficher.

Règles d'édition :

- L'édition du masque n'est active que tant que le bouton `Masque` est activé.
- Le dessin sur la frame colorisée est suspendu tant que le bouton `Masque` est activé.
- Cliquez sur la région originale/de référence pour mettre ce pixel du masque à `1`.
- Ligne, rectangle, rectangle plein, cercle, cercle plein, ellipse, ellipse pleine et remplissage
  modifient aussi le masque attribué depuis la région originale/de référence.
- Les outils de forme affichent un aperçu en direct magenta pendant le dessin sur le masque.
- Maintenez `Shift` en cliquant, dessinant ou remplissant la région originale/de référence pour
  remettre les pixels du masque à `0`.
- Les outils de forme en effacement avec Shift affichent un aperçu en direct sombre.
- Les modifications s'appliquent au masque de comparaison attribué, pas seulement à la frame
  courante.
- `Édition -> Inverser la sélection` (`Ctrl/Cmd+Shift+I`) inverse les masques de comparaison des
  frames sélectionnées, chacun une seule fois, comme le faisait "Invert the mask selection" de
  l'éditeur Win32 : ce qu'un masque cachait est alors comparé, et le reste caché. C'est une seule
  étape d'annulation.
- Si la frame courante n'a pas d'attribution de masque de comparaison valide, cliquer sur la région
  originale/de référence ne fait rien et affiche un court message d'état.
- Les pixels du masque sont enregistrés dans le `.cROM`.
