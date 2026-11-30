# Sélectionner, copier et coller

Une grande partie d'une colorisation se répète : le même objet dans de nombreuses frames, à
d'autres endroits. Copier et coller transporte des pixels colorés d'une frame à la suivante.

## Faire une sélection

La sélection est un ensemble de pixels, affiché en cyan translucide.

- L'outil `Sél.` trace un rectangle, un cercle ou une ellipse (sa `Forme` se choisit dans la
  section `Palette`) et remplace la sélection.
- `Ctrl/Cmd` avec n'importe quel outil de dessin ajoute à la sélection au lieu de peindre ;
  `Ctrl/Cmd+Shift` retire.
- Maintenez `W` pendant la sélection pour ne prendre que les pixels qui ne sont pas noirs :
  l'objet sans l'espace sombre qui l'entoure.
- `Ctrl/Cmd+A` sélectionne tous les pixels, `Ctrl/Cmd+D` aucun, `Ctrl/Cmd+Shift+I` inverse.

La sélection ne fait pas partie du projet ni de son annulation. Elle a sa propre annulation :
`Alt+Z` (`Option+Z`) rétablit la sélection d'avant sa dernière modification.

## Copier et coller

1. Sélectionnez l'objet coloré sur une frame terminée.
2. `Ctrl/Cmd+C` le copie : ses couleurs, les nuances originales en dessous et ses zones
   dynamiques.
3. Allez à la frame suivante et appuyez sur `Ctrl/Cmd+V`. La copie flotte au-dessus du canevas.
4. Déplacez-la avec les touches fléchées (avec `Shift`, de 10 pixels) jusqu'à ce qu'elle couvre
   l'objet ; `K` et `L` la retournent en miroir.
5. Un clic ou `Enter` la colle ; `Esc` annule.

Avec plusieurs frames sélectionnées, le collage s'applique à chacune d'elles. Pour un objet qui
entre frame après frame, le collage suivant commence là où le précédent a été posé :
`Ctrl/Cmd+V`, quelques touches fléchées, `Enter`, frame suivante.

`Édition -> Coller où les originaux correspondent` (`Ctrl/Cmd+Shift+V`) ne colle que les pixels
dont la nuance originale sur la frame cible est celle du pixel copié. La copie laisse alors
intacts les pixels des autres objets.

`Édition -> Rester en mode collage` garde la copie après un collage, pour l'apposer à nouveau
ailleurs.

## Laisser faire l'éditeur

`Édition -> Copie automatique...` copie les couleurs à l'intérieur de la sélection vers chaque
frame dont l'original montre exactement la même chose à cet endroit : un logo immobile dans de
nombreuses frames est coloré en une seule étape. La fenêtre indique combien de frames seraient
modifiées avant que quoi que ce soit ne se produise.
`Édition -> Remplissage auto de défilement...` colore les frames d'un défilement entre deux
frames que vous avez colorées.

## Copier les réglages d'une frame

`Édition -> Copier les réglages de frame...` donne aux frames sélectionnées les réglages de la
frame courante : ses zones dynamiques, son arrière-plan, ses sprites, ses rotations de couleurs,
son masque de comparaison, son déclencheur et sa durée, choisis dans la fenêtre. Chaque réglage
choisi remplace celui de la cible. Utile pour une
frame trouvée plus tard qui va avec des frames déjà configurées.

Manuel : "Sélection", "Copier et coller", "Copie automatique et remplissage défilant".
