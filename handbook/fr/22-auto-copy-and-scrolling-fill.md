# Copie automatique et remplissage défilant

## Copie automatique

`Édition -> Copie automatique...` (`IDC_AUTOCOPY` de Win32) copie la colorisation de la frame
courante à l'intérieur de la sélection vers chaque frame dont la frame originale montre
exactement, à cet endroit, ce que montre celle de la frame courante. La sélection est d'abord
convertie en pixels de frame de la ROM (sur le plan HD doublé d'un projet ordinaire, un pixel de
la ROM compte dès que l'un de ses 2x2 pixels est sélectionné). Les candidates sont trouvées par un
CRC32 sur les pixels originaux sélectionnés, comme le fait l'éditeur Win32, puis chaque candidate
est comparée pixel par pixel, de sorte que deux images différentes ayant le même CRC ne sont pas
retenues.

La boîte de dialogue choisit `Toutes les frames` ou `Frames sélectionnées uniquement` et, avant
toute modification, indique combien de frames montrent la même chose et combien d'entre elles
seraient modifiées (une frame qui a déjà ces couleurs ne change pas), combien n'ont pas d'image
sur le plan HD, et combien avaient le même CRC mais d'autres pixels. `Appliquer` écrit les
couleurs et, sur le plan dynamique, le masque dynamique des pixels sélectionnés ; les couleurs des
jeux dynamiques ne sont pas copiées (`AutoCopy` de Win32 ne copie que la frame et le masque).
L'ensemble de l'exécution est une seule étape annulable. Contrairement à l'éditeur Win32 (qui ne
demande rien et ne peut pas l'annuler), le décompte vient d'abord et l'exécution peut être
annulée.

## Remplissage automatique de défilement

`Édition -> Remplissage auto de défilement...` (`IDC_SCROLLFILL`, `AutoFillScrolling` de Win32)
colorise les frames d'un défilement entre deux frames colorisées. Sélectionnez les frames du
défilement dans la liste des frames, la frame courante parmi elles : la suite de frames
sélectionnées sans trou autour de la frame courante est utilisée, sa première et sa dernière frame
sont les références, et les frames strictement entre les deux sont remplies.

Pour chaque frame intermédiaire, l'éditeur cherche le plus petit décalage pour lequel l'originale
de la frame est celle de la référence déplacée vers le haut, le bas, la gauche ou la droite (dans
cet ordre : "caméra qui descend" d'abord ; les lignes ou colonnes entières qui se chevauchent
doivent être égales). Les lignes ou colonnes que les deux partagent reçoivent alors les couleurs
de la référence et, sur le plan dynamique, son masque dynamique ; celles qui ne sont pas couvertes
restent. Cela se fait avec la première frame, puis avec la dernière, qui l'emporte là où les deux
s'appliquent. Sur le plan HD d'un projet ordinaire, le décalage compte double. Les frames sans
image sur le plan ne participent pas. La question posée avant l'exécution indique combien de
frames défilent à partir de chaque référence et combien changent ; l'ensemble du remplissage est
une seule étape annulable.

Avec une sélection sur le plan, seule la partie sélectionnée est recherchée et copiée (pas dans
l'éditeur Win32) : les pixels sélectionnés d'une référence, déplacés d'un décalage, doivent
montrer la même chose que la frame partout où ils tombent à l'intérieur de celle-ci, et au moins
l'un d'eux doit être allumé ; le reste de la frame n'est pas examiné. Ainsi, les parties qui se
déplacent différemment sont remplies une à une. Par exemple, les machines WPC font souvent entrer
une image en deux copies, l'une par la gauche et l'autre par la droite, qui se rejoignent au
milieu : colorisez la dernière frame, sélectionnez sa moitié gauche, lancez
`Remplissage auto de défilement`, puis sélectionnez la moitié droite et relancez-le. La sélection
reste quand une autre frame est affichée, et la question indique que seule la partie sélectionnée
est remplie. Laissez de côté les frames fantômes entre les étapes lors de la lecture du dump (voir
"Créer un projet à partir d'un dump") ; une frame fantôme ne correspond à aucun décalage et reste
telle quelle.

L'éditeur Win32 compare les lignes et les colonnes par CRC32 ; ici, elles sont comparées
exactement. Une seule ligne commune suffit pour une correspondance, comme dans l'éditeur Win32, de
sorte que des lignes qui se répètent (lignes vides) peuvent correspondre à un autre décalage que
le vrai.
