# Qu'est-ce qu'une colorisation

Un flipper doté d'un afficheur à matrice de points (DMD) envoie ses images sous forme de frames
en nuances : 4 ou 16 niveaux d'une seule couleur, 128x32 pixels sur la plupart des machines. Une
colorisation donne des couleurs à ces frames. Sur la machine, ou dans une installation de flipper
virtuel, libserum reçoit chaque frame que le jeu envoie, la cherche dans la colorisation et
affiche l'image colorée à sa place.

## Comment libserum trouve une frame

libserum ne cherche pas une image semblable. Il calcule un hash de la frame envoyée par le jeu
et cherche une frame de la colorisation qui a le même hash. Une frame de votre projet est donc
une copie exacte d'une frame que le jeu a affichée, son "original", plus les couleurs que vous
lui donnez.

C'est pourquoi un projet part d'un dump de frames : un enregistrement des frames que le jeu a
affichées pendant qu'on y jouait. C'est aussi pourquoi une grande partie du travail porte sur des
frames presque, mais pas tout à fait, identiques, comme le montrent les sections suivantes.

## Les parties d'une colorisation

- **Frames colorisées.** Chaque frame du projet a son original et son image colorée. Une
  frame que le jeu affiche exactement comme elle a été enregistrée reçoit exactement cette image.
- **Masques de comparaison.** Une frame qui affiche un score n'est jamais affichée deux fois de
  la même façon : le score change. Un masque de comparaison cache les pixels qui changent, afin
  que libserum ne compare que le reste. Une seule frame colorisée vaut alors pour tous les scores.
- **Zones dynamiques.** Les pixels cachés ont quand même besoin de couleurs. Une zone dynamique
  les colore selon leur nuance avec un jeu de couleurs, quoi qu'ils affichent : le score est
  coloré au moment où il est dessiné.
- **Sprites.** Les petites images qui se déplacent sur une frame (une bille, un personnage, un
  chiffre) sont trouvées où qu'elles soient et colorées comme elles ont été capturées.
- **Arrière-plans.** Une image derrière les pixels sombres de la frame, partagée par de
  nombreuses frames.
- **Rotations de couleurs.** Des couleurs qui défilent pendant l'affichage d'une frame, pour
  l'éclat et le mouvement.
- **Scènes.** De courtes animations que libserum joue de lui-même quand une frame les déclenche.
- **HD.** Une seconde image de chaque frame en 256x64, agrandie à partir de celle en 128x32 puis
  affinée, pour les afficheurs qui ont plus de pixels.

Rien de tout cela n'est nécessaire pour commencer. Une colorisation de simples frames colorées
se joue déjà ; le reste lui permet de couvrir une plus grande partie du jeu avec moins de travail.

## Les fichiers

- `<name>.cdmd` est votre projet : tout ce sur quoi vous travaillez, dans un seul fichier.
  L'éditeur l'enregistre.
- `<rom>.cROMc` est ce que vous publiez. `Fichier -> Exporter .cROMc...` le crée à partir du
  projet. Les joueurs le placent dans le dossier de colorisation du jeu ; libserum ne charge rien
  d'autre.
- Un dump de frames (`.txt`, aussi en `.gz` ou `.zip`) est le point de départ d'un projet.
- `.cROM`, `.cRZ`, `.cRP` et `.cRPX` sont les fichiers des éditeurs précédents. L'éditeur les
  ouvre et les convertit, et ne les écrit jamais.

## Ce dont vous avez besoin

- L'éditeur.
- Un dump de frames du jeu. Les dumps sont enregistrés par le logiciel qui affiche le DMD sur un
  ordinateur ou une vraie machine ; la communauté Serum peut vous aider à en trouver ou à en
  enregistrer un.
- De la patience pour le premier projet. Le travail est minutieux, et la plus grande partie se
  répète pour de nombreuses frames, et c'est là qu'interviennent les outils multi-frames de
  l'éditeur.

Manuel : "Fichiers de projet", "Ouvrir des projets".
