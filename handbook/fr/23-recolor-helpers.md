# Aides à la recoloration

- `Recolorer` : `Alt`+clic avec `Remplir` (Win32 : Alt+clic avec l'outil de remplissage), ou
  `Édition -> Recolorer...` puis un clic : chaque pixel qui a la couleur stockée du pixel cliqué,
  dans la frame courante ou dans chaque frame sélectionnée, prend la couleur de dessin ou, en mode
  `Remplacer (jeu)`, la couleur d'édition de sa nuance originale. Refusé sur un pixel dynamique
  ("ne fonctionne que pour le contenu statique", comme dans l'éditeur Win32). Une seule étape
  annulable, sur toutes les frames modifiées.
- `Noir d'origine en noir` (`Ctrl/Cmd+Shift+O` ; `Ctrl+O` dans Win32, qui est ici `Ouvrir`) : les
  pixels dont la nuance originale est 0 deviennent noirs sur chaque frame sélectionnée, dans la
  sélection s'il y en a une sur le plan, sinon partout. Le pixel original est le pixel de la ROM
  que montre le pixel du plan, selon la disposition des plans de libserum ; le traitement des
  originales en 256x64 par l'éditeur Win32 n'est pas suivi.
- `Retirer les zones dynamiques` (`Ctrl/Cmd+E` ou `Alt+D`, comme dans l'éditeur Win32) et
  `Attribuer le jeu dynamique` (`Alt+A`), voir "Masques dynamiques".
- `Rendre le dynamique fixe` (`Dyn>Stat` de CDMD) : les pixels dynamiques de la sélection, ou de
  toute la frame, sur chaque frame sélectionnée, quittent leur zone et gardent, comme couleur
  fixe, la couleur que leur jeu dynamique donne à leur nuance originale. Une ombre dynamique que
  le runtime trace autour de la zone n'est pas conservée. Fonctionne sur le plan où se trouvent
  les zones dynamiques (128x32 dans un projet ordinaire).
- `Luminosité...` (la boîte de luminosité de CDMD) : demande un pourcentage (de 0 à 2000 ; le
  dernier est proposé à nouveau) et multiplie par celui-ci le rouge, le vert et le bleu des pixels
  sélectionnés sur chaque frame sélectionnée, arrondi vers le bas ; un canal que le facteur
  laisserait inchangé bouge quand même d'un cran vers le haut (au-dessus de 100 %) ou vers le bas
  (en dessous), comme dans CDMD. Sans sélection, elle change toute l'image, de sorte qu'une suite
  de frames peut être fondue sans sélectionner chacune. Une sélection sur l'autre plan est
  refusée. Dans un projet ordinaire, `Aussi sur l’image HD` (sur le plan HD `Aussi sur l’image
  SD`) change l'autre image de la même façon, là où une frame en a une : les mêmes pixels, ou toute
  l'image sans sélection. Le choix est proposé à nouveau la fois suivante.
- `Ombre à côté de la sélection` (les boutons d'ombre de CDMD) : `Tout autour` (`Alt+Shift+S`),
  `Tout autour, style Stern` (`Alt+S` : gauche, droite, haut et bas sans les coins, comme Stern
  trace ses ombres) ou une direction ; chaque pixel voisin de la sélection de ce côté qui n'est ni
  sélectionné ni dynamique prend la couleur de dessin, sur chaque frame sélectionnée. Nécessite
  une sélection.
- `Agrandir la sélection` (les boutons d'ombre de CDMD avec `Ctrl`) : ajoute les pixels voisins
  de la sélection, tout autour (aussi en style Stern) ou d'un côté. Une ombre dynamique (les
  boutons d'ombre de CDMD avec `Alt`) se règle sur la page `Dynamique`.

Chacune est une seule étape annulable, sur toutes les frames modifiées. Le `Black And White` de
CDMD (tout le projet en gris, non annulable là-bas) n'est pas proposé.
