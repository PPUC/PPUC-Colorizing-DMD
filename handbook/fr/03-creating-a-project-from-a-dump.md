# Créer un projet à partir d'un dump

`Fichier -> Nouveau projet depuis un dump...` crée un nouveau projet avec les frames d'un dump
de frames, comme le fait `New project` de l'éditeur Win32.

## Le dump

Un dump de frames est un fichier texte. Chaque frame est

- une ligne avec l'heure d'arrivée de la frame, en millisecondes, sous forme de nombre
  hexadécimal : `0x` et jusqu'à 8 chiffres (`0x29D89DCF`). `0X` et un `x` seul sont aussi
  acceptés ;
- une ligne par rangée de la frame, un chiffre hexadécimal par pixel : la nuance du pixel, `0`
  à `F`, en majuscules ou en minuscules.

Des lignes vides peuvent se trouver entre les frames. Les lignes se terminent par LF ou CRLF ;
les blancs autour d'une ligne et une marque d'ordre des octets au début du fichier sont ignorés.

Le dump peut être compressé : un fichier gzip (`.gz`) ou une archive zip (`.zip`) est
décompressé pendant la lecture, rien n'est décompressé sur le disque. Le type est déterminé par
le contenu du fichier, pas par son nom. Dans un zip, c'est le premier fichier dont le nom se
termine par `.txt` mais pas par `.lum.txt` (un dump de luminance, voir ci-dessous), `.565.txt` ou
`.888.txt` (un dump en couleurs, voir "Testeur de frames") qui est lu,
ou son premier fichier si aucun ne se termine par `.txt`. Cela vaut partout où un dump est
chargé : ici, pour `Ajouter des frames depuis un dump...` et dans le testeur de frames.

Toutes les frames d'un dump ont la taille de sa première frame. Quatre tailles sont acceptées :

| Dump | Projet |
| --- | --- |
| 128x32 | projet ordinaire, 128x32 avec un HD 256x64 facultatif |
| 128x16 | projet ordinaire ; chaque frame est stockée au milieu d'une frame 128x32, avec 8 lignes noires au-dessus et en dessous |
| 192x64 | projet avec des frames originales en 192x64 |
| 256x64 | projet avec des frames originales en 256x64 ; chaque frame reçoit l'image 256x64 dont le runtime a besoin |

Le projet a 16 couleurs originales si une frame du dump a une nuance supérieure à 3, sinon 4.

Vérifié avec un vrai dump 128x16 (`hook_501`, 12838 frames, 10476 différentes, nuances 0 à 3) :
le nouveau projet est un projet 128x32 à 4 couleurs dont les frames ont les 16 lignes du dump
dans les lignes 8 à 23 ; il s'enregistre, se recharge à l'identique octet par octet, et
libserum identifie chaque frame du dump. L'éditeur Win32 stockait le projet `hook_501` existant
de la même manière (chacun de ses masques couvre les lignes 0 à 7 et 24 à 31). Les hôtes qui
complètent une frame 128x16 pour libserum la centrent de la même manière (DMDext :
`CenterFrame`, 8 lignes au-dessus) ; libserum lui-même ne complète pas.
Les frames que le filtre écarte comptent aussi pour cela.

Le fichier est lu strictement. Tout ce qui n'est ni une ligne d'heure, ni une ligne de la
largeur du dump, ni une ligne vide est une erreur, de même qu'une frame avec plus ou moins de
lignes que la première (les frames de tailles différentes dans un même dump ne sont pas prises
en charge). Le message nomme la ligne, et la colonne pour un caractère qui n'est pas un chiffre
hexadécimal.

