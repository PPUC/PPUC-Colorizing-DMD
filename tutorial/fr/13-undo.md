# Annuler

## Deux façons de revenir en arrière

Le menu `Édition` a deux paires d'annulation et de rétablissement.

- **`Annuler`** (`Ctrl/Cmd+Z`) annule votre modification la plus récente, où que vous l'ayez
  faite : une autre frame, un masque, un sprite, une palette. Si elle concerne une frame,
  l'éditeur s'y rend d'abord, pour que vous voyiez ce qui change. **`Rétablir`**
  (`Ctrl/Cmd+Shift+Z`) rétablit ce qui a été annulé en dernier. C'est l'annulation des autres
  programmes et de l'éditeur Win32.
- **`Annuler ici`** (`Ctrl/Cmd+Alt+Z`) annule la modification la plus récente de ce qui est sur
  le canevas en ce moment : cette frame, dans le mode actif (couleurs, `Masque`, `Dynamique`,
  `Arrière-plan`), ou le sprite dans l'éditeur de sprites. Les modifications faites ailleurs
  restent. **`Rétablir ici`**
  (`Ctrl/Cmd+Alt+Shift+Z`) rétablit ce qui a été annulé ici.

Pourquoi la seconde paire : chaque frame, masque, sprite et arrière-plan garde son propre
historique. Vous pouvez travailler sur la frame 10, puis sur la frame 200, revenir à la frame 10
et annuler son dernier trait avec `Annuler ici` sans perdre le travail sur la frame 200.

## Une action est une étape

Un trait sur dix frames sélectionnées, un collage sur plusieurs frames, une `Copie automatique` :
chacun est une seule action, et `Annuler` l'annule sur chaque frame qu'elle a modifiée.

Pour ne garder une telle action que sur certaines frames, annulez-la, puis allez à chaque frame
qui doit la garder et appuyez sur `Rétablir ici`. Elle revient sur cette seule frame ; `Rétablir`
rétablit le reste.

## Ce qui n'a pas d'annulation

- La sélection a sa propre annulation : `Alt+Z` (`Option+Z`).
- Ouvrir un projet commence avec des historiques vides.
- Les réglages comme le mode de la couleur de dessin ne sont pas des modifications.

Manuel : "Annuler et rétablir".
