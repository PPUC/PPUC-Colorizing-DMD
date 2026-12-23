# Raccourcis clavier

`Ctrl/Cmd` correspond à `Ctrl` sous Windows et Linux et à `Cmd` (`⌘`) sous macOS ; `Alt` est
`Option` (`⌥`) sous macOS. Les menus affichent chaque raccourci à la manière de la plateforme, de
même que les infobulles qui nomment une touche. La colonne `Win32` est celle de CDMD, un programme
Windows.

| Touches | Action | Win32 |
|---|---|---|
| `Ctrl/Cmd+C` | Copier la sélection ; avec plusieurs frames et aucun pixel sélectionnés, les frames | identique |
| `Ctrl/Cmd+V` | Coller ; après une copie de frames, sur les frames sélectionnées dans l'ordre | identique |
| `Ctrl/Cmd+Shift+V` | Coller là où les originaux correspondent | `Shift`+clic en mode collage |
| `Ctrl/Cmd+Alt+V` | Coller seulement le masque dynamique | `Alt`+clic en mode collage |
| `Left`, `Right` (`Shift` : étendre la sélection) | Frame précédente, suivante de la bande, aussi sur le canevas | identique |
| `Ctrl/Cmd+Left`, `Ctrl/Cmd+Right` | Faire défiler la bande jusqu'à la frame précédente, suivante identique à la frame courante ; la frame courante reste | `Ctrl+Left`, `Ctrl+Right` |
| Flèches, `Shift`+flèches, pavé numérique `2 4 6 8` | Déplacer le collage (1 ou 10 pixels) | pavé numérique |
| `K`, `L` | Retourner le collage | maintenues au début du collage |
| Clic, `Enter` | Tamponner le collage (`Shift`, `Alt` : variantes) | identique |
| `Esc` | Terminer le mode collage (aussi avec `Rester en mode collage`) ou annuler un clic en attente de `Sélectionner par couleur` / `Recolorer` ; sans rien à annuler, réduire une sélection de frames à la frame affichée | - |
| `Ctrl/Cmd+A` | Sélectionner tous les pixels | identique |
| `Ctrl/Cmd+Shift+A`, `Ctrl/Cmd+D` | Ne rien sélectionner | `Ctrl+D` |
| `Ctrl/Cmd+Shift+I` | Inverser la sélection | bouton |
| `Alt+Z` (`Option+Z`), `Alt+Shift+Z` | Annuler, rétablir une modification de la sélection | `Ctrl+Z` (une seule annulation pour tout) |
| `Ctrl/Cmd+B` | Sélection depuis le masque d'arrière-plan | identique |
| `Ctrl/Cmd+K`, `Ctrl/Cmd+L` | Retourner la sélection | identique |
| `Ctrl/Cmd`(+`Shift`)+clic ou glisser | Ajouter à la sélection (en retirer) | identique |
| maintenir `W` | Sélectionner uniquement les pixels non noirs | identique |
| `Ctrl/Cmd+Alt`+clic, outil de remplissage | Sélectionner par couleur | identique |
| `Alt`+clic, outil de remplissage | Recolorer chaque pixel de la couleur | identique |
| `Ctrl/Cmd+Shift+O` | Noir d'origine en noir | `Ctrl+O` |
| `Ctrl/Cmd+E`, `Alt+D` | Retirer les zones dynamiques | identique |
| `Alt+A` | Attribuer le jeu dynamique | identique |
| `Ctrl/Cmd+Z` | Annuler la modification la plus récente, où qu'elle soit dans le projet | `Ctrl+Z` |
| `Ctrl/Cmd+Shift+Z` (aussi `Ctrl+Y` sous Windows) | Rétablir la modification annulée le plus récemment, où qu'elle soit | - |
| `Ctrl/Cmd+Alt+Z` | Annuler ici : la modification la plus récente de la frame, du plan et du mode affichés | - |
| `Ctrl/Cmd+Alt+Shift+Z` | Rétablir ici | - |
| `Ctrl/Cmd+Shift+H` | Afficher ou masquer toutes les lignes d'aide | - |
| `Tab` sur le canevas | Afficher l'originale à la place de la frame colorisée, et retour | identique |
| `Ctrl/Cmd+X` | Basculer entre SD et HD (`Affichage -> Basculer SD/HD`) | identique |
| `Ctrl/Cmd+Shift+B` | Poser ou retirer le signet de la frame courante | - |
| `Ctrl/Cmd+J` | Dupliquer la frame courante (ou ses pixels sélectionnés) | - |
| `Alt+B`, `Alt+Shift+B` | Frame suivante, précédente avec un signet | - |
| `Alt+R` | Aller là où se trouvent les dernières frames déplacées | - |
| `Esc` pendant le déplacement d'une ligne d'aide | Remettre la ligne en place | - |
| Bouton droit sur le canevas (`Shift` : effacer) | Peindre des zones dynamiques dans le jeu sélectionné, voir "Masques dynamiques" ; aussi sur le canevas du sprite | identique |
| `Alt` + clic droit avec le remplissage | Chaque pixel de la couleur cliquée des frames sélectionnées rejoint le jeu dynamique | identique |

