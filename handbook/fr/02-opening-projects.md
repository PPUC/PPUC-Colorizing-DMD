# Ouvrir des projets

Nouveau dans l'éditeur ? `Aide -> Tutoriel` suit le travail, d'un dump de frames jusqu'à une
colorisation publiée, en chapitres consultables comme ce manuel, et renvoie aux chapitres du
manuel pour les détails.

Utilisez `Fichier -> Ouvrir un projet...` et choisissez un fichier de projet (`.cdmd`), ou les
fichiers d'un éditeur précédent : un `.cROM` ou un `.cRZ`. `Fichier -> Ouvrir un projet
décompressé...` ouvre un projet enregistré comme dossier, `Fichier -> Ouvrir depuis GitHub...` un
projet enregistré sur GitHub (voir « Enregistrer »).

Chaque type de boîte de dialogue de fichier démarre dans le dossier depuis lequel ce type de
fichier a été ouvert la dernière fois, même après un redémarrage : les projets, les dumps de
frames (`Nouveau projet depuis un dump...`, `Ajouter des frames depuis un dump...` et le testeur
de frames), les images (dans les frames et dans les arrière-plans), les clips vidéo et les
paquets ont chacun le leur. Tant qu'aucun n'a été ouvert, ou quand ce dossier n'existe plus, la
boîte de dialogue démarre dans le dossier du projet ouvert, et pour les dumps de frames dans le
dossier d'où venait le dernier dump.

Si le projet ouvert a des modifications non enregistrées, `Ouvrir un projet...`, une entrée de
`Projets récents`, `Nouveau projet depuis un dump...`, `Quitter` et la fermeture de la fenêtre
demandent d'abord : `Enregistrer` écrit le projet (un projet sans fichier de projet demande
d'abord où l'écrire) et ne continue que s'il a été écrit, `Abandonner les modifications`
continue sans enregistrer, `Annuler` (ou Escape) reste sur le projet tel qu'il est. Un projet
sans modifications non enregistrées est fermé sans question.

## Fichiers des éditeurs précédents

Un `.cROM` ou un `.cRZ` est ouvert avec le fichier d'éditeur placé à côté, de même nom de base :
le `.cRPX` qu'écrivaient les versions de cet éditeur antérieures au fichier de projet, ou, pour
un projet de l'éditeur Win32, le `.cRP`. S'il n'y a ni l'un ni l'autre, l'éditeur en demande
un. Le projet est alors converti : il s'ouvre comme un projet sans fichier de projet, le titre
de la fenêtre indique `(converti, pas encore enregistré)`, et `Enregistrer` demande où écrire
son fichier de projet, en proposant `<name>.cdmd` à côté des fichiers dont il provient. Les
fichiers eux-mêmes ne sont jamais écrits ni renommés ; ils restent tels quels (voir "Fichiers
de projet"). Fermer le projet converti sans l'enregistrer ne fait rien perdre et ne demande
rien.

Un projet de l'éditeur Win32 reprend dans le projet le `<rom>.pup.csv` et le `scaling.txt`
placés à côté de son `.cROM`, avec ses frames de scène liées à leurs scènes (voir "Scènes et
mise à l'échelle"). L'éditeur Win32 stockait les noms des palettes, sprites, masques, jeux de
couleurs et sections dans la page de code Windows ; ils sont lus ainsi, et les trémas et autres
lettres accentuées s'affichent tels qu'ils ont été saisis.

Ouvrir un `.cRZ` lit la colorisation depuis l'archive ; rien n'est décompressé sur le disque. La
première entrée de fichier de l'archive est prise, quel que soit son nom. Si un `.cROM` de même
nom de base se trouve à côté du `.cRZ`, c'est le fichier sélectionné qui est chargé ; l'autre
n'est pas examiné.

Après une ouverture réussie, le projet est ajouté à `Fichier -> Projets récents` : un fichier de
projet par son chemin, les fichiers d'un éditeur précédent par le `.cROM` ou le `.cRZ` qui a été
ouvert. Si ce fichier n'existe plus quand l'entrée est utilisée, c'est le fichier de même nom de
base avec l'autre des deux extensions qui est ouvert à la place.

L'ouverture se fait en arrière-plan. Un projet qui s'ouvre en un instant (environ 0.3 s)
apparaît simplement ; un projet plus grand fait apparaître la fenêtre `Ouverture du projet` avec
ce qui est en cours (`Lecture du projet : N sur M parties` pour un fichier de projet ;
`Décompression de l'archive .cRZ…`, puis `Lecture du projet : N sur M Mo` pour les fichiers d'un
éditeur précédent) avec une barre et un bouton `Annuler`. Tant qu'elle est affichée, la fenêtre
principale n'accepte aucune saisie. `Annuler` (ou Escape, ou la fermeture de la petite fenêtre)
arrête l'ouverture : le projet qui était ouvert reste ouvert, inchangé, et la barre d'état
indique `Ouverture annulée`. La décompression d'un `.cRZ` se fait en une étape qui ne peut pas
être interrompue ; un `Annuler` pressé pendant celle-ci prend effet à sa fin (`Annulation à la
fin de cette étape…`). Le projet qui était ouvert reste en mémoire jusqu'à ce que le nouveau
soit complet, de sorte que pendant un moment les deux sont conservés. Si l'ouverture échoue, le
projet qui était ouvert reste également.

