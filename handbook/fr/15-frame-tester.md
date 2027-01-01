# Testeur de frames

`Affichage -> Testeur de frames...` (`Ctrl/Cmd+T`) transmet des frames ROM, l'une après l'autre, à
libserum avec tout le projet chargé, comme sur une machine (le Frame Tester de CDMD). Le projet est
pris tel qu'il est
dans l'éditeur, enregistré ou non.

- Les frames sont les frames sélectionnées dans la liste des frames à l'ouverture du testeur
  (`Frames sélectionnées`), ou toutes les frames d'un dump de frames (`Charger un dump...`, un dump
  TXT comme pour
  `Nouveau projet depuis un dump`, aussi en `.gz` ou `.zip`, répétitions comprises ; un dump en
  128x16 est pris centré dans des frames en 128x32).
  Un dump doit avoir la taille de frame du projet et aucune nuance que les frames du projet ne
  peuvent pas avoir.
  Une frame d'un dump dure jusqu'à la suivante, telle que l'import de dump la mesure. D'un dump
  endommagé, les frames qui précèdent le dommage sont utilisées ; la ligne au-dessus des images dit
  où il commence.
- Le testeur montre trois DMD (quatre avec un dump en couleurs, voir "Ce que la machine montrait")
  l'un au-dessus de l'autre, centrés : le plan à 32 lignes de
  libserum, la frame ROM qui a été transmise, et le plan à 64 lignes de libserum (un projet avec
  des frames originales en 256x64 ou en 192x64
  n'a que celui à 64 lignes). Les images grandissent avec la fenêtre, toutes trois à la même
  taille, en pixels d'écran entiers par pixel de la plus grande d'entre elles, avec la forme et la
  taille des pixels du canevas
  (Réglages -> Apparence). La ligne
  sous les images donne la position, la frame du projet ou le temps du dump, la durée, et la
  réponse de libserum : `identifiée comme frame N`, `(inactive : l'écran garde son image)`,
  `non identifiée` (l'écran garde son image, comme sur une machine ; seulement avant la première
  image
  il reste sombre), `libserum garde l'image affichée`, un déclencheur qu'il a signalé, et les
  événements DOF
  que libserum a envoyés en dernier, comme `DOF S5=255 L12=0` (voir "Événements DOF"). Tant que
  libserum montre une frame d'une scène, la ligne nomme la scène à la place, comme
  `la scène 50082 est jouée (frame 1)` ou
  `la scène d'arrière-plan 50082 est jouée (groupe 2, frame 3)`. Les rotations de couleurs tournent.
- Avec l'aperçu des lumières de haut-parleur activé
  (`Affichage -> Aperçu des lumières de haut-parleur`), des haut-parleurs à côté de chacun des
  plans de libserum jouent les effets de lumière de haut-parleur que libserum démarre, voir
  "Lumières de haut-parleur".
- Le curseur et le champ de position vont à une frame ; `Lire` et le `Lire` en arrière parcourent
  les frames avec leurs durées à la vitesse choisie (1/4x à 32x) ; `Boucle` recommence à l'autre
  bout. `◀ Frame` et `Frame ▶` reculent ou avancent d'une frame, aussi pendant la lecture : la
  lecture continue à partir de cette frame. À la première ou à la dernière frame, ils font le tour
  avec `Boucle` et
  y restent sans.
- libserum garde son état d'une frame transmise à la suivante, aussi quand la position saute : la
  réponse pour une frame peut dépendre de ce qui a été transmis avant elle, comme sur une machine.
- `Suivante non identifiée` transmet les frames qui suivent la frame courante jusqu'à ce que
  libserum n'en identifie pas une, et s'arrête là ; si chaque frame jusqu'à la fin est identifiée,
  il reste là où il était.
- Les touches fléchées gauche et droite reculent et avancent d'une frame, où que soit le focus,
  aussi après
  un clic sur un bouton ou dans un champ numérique.
- `Durées vers la scène…` (dump seulement) donne aux frames d'une scène les temps des frames du
  dump à partir de la frame courante : les temps de l'animation ROM que la scène remplace.
  Choisissez la scène
  et son groupe ; la plage suit le nombre de frames de la scène et peut être modifiée. Une seule
  étape d'annulation ; libserum reçoit de nouveau le projet. Voir "Scènes et mise à l'échelle",
  "Durées des frames".
- `Chercher la frame` recherche une frame du projet : parmi les frames sélectionnées, ou dans le
  dump à partir de la
  frame qui suit la frame courante, en faisant le tour, en comparant les frames ROM pixel par pixel.
  Avec
  `Sous son masque`, les pixels que couvre le masque de comparaison de la frame sont laissés de
  côté, de sorte qu'une frame du dump
  qui ne diffère que là est trouvée aussi ; la ligne sous les images le signale alors. La case à
  cocher
  prend effet quand on clique sur `Chercher la frame` et est proposée pour un dump et une
  `Frame du projet` qui
  a un masque de comparaison.
- `Ajouter au projet` (dump seulement) ajoute la frame du dump après les frames du projet, non
  colorisée,
  avec sa durée ; c'est une étape du projet qui peut être annulée. libserum charge alors de nouveau
  le projet.
- `Montrer dans l'éditeur` ferme le testeur et va à la frame que libserum a identifiée (ou à la
  frame du projet testée). Pendant qu'une scène est jouée, il va à la frame du jeu qui a démarré
  la scène, pas à la frame de la scène affichée.
- La vue Runtime est désactivée tant que le testeur est ouvert et réactivée ensuite. libserum
  contient tout le projet tant que le testeur est ouvert. Le projet est passé à libserum
  directement, sans `.cROM` ; le chargement prend environ une seconde pour
  `smb3` et quelques secondes pour les plus grands projets (7 s pour un projet de 34000 frames).

Les scènes du projet se jouent comme sur une machine (voir "Scènes et mise à l'échelle") : une
scène devant
l'image aussi bien qu'une scène d'arrière-plan. libserum rend leurs images dans son
étape de rotation, que le testeur appelle quand libserum le demande, comme il le fait pour les
rotations de couleurs de la frame affichée ; les deux continuent tant que le testeur reste sur une
frame. Le testeur
planifie cette étape comme le fait l'hôte d'une machine (libdmdutil) : une frame que libserum
n'identifie pas, ou qu'il signale comme celle affichée, laisse une scène ou une rotation en cours
continuer à son propre rythme ; une frame nouvellement identifiée fixe le temps à nouveau, et une
étape due s'exécute avant que la
frame suivante soit transmise. Une frame avec le déclencheur de la scène d'arrière-plan en cours est
signalée comme
celle affichée : libserum fait continuer la scène et place cette frame par-dessus à
l'étape suivante de la scène, où le testeur la montre. Elles gardent
le rythme propre de libserum : à une vitesse de lecture autre que 1x, les frames du dump arrivent
plus vite ou plus lentement, une scène et une rotation non.

`Jouer les scènes` (activé par défaut) désactive les scènes : libserum charge de nouveau le projet
sans elles, ni celles du projet ni celles d'un `pup.csv` à côté de lui, et les frames du jeu sont
testées seules ; une frame qui déclenche une scène montre alors sa propre image.

## Ce que la machine montrait

libdmdutil peut enregistrer l'image affichée à côté du dump des frames ROM : un dump en couleurs,
`<nom>.565.txt` ou `<nom>.888.txt`, dans la résolution de l'écran, donc aussi en HD. S'il se trouve à
côté du dump (`game.txt` et `game.565.txt`) ou dans le même zip, `Charger un dump...` le charge aussi.
Vous pouvez aussi choisir le dump en couleurs ; c'est alors le dump à côté de lui qui est pris.

Un quatrième DMD sous le plan à 64 lignes montre ce que la machine montrait à ce moment, et la ligne
sous les images le compare avec ce que libserum fait de la frame maintenant :
`la machine montrait la même chose` ou `la machine montrait N pixels différents`. Des pixels
différents ne sont pas une erreur en soi : après une modification du projet, un ancien enregistrement
diffère dans chaque frame modifiée. D'un dump en couleurs endommagé, les images qui précèdent le
dommage sont utilisées.

## Vérifier un dump

`Vérifier le dump` transmet toutes les frames du dump à libserum et liste les erreurs trouvées à côté
des images, une ligne par frame du projet avec le nombre de frames du dump (`Nombre`) et les tags de la
frame. Un clic sur une ligne va à la frame du dump qui la montre le plus ; `Montrer dans l'éditeur`
mène ensuite à la frame du projet. Les scènes ne sont pas jouées pendant la vérification. Les erreurs
sont

- `Non identifiée` : l'écran garde l'ancienne image. La frame manque au projet, ou un masque couvre
  trop peu. `Ajouter au projet` l'ajoute. Des frames isolées dans une transition peuvent manquer à
  dessein.
- `Ne suit pas la ROM` : la ROM a allumé ou éteint des pixels et l'image ne le fait pas. Un texte de la
  ROM manque, ou le texte de la frame du projet se trouve à sa place, comme `MULTIBALL` là où la ROM
  montre `READY`. L'endroit a besoin d'une zone dynamique, d'une plus large, ou d'une frame à lui.
  Moins de 10 pixels ne sont pas listés. Sont laissés de côté une frame qui démarre une scène devant
  elle, une image entièrement sombre, les couleurs en rotation et, avec 16 nuances, les deux nuances
  les plus faibles, qui sont surtout des bords adoucis.

`Montrer les indications` liste ce qui est peut-être voulu :

- `la machine montrait une autre image` : le projet a changé depuis l'enregistrement, ou la machine
  joue une autre version. La ligne au-dessus de la liste dit combien de frames sont identiques ; si
  toutes le sont, l'enregistrement a été fait avec cet état du projet.
- `pas de HD`, dans un projet qui a des frames HD.

La vérification ne trouve pas tout : une mauvaise couleur, une zone un peu trop étroite ou une frame
identifiée comme une frame semblable lui paraissent justes. Parcourez ou lisez aussi le dump.

## Une liste de frames à revoir

`Taguer la sélection` donne aux frames du projet des lignes sélectionnées le tag du champ `Tag`,
`review required` si vous n'en saisissez pas un autre. `Taguer la frame affichée` le fait pour la frame
du projet affichée, pour une erreur que vous voyez vous-même ; aucune vérification n'est nécessaire.
Choisissez ensuite le tag dans le filtre des frames pour lister ces frames (voir "Liste des frames",
"Tags"), et retirez-le d'une frame quand elle est faite. Chaque tag est une étape de l'historique de la
frame (`Annuler`). Une frame non identifiée n'a pas de frame du projet à taguer : ajoutez-la d'abord.

Absent : la sortie vers un vrai DMD (ZeDMD, voir `Affichage -> Sortie vers le DMD`). Les packs PuP
se jouent dans leur propre fenêtre, voir "Testeur PuP".