Un dump endommagé plus loin reste utilisable : la boîte de dialogue nomme la ligne où le dommage
commence et sa raison, et propose les frames qui le précèdent. Cela arrive quand un DMD est éteint,
ou son support de stockage retiré, pendant l'enregistrement : la fin du fichier n'a pas été écrite
et contient à la place des restes de fichiers plus anciens. Ce qui suit le dommage n'est jamais lu,
même si cela ressemble à des frames, car cela peut venir d'un autre enregistrement. Si la première
frame est déjà endommagée, rien n'est importé. Une dernière frame coupée ou endommagée, sans frame
après elle, est écartée aussi, et la boîte de dialogue nomme sa ligne. (L'éditeur Win32 s'arrête
sans rien dire au premier caractère qu'il ne peut pas lire et prend les frames qui le précèdent.)

La lecture ne charge pas le fichier en mémoire ; un dump de 100 MB est lu en bien moins d'une
seconde et seules les frames conservées sont gardées.

## Le dump de luminance

libdmdutil peut enregistrer un second dump de la même partie, le dump de luminance
(`<name>.lum.txt`). Il a la même structure avec deux chiffres hexadécimaux par pixel : la
luminosité du pixel, `00` à `FF`, telle que l'écran l'a montrée, là où le dump a la nuance
envoyée par la machine. Lu avec le dump, il donne une image à chaque frame du projet : la
luminosité en gris, à la place de l'originale dans les couleurs originales simples. Ce qui
identifie une frame reste la frame du dump.

Le dump de luminance est facultatif (`Dump de luminance` dans la boîte de dialogue). Il est
proposé quand il accompagne le dump :

- le dump est un zip qui contient aussi un fichier dont le nom se termine par `.lum.txt` : le
  zip est les deux ;
- un fichier nommé comme le dump avec `.lum` avant son `.txt` se trouve à côté de lui
  (`game.txt` et `game.lum.txt`, `game.txt.gz` et `game.lum.txt.gz`).

Il peut être compressé comme le dump, doit avoir des frames de la taille de celles du dump, et
est lu aussi strictement ; une erreur dans ce fichier est affichée sous la forme
`luminance dump, line N: ...` et rien n'est importé, car les frames qui la suivent recevraient de
fausses images. `Aucun` lit le dump sans lui.

Les deux dumps ne contiennent pas les mêmes frames une à une. Un écran a un bit par pixel et
produit ses nuances en allumant un pixel dans certaines de ses sous-frames (376 par seconde
sur un Gottlieb System 3, 122 sur WPC). PinMAME construit les deux images à partir de ces
sous-frames : la frame du dump compte les dernières d'entre elles, la frame de luminance est
un filtre passe-bas sur un plus grand nombre (26 sur Gottlieb, 9 sur WPC), ce qui est la
luminosité que l'œil perçoit. La luminosité change à presque chaque sous-frame pendant qu'une
image apparaît et disparaît ; le dump de luminance a donc plus de frames (un enregistrement de
`stargat5` : 16633 frames dans le dump, 57928 dans le dump de luminance). Chaque frame de
luminance est une image complète ; ce ne sont pas des parties à additionner.

Les deux dumps portent les heures de la même horloge, et c'est ainsi qu'ils sont réunis. Le
filtre met la luminance en retard : elle montre une image environ 27 ms après que le dump l'a.
Une frame reçoit donc la frame de luminance qui était affichée 27 ms après elle, c'est-à-dire
la dernière dont l'heure est au plus celle de la frame plus 27 ms. Mesuré sur l'enregistrement
de `stargat5`, c'est à ce retard que la luminosité est la plus uniforme dans chaque nuance
d'une frame. Une frame sans frame de luminance aussi tôt reçoit la première. Là où les heures
des deux dumps reculent, un nouvel enregistrement commence dans les deux.

Un dump de luminance a jusqu'à 256 luminosités, mais un écran n'en tient que quelques-unes :
un pixel est allumé dans une part fixe des sous-frames, et toute autre valeur est une valeur
qu'il traverse en s'allumant ou en s'éteignant. Un écran Gottlieb System 3 en tient six :
éteint, 1/8, 1/3, 3/8, 2/3 et plein (trouvées dans l'enregistrement de `stargat5` comme les
seules valeurs qu'un pixel garde 60 ms et plus ; ses images fixes utilisent éteint, 1/8, 3/8 et
plein). Le dump a 4 nuances pour elles : 1/3, 3/8 et 2/3 sont toutes la nuance 2. Les écrans à
quatre nuances régulières (WPC, Data East) tiennent éteint, 1/3, 2/3 et plein, qui font partie
des six. `Réduire les images de luminance aux 6 luminosités de l'écran`, activée par défaut,
donne à chaque pixel la plus proche des six, si bien que les images ont 6 gris ; désactivée,
elles gardent les valeurs du dump de luminance. Un écran avec plus de luminosités (16 nuances)
s'importe mieux avec l'option désactivée.

Le filtre et la suppression des frames répétées ne regardent que le dump, comme sans dump de
luminance : les mêmes frames sont conservées, et une frame qui apparaît plusieurs fois reçoit
l'image de l'occurrence conservée.

## La boîte de dialogue

Une fois le fichier choisi, la boîte de dialogue le lit immédiatement et affiche

- ce qu'elle a trouvé : la taille des frames, 4 ou 16 couleurs et le nombre de frames, et
  `images du dump de luminance en N gris` si un tel dump est lu avec lui : N est le nombre de
  luminosités différentes dans les images des frames conservées ;
- ce qui serait fait : `N lues, a doublons, b trop courtes, c avec trop de couleurs, e pour le
  projet`.

Rien n'est modifié avant d'appuyer sur `Créer le projet`.

- `Nom de ROM` est proposé d'après le nom du fichier jusqu'à son premier point. C'est le nom
  sous lequel le runtime cherche la colorisation et le nom qu'`Enregistrer` propose pour les
  fichiers. Il a de 1 à 63 caractères, sans accents, et aucun de `/ \ : * ? " < > |` ; tant
  qu'il n'est pas utilisable, la ligne en dessous indique pourquoi et `Créer le projet` est
  désactivé.
- `Ignorer les frames de transition (WPC) affichées au plus N ms` (5 à 100, 20 par défaut ;
  désactivé par défaut). Pendant qu'un écran WPC passe d'une image à la suivante, il affiche un
  instant un mélange des deux : il construit ses nuances à partir de plusieurs sous-frames, dont
  certaines proviennent encore de l'ancienne image. Un dump enregistre ces frames fantômes ;
  dans une animation fluide, souvent une frame sur deux en est une. Une frame est considérée
  comme telle quand, comparée aux frames lues avant et après elle, chaque pixel identique dans
  les deux a cette nuance, chaque pixel qui passe d'une nuance à une autre a une seule et même
  nuance partout où ce changement se produit, et pour au moins un tel changement cette nuance se
  situe entre l'ancienne et la nouvelle. Ce critère est vérifié en premier, dans l'ordre propre
  du dump. Un vrai fondu fait de pas très courts peut avoir le même aspect : comparez le nombre
  de frames avec l'option activée et désactivée (`Relire le dump`), et baissez la limite si
  nécessaire. Sur un dump WPC de 12264 frames, elle en a écarté 5887, et 4201 frames sont
  entrées dans le projet au lieu de 8469. Cela ne peut se faire qu'ici, pendant la lecture du
  dump : il faut les frames dans l'ordre où la machine les a affichées. Un projet garde chaque
  image une seule fois (les répétitions sont écartées, voir ci-dessous), si bien que les frames
  voisines d'une frame dans la liste des frames ne sont pas celles affichées juste avant et
  après elle. Un projet créé sans l'option garde ses frames fantômes : créez-le à nouveau à
  partir du dump. Ajouter un dump à un projet (`Ajouter des frames depuis un dump`) avec l'option
  activée empêche l'entrée de nouvelles frames fantômes, pas celles que le projet a déjà.
- `Ignorer les frames affichées moins de N ms` (5 à 3000). Une frame est affichée jusqu'à
  l'arrivée de la frame suivante du dump. Une frame dont la durée ne peut pas être déterminée
  est comptée pour 30 ms et n'est jamais écartée par ce critère : la dernière frame, une frame
  suivie d'une heure antérieure, et une frame suivie d'un écart de plus de 4000 ms.
- `Ignorer les frames de plus de N nuances` (1 à 16) : les frames avec beaucoup de nuances sont
  surtout des fondus entre deux images.
- Les frames répétées sont toujours écartées : parmi les frames ayant la même image, la première
  qui passe le filtre reste, avec sa propre durée ; la durée des répétitions n'est pas ajoutée.
- `Relire le dump` lit le fichier avec les options telles qu'elles sont maintenant. Modifier une
  option rend le résultat affiché périmé : la boîte de dialogue le signale et `Créer le projet`
  reste désactivé jusqu'à ce que le dump ait été relu.
- `Arrêter` termine la lecture ; fermer la boîte de dialogue aussi. Une barre montre où elle en
  est.
- `Choisir...` prend un autre fichier.
- `Dump de luminance` : le dump de luminance lu avec le dump, voir ci-dessus. Son `Choisir...`
  prend un fichier, `Aucun` lit le dump sans dump de luminance. L'un comme l'autre relit le
  dump.
- `Réduire les images de luminance aux 6 luminosités de l'écran` : voir ci-dessus. Seulement
  avec un dump de luminance.

Le filtre est appliqué dans cet ordre, comme dans l'éditeur Win32 : durée, nuances,
répétition. Une frame comptée comme trop courte n'est pas comptée pour ses nuances.

## Le nouveau projet

- Chaque frame est non colorisée : son image est l'originale dans les couleurs originales
  simples (une rampe du noir à la couleur la plus claire), ou, avec un dump de luminance, la
  luminosité de sa frame de luminance en gris (dans un projet avec des frames 256x64, sur le
  plan 256x64), sans masque de comparaison, sans
  mode forme, sans zone dynamique, sans arrière-plan, sans sprite, sans déclencheur, sans
  rotation de couleurs.
- Aucun masque de comparaison, sprite, arrière-plan, section ni jeu de couleurs. La palette 0
  commence avec les couleurs originales simples, qui sont aussi les couleurs d'édition.
- L'en-tête du fichier est en révision 20.
- Le projet n'a pas encore de fichiers : le titre de la fenêtre indique
  `<ROM name> (pas encore enregistré)`, et le premier `Enregistrer` demande où (voir
  "Enregistrer"). Il n'est pas dans `Projets récents` avant cela.
- Une frame de moins de 15 ms est marquée `inactive` dans la liste des frames jusqu'à ce qu'elle
  soit colorisée, comme dans tout projet (voir "Liste des frames"). Le runtime l'identifie et
  n'affiche rien de nouveau pour elle.

Si le projet ouvert a des modifications non enregistrées, l'éditeur demande avant qu'il soit
remplacé (Enregistrer, Abandonner les modifications ou Annuler, voir "Ouvrir des projets").

Vérifié avec libserum : un projet créé à partir d'un dump se charge, et chaque frame conservée
du dump est identifiée comme sa propre frame (le dump de `smb3`, 25127 frames, dont 21671
différentes : toutes les 21671).

Non vérifié : il n'existe pas de fichier d'un projet fraîchement créé par l'éditeur Win32 avec
lequel comparer. Ce que contient un nouveau projet a été tiré du source Win32
(`CopyTXTFrames2Frame`, `Init_cFrame_Palette2`, `InitVariables`) et suppose un éditeur Win32
fraîchement démarré, dont les champs du `.cRP` sont tous à zéro ; un éditeur Win32 qui avait un
autre projet ouvert auparavant garde dans le nouveau les jeux de couleurs, les noms de masques
et les réglages de dessin de ce projet. Une valeur diffère volontairement : dans un projet avec
des frames 256x64, les limites inutilisées des emplacements de sprite d'une frame couvrent toute
la frame 256x64, là où l'éditeur Win32 écrit 128x32.