Mémoire : l'éditeur garde un projet en mémoire sous une forme compacte.

- Les parties d'une frame qui contiennent une seule valeur partout, ce qui est le cas de la
  plupart dans les projets réels (le masque dynamique d'une frame sans zones dynamiques, les
  masques d'arrière-plan d'une frame sans arrière-plan, l'image de 64 lignes d'une frame sans
  HD, les tables de rotation, les couleurs dynamiques inutilisées), ne prennent pas de mémoire
  tant qu'elles ne sont pas éditées.
- Les parties identiques dans plusieurs frames (frames d'une scène, frames répétées d'un dump)
  sont conservées une seule fois jusqu'à ce que l'une d'elles soit éditée.
- Pendant que l'éditeur est inactif (2 secondes sans saisie, aucune fenêtre ni tâche ouverte), il
  compresse les autres parties avec LZ4, comme libserum compresse une colorisation pour la
  lecture, un peu à la fois, et décompresse une partie quand elle est affichée ou éditée
  (quelques microsecondes). La frame courante et les frames sélectionnées restent
  décompressées. La compression ne change rien au projet ; un enregistrement écrit le même
  fichier.

Les images du projet (pixels, masques, couleurs) occupent :

| Projet | `.cROM` | Avant compression | Compressé |
| --- | --- | --- | --- |
| `afm_113b` (3047 frames) | 255 MB | 38 MB | 8 MB |
| `trn_174h` (5211 frames) | 429 MB | 220 MB | 72 MB |
| GoT (33977 frames, beaucoup avec HD) | 2.8 GB | 859 MB | 480 MB |

Une passe de compression complète du plus grand d'entre eux prend environ 1.5 s de temps
d'inactivité ; un enregistrement décompresse ce qu'il lit, et les moments d'inactivité suivants
le compressent à nouveau.

Un fichier de projet est lu une partie à la fois. Un `.cROM` est lu directement dans le projet ;
un `.cRZ` est d'abord décompressé en mémoire en entier, ce qui ajoute la taille de son `.cROM`
pendant la lecture. Sur une machine avec 8 GB, un projet avec un `.cROM` de 2 GB s'ouvre
confortablement ; pour les plus grands projets, ouvrez le `.cROM` plutôt que le `.cRZ`.
L'enregistrement n'a besoin que d'un peu plus que le projet lui-même (voir "Enregistrer").

L'ouverture d'un projet démarre toujours dans la vue des frames : `Éditer sprite` et
`Sél. capture` sont désactivés, une sélection de capture de sprite en attente est abandonnée, et
la sélection du navigateur de masques recommence au masque de la première frame.
