# Modes SD et HD

Utilisez les boutons `SD` et `HD` de la barre d'outils pour changer la résolution d'édition
active, ou `Affichage -> Basculer SD/HD` (`Ctrl/Cmd+X`, comme dans l'éditeur Win32) pour passer
à l'autre.

SD et HD n'existent que dans les projets ordinaires (frames originales en 128x32 avec un plan HD
256x64 facultatif). Ce que la fenêtre affiche pour chaque type de projet :

| | Projet ordinaire | Frames originales en 256x64 | Frames originales en 192x64 |
| --- | --- | --- | --- |
| Boutons `SD` et `HD` de la barre d'outils | affichés | masqués | masqués |
| Élément de la liste des frames | ligne `HD` pour les frames avec HD | pas de ligne `HD` ; `pas d'image`, `Fond : pas d'image`, `Spr : pas d'image` pour ce qui manque | pas de ligne `HD` |
| Badge de la vignette | `HD` bleu | `pas d'image` rouge sur les frames qui ne sont pas rendues | aucun |
| Filtre de frames | `Frames HD` | `Pas de rendu` | ni l'un ni l'autre |
| Ligne d'état du projet | `..., <n> HD, ...` | pas de nombre HD ; `, <n> sans rendu au runtime` | pas de nombre HD |
| Ligne d'état de la frame | `SD 128x32 \| HD 256x64` ou `HD indisponible` | `256x64`, et `\| pas de rendu` | `192x64` |
| Boutons de la page Frame | `Créer HD`, `Retirer HD` | `Créer la frame 256x64` | aucun |
| Boutons de la page Sprite | `Créer le sprite HD`, `Retirer le sprite HD` | `Créer le sprite 256x64` | aucun |
| Boutons de la page Arrière-plan | `Créer HD`, `Retirer HD` | `Créer l'arrière-plan 256x64` | aucun |
| Listes des sprites et des arrière-plans | `(HD)` et un badge bleu `HD` sur la vignette | `(pas d'image)` sur les enregistrements sans données 256x64 | pas de suffixe |
| Textes d'état, noms des fichiers exportés | `SD`, `HD`, `_sd`, `_hd` | `256x64`, `_256x64` | `192x64`, `_192x64` |

Les vignettes des sprites et des arrière-plans dans la barre latérale gauche montrent toujours
l'image SD (la seule image dans un projet à un seul plan), quel que soit le plan édité.

Les boutons et entrées qui ne s'appliquent pas sont masqués, pas désactivés, et ne prennent pas
de place : la barre d'outils commence par `Masque` dans un projet sans SD ni HD, et la section
`Frame` se termine après `Importer une image` dans un projet 192x64. Tant qu'aucun projet n'est
chargé, la fenêtre affiche l'ensemble ordinaire, désactivé.

Règles :

- Les modifications SD visent les pixels de la frame colorisée du plan original, 128x32 dans un
  projet ordinaire.
- Les modifications HD visent les pixels de la frame colorisée du plan supplémentaire, 256x64
  dans un projet ordinaire.
- Un projet avec des frames originales en 256x64 a un seul plan, le plan 256x64. Voir "Projets
  avec des frames originales en 256x64".
- Un projet avec des frames originales en 192x64 a un seul plan, le plan 192x64. Voir "Projets
  avec des frames originales en 192x64".
- Le reste de cette section concerne les projets ordinaires.
- Si une frame n'a pas de données HD, le canevas se rabat sur l'affichage et l'édition SD.
- Le test de position sur le canevas convertit explicitement les coordonnées de la souris en
  coordonnées de pixel SD ou HD.
- Le bouton `Créer HD` de l'Inspecteur crée des données HD pour chaque frame sélectionnée qui
  n'en a pas (la frame courante quand aucune autre n'est sélectionnée), en agrandissant sa frame
  colorisée SD 2x, de même que le commutateur de résolution supplémentaire de l'éditeur Win32
  agit sur toutes les frames sélectionnées.
- À la création de HD, une boîte de dialogue demande s'il faut aussi agrandir les masques
  d'arrière-plan des frames et les images d'arrière-plan qui leur sont attribuées. Un
  arrière-plan que plusieurs de ces frames utilisent n'est agrandi qu'une fois.
- Le `Filtre` de la boîte de dialogue, comme la liste de filtres de CDMD, indique comment l'image
  SD et l'image d'arrière-plan deviennent deux fois plus grandes (les masques sont toujours
  doublés) : `Plus proche` double chaque pixel (comme auparavant), `Scale2x` conserve les
  couleurs et lisse les bords en diagonale (la façon dont libserum agrandit le contenu dynamique
  et les sprites au runtime), `Bilinear`, `Bicubic` et `Lanczos4` mélangent les couleurs voisines
  comme le fait OpenCV dans CDMD (centres alignés, bords répétés), ce qui ajoute des couleurs que
  l'image SD n'avait pas. Le dernier choix est proposé de nouveau. La barre d'état nomme le filtre
  utilisé.
- `Créer HD` ne crée pas de données dynamiques HD et la boîte de dialogue ne le propose pas : le
  runtime rend les zones dynamiques du plan SD dans l'image HD et ne lit pas de masque dynamique
  HD. Le masque dynamique HD de la frame vaut 255 partout (aucune zone) et ses couleurs et ombres
  0, ce que l'éditeur Win32 donne à une frame sans HD (les données dynamiques HD enregistrées
  sont retirées à l'ouverture d'un projet, voir "Masques dynamiques").
- En mode HD, le bouton `Dynamique` de la barre d'outils est désactivé, et la section
  `Jeux dynamiques` affiche et modifie les couleurs et ombres dynamiques du plan SD. Voir
  "Masques dynamiques".
- Le bouton `Retirer HD` de l'Inspecteur retire les données HD de chaque frame sélectionnée qui en
  a et ramène le canevas en SD si nécessaire.
- `Créer HD` et `Retirer HD` peuvent être annulés, sur toutes les frames qu'ils ont modifiées en
  une seule étape (la part de chaque frame est dans l'historique de cette frame). L'annulation
  remet exactement ce qui était là auparavant : les pixels HD de la frame (ou leur absence) et,
  pour `Créer HD`, chaque élément associé que la boîte de dialogue a agrandi, y compris l'image HD
  précédente de l'arrière-plan attribué. Voir "Annuler et rétablir".
