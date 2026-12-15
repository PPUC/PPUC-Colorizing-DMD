# Sélection

La sélection est un ensemble de pixels du plan en cours d'édition (le masque de copie de
l'éditeur Win32). Elle est affichée sous la forme de la surimpression cyan translucide de `Sél.`
et c'est sur elle qu'agissent `Dégr. sél.`, `Copier`, `Copie automatique...`,
`Noir d'origine en noir` et les aides dynamiques. C'est un état de l'éditeur, pas une donnée du
projet : elle n'est pas enregistrée, et l'annulation du projet ne la touche pas (l'éditeur Win32
enregistre ses modifications dans son unique tampon d'annulation ; ici, une étape de sélection se
placerait entre les modifications des historiques de la frame et ferait sauter à l'annulation des
étapes invisibles). Elle a sa propre annulation à la place :
`Édition -> Annuler la sélection` (`Alt+Z`, `Option+Z` sur macOS) ramène la sélection d'avant sa
dernière modification, qu'elle ait été créée, étendue, réduite, inversée, retournée ou abandonnée,
et `Édition -> Rétablir la sélection` (`Alt+Shift+Z`) ramène la dernière annulée. Les 50 dernières
modifications sont conservées ; l'ouverture d'un autre projet repart sans elles.

Une autre frame choisie seule (un clic dans la bande, une section, une recherche) abandonne la
sélection, pour qu'elle ne gêne pas un collage à cet endroit ; `Annuler la sélection` la ramène.
Elle reste, et reste visible, quand on parcourt les frames avec `Left` et `Right` (comme dans
l'éditeur Win32) et tant que plusieurs frames sont sélectionnées (un clic sur une frame de cette
sélection, voir "Liste des frames"), afin de pouvoir la vérifier sur chacune d'elles avant de
copier ou de coller. `Ne rien sélectionner` (`Ctrl/Cmd+D`) l'abandonne à tout moment. Elle est
aussi abandonnée quand le mode SD/HD, la cible de peinture ou l'arrière-plan sélectionné change.

Créer et modifier une sélection sur le canevas de la frame (pixels de la frame ou, pendant
l'édition d'un arrière-plan avec `Éditer le fond`, l'image d'arrière-plan sélectionnée). Cela
fonctionne de la même façon dans les modes `Dynamique` et `Arrière-plan`, sur l'image de la
frame : là, `Ctrl/Cmd`+clic sélectionne au lieu de peindre la zone ou le masque, et
`Tout sélectionner` et l'outil `Sél.` fonctionnent comme sans eux. Le mode `Masque` et
`Sél. capture` peignent sur la frame originale : `Ctrl/Cmd` y sélectionne sur l'image colorisée,
et sur l'originale il peint comme sans lui. La `Forme` de l'outil `Sél.` se
choisit dans la section `Palette`, même quand aucune palette n'est sélectionnée :

- Outil `Sél.` : tracez un rectangle, un cercle ou une ellipse (la `Forme` de la section
  `Palette`) ; il remplace la sélection.
- `Ctrl/Cmd`+glisser avec `Ligne`, `Rect`, `Rect plein`, `Cercle`, `Cercle plein`, `Ellipse` ou
  `Ellipse pleine` : les pixels de la forme rejoignent la sélection. `Ctrl/Cmd`+`Shift`+glisser
  les retire.
- `Ctrl/Cmd`+clic avec `Point` : le pixel rejoint (avec `Shift` : quitte) la sélection.
- `Ctrl/Cmd`+clic avec `Remplir` : les pixels connexes de la couleur cliquée rejoignent (avec
  `Shift` : quittent) la sélection.
- Maintenez `W` pendant la sélection, ou cochez
  `Édition -> Sélectionner uniquement les pixels non noirs`, et les pixels noirs (couleur stockée
  0) restent hors de ce qui est ajouté, comme dans l'éditeur Win32. `W` compte tant que le canevas
  de la frame a le focus ou que la souris le survole, aussi juste après un clic dans la bande des
  frames.
- `Ctrl/Cmd`+`Alt`+clic avec `Remplir`, ou `Édition -> Sélectionner par couleur` puis un clic :
  chaque pixel de la couleur cliquée rejoint la sélection, avec `Shift` la quitte. La couleur est
  celle qu'affiche le canevas (avec le contenu dynamique, les sprites et, quand il est affiché, le
  calque d'arrière-plan) ; l'éditeur Win32 compare les couleurs stockées et laisse de côté les
  pixels dynamiques.
- `Édition -> Tout sélectionner` (`Ctrl/Cmd+A`), `Ne rien sélectionner` (`Ctrl/Cmd+Shift+A` ou
  `Ctrl/Cmd+D`), `Inverser la sélection` (`Ctrl/Cmd+Shift+I` ; en mode Masque, cela inverse les
  masques de comparaison, voir "Masques de comparaison").
- `Édition -> Sélection depuis le masque d'arrière-plan` (`Ctrl/Cmd+B`) : le masque d'arrière-plan
  de la frame courante sur le plan ; la frame doit avoir un arrière-plan.
- `Édition -> Retourner la sélection horizontalement` (`Ctrl/Cmd+K`) et `verticalement`
  (`Ctrl/Cmd+L`).
- `Édition -> Sélection automatique...` : des bandes de lignes ou de colonnes : à partir de
  `Décalage`, `Sélectionnées` lignes sont sélectionnées et `Sautées` lignes ne le sont pas,
  jusqu'au bord du plan (limites de Win32 : décalage de 0 à 256, de 1 à 256 lignes chacun). Elle
  remplace la sélection.

Une sélection modifiée de l'une de ces façons est un ensemble de pixels, pas une forme :
`Dégr. sél.` étale son dégradé sur le rectangle englobant de la sélection. Sur macOS, la touche
`Control` fonctionne aussi bien que `Cmd` pour sélectionner (un `Control`+clic peut aussi être le
clic droit du système, d'où `Cmd` en premier).