Quand un champ de texte, une boîte numérique ou une liste a le focus, `Ctrl/Cmd+C`, `Ctrl/Cmd+V`,
`Ctrl/Cmd+X` et `Ctrl/Cmd+A` y font ce qu'ils y font habituellement (`Ctrl/Cmd+A` dans la liste
des frames sélectionne toutes les frames). Une lettre seule ne peut pas être un raccourci de menu
(une barre de menus native de macOS la prend à tous les widgets), c'est pourquoi
`Inverser la sélection` n'est pas `I` ; `K` et `L` n'agissent que tant que le canevas de la frame
a le focus, `W` aussi tant que la souris le survole (comme `Space` pour déplacer la vue). Autres
raccourcis de l'éditeur : les touches de la plateforme pour Ouvrir (`Ctrl/Cmd+O`), Enregistrer,
Enregistrer sous et Quitter, la touche d'aide de la plateforme pour `Aide -> Manuel` (`F1` ;
`Cmd+?` sur macOS), `Ctrl/Cmd+R` la vue Runtime, `Ctrl/Cmd+3` / `Ctrl/Cmd+6` ses plans,
`Delete` / `Backspace` suppriment des frames dans la liste des frames, et les touches des couleurs
d'édition sur le canevas (voir "Touches des couleurs d'édition"). Deux actions ne partagent jamais
une touche (`tools/ui_dump` affiche chaque raccourci de la fenêtre et ceux qui sont partagés).

Le tableau nomme les touches fournies avec l'éditeur.

## Changer les touches

`Réglages` -> `Raccourcis` liste chaque entrée des menus avec ses touches ; le champ de recherche
au-dessus en trouve une par son nom ou sa touche. Sélectionnez une entrée, cliquez dans le champ
`Touches` et appuyez sur les touches : elles remplacent celles qu'avait l'entrée. `Aucun` la
laisse sans touche, `Par défaut` lui rend la sienne, `Tout rétablir par défaut` le fait pour
toutes. `OK` applique les modifications immédiatement, et elles sont conservées pour le prochain
démarrage. Elles appartiennent à l'éditeur, pas à un projet.

Toutes les touches ne peuvent pas être attribuées, et la note sous le champ indique pourquoi :

- Une touche seule, même avec `Shift`, nécessite `Ctrl/Cmd` ou `Alt` : sans eux, elle agit sur le
  canevas et dans les champs de texte. Les touches de fonction (`F1`, `F2`, ...) fonctionnent
  seules. Sur un clavier Mac, les touches de fonction changent souvent plutôt la luminosité ou le
  volume, sauf si `Fn` est maintenu ou si les réglages clavier du système en décident autrement,
  et macOS lui-même en utilise certaines.
- Une touche qu'a une autre entrée y reste : modifiez d'abord cette entrée.
- `Ctrl/Cmd+Left`, `Ctrl/Cmd+Right` et `Alt` avec une flèche appartiennent à la bande des frames.
  `Précédent` et `Suivant` gardent les leurs sous Windows et Linux, comme avant : dans la bande,
  `Alt+Left` et `Alt+Right` déplacent des frames.

Ce qui n'est pas dans un menu garde ses touches : les flèches, `Esc`, `Enter`, `Tab`, `W`, `K`,
`L`, les touches du collage et les touches des couleurs d'édition. Les infobulles des boutons `<`, `>` et
de zoom de la barre d'outils nomment la touche que vous avez choisie. Les entrées de
`Projets récents` et des plugins changent selon ce qui s'y trouve, elles n'ont donc aucune touche
à régler.

## Entrées de menu de macOS

Sur macOS, le menu `Édition` se termine par `Writing Tools`, `AutoFill`, `Start Dictation...` et
`Emoji & Symbols`. Elles n'appartiennent pas à l'éditeur : macOS les ajoute au menu `Édition` de
chaque application. Elles agissent sur le texte en cours de saisie (un nom de section ou de
palette, par exemple) et ne font rien sur le canevas.
