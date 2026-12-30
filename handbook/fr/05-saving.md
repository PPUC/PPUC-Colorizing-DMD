# Enregistrer

Utilisez `Fichier -> Enregistrer` ou le raccourci standard d'enregistrement. Un enregistrement
écrit le fichier de projet, `<name>.cdmd` (voir "Fichiers de projet").

Un projet sans fichier de projet (un nouveau, voir "Créer un projet à partir d'un dump", ou un
projet converti depuis les fichiers d'un éditeur précédent, voir "Ouvrir des projets") en reçoit
un à son premier enregistrement : `Enregistrer` et `Enregistrer sous...` demandent alors où
l'écrire, en proposant `<ROM name>.cdmd` dans le dossier du dump pour un nouveau projet et
`<name>.cdmd` à côté des fichiers dont il provient pour un projet converti. Si la question est
annulée, rien n'est écrit et le projet reste tel qu'il était.
Après le premier enregistrement, le titre de la fenêtre affiche le nom du fichier, le fichier de
projet figure dans `Fichier -> Projets récents`, et `Enregistrer` y écrit sans demander.

Utilisez `Fichier -> Enregistrer sous...` pour enregistrer le projet sous un nouveau nom ;
l'application demande le `.cdmd` à écrire.

Chaque enregistrement note, pour chaque frame, masque de comparaison, arrière-plan, sprite et
palette modifié depuis le dernier enregistrement, qui l'a modifié (`Votre nom` dans
`Réglages -> Projets`) et quand. Ce qui n'a pas changé garde ce qu'il avait. Une modification
défaite à la main compte quand même comme une modification.

Utilisez `Fichier -> Exporter la frame courante en PNG...` pour exporter la frame courante en
PNG. L'image est la sortie de libserum pour la frame, celle qu'une machine affiche, pas le rendu
propre de l'éditeur ; voir "Vue Runtime" pour la façon dont elle est produite. Le plan exporté
est :

- avec la vue Runtime activée, le plan qu'elle affiche ;
- sinon le plan du mode d'édition : le plan de 32 lignes en mode SD et le plan de 64 lignes en
  mode HD. Le plan de 64 lignes existe pour chaque frame ; pour une frame sans HD, c'est la mise
  à l'échelle par libserum de l'image 128x32 ;
- le plan unique d'un projet avec des frames originales en 256x64 ou 192x64.

Le nom de fichier proposé se termine par `_sd` ou `_hd`, ou par `_256x64` ou `_192x64`.
`Forme des pixels` et
`Taille des pixels` des Réglages s'appliquent. L'arrière-plan attribué fait toujours partie de
l'image : `Voir le fond` est un réglage du canevas d'édition et n'a aucun effet sur l'export.

Si libserum n'a pas d'image pour la frame, rien n'est écrit et aucune boîte de dialogue de
fichier n'apparaît. La barre d'état indique pourquoi : `La frame N n'est pas exportée :` suivi de
la raison que donne la vue Runtime pour la frame (la frame est inactive et ignorée, il lui manque
ses données 256x64, ou le texte d'erreur propre à libserum). Le rendu propre de l'éditeur n'est
jamais écrit à sa place : un fichier montrerait alors ce qu'aucune machine n'affiche. Il n'y a
plus d'export séparé du rendu de l'éditeur. Il ne servait à rien que l'export du runtime ne fasse
pas : les frames pour lesquelles libserum ne rend rien sont des frames sans rien de colorisé à
montrer (une frame inactive est une frame qui n'est pas colorisée, une frame 256x64 sans ses
données est noire), et l'image d'un arrière-plan est exportée par `Exporter le fond`.

Utilisez `Fichier -> Exporter des frames en PNG...` pour exporter plusieurs frames à la fois, un
fichier PNG par frame dans un dossier, nommés comme ci-dessus (`..._frame_0042_sd.png`). La
fenêtre définit :

- les frames : les frames sélectionnées dans la liste des frames, ou une plage d'un numéro de
  frame à un autre (elle commence comme l'étendue de la sélection, ou comme la frame courante) ;
- l'image :
  - `Comme affichée, avec l'arrière-plan` : l'image de libserum, la même que celle qu'écrit
    `Exporter la frame courante en PNG`, pour montrer les frames à quelqu'un ;
  - `Contenu de la frame seulement, arrière-plan transparent` : l'image propre de la frame comme
    source pour un outil externe tel qu'un upscaler. Un pixel d'image est un pixel du DMD, dans
    les couleurs exactes de la frame, sans perte. Là où l'arrière-plan (l'image de l'arrière-plan
    attribué ou la scène d'arrière-plan que la frame démarre) transparaît, le pixel est
    transparent à la place. Les sprites sont laissés de côté, et `Forme des pixels` et
    `Taille des pixels` ne s'appliquent pas. Réimportées dans la frame, les couleurs reviennent
    inchangées ; un pixel transparent est importé en noir, ce qui ne se voit pas là où
    l'arrière-plan transparaît ;
- le plan : 128x32 ou 256x64 dans un projet qui a les deux ;
- le dossier ; il est mémorisé pour l'export suivant.

Si des fichiers de mêmes noms se trouvent déjà dans le dossier, l'éditeur demande avant de les
remplacer. Les frames pour lesquelles libserum n'a pas d'image sont laissées de côté et listées
à la fin. `Annuler` dans la fenêtre de progression arrête l'export ; les fichiers écrits jusque-là
restent.

## Importer des images et des clips vidéo

Les images entrent dans les frames comme dans la fenêtre Images de l'éditeur Win32. Sélectionnez
d'abord des frames, et sur le canevas les pixels qui reçoivent l'image (n'importe quel outil de
sélection ; sans sélection, toute la frame). Puis :

- `Fichier -> Importer une image dans les frames sélectionnées...` (ou `Importer une image` de
  la section Frame) : un PNG, BMP ou JPEG ;
- `Fichier -> Importer une image du presse-papiers...` : l'image du presse-papiers ;
- `Fichier -> Importer un clip vidéo dans les frames sélectionnées...` : un clip vidéo (MP4, MOV,
  MKV, AVI, WebM, MPEG, WMV, FLV ou un GIF animé ; lu avec ffmpeg, qui est fourni avec le plugin
  PUP, si bien qu'un paquet sans lui indique qu'il ne peut pas lire de clips) ;
- `Importer une image` de la section Arrière-plan : une image pour l'arrière-plan sélectionné.

La fenêtre `Importer une image` montre l'image et une zone de celle-ci aux proportions des
limites de la sélection, la partie qui est mise à l'échelle dans la sélection :

- la zone suit la souris (en pointillés) ; la molette de la souris l'agrandit ou la réduit, d'un
  pixel d'écran par cran, de dix avec `Shift`. Un clic la prend : la zone rose, que reçoit la
  sélection. `Image entière` reprend la plus grande zone ;
- un clic droit prend une zone de fin (bleue) : sur les frames sélectionnées, la zone se déplace
  alors et grandit ou rétrécit de la zone rose à la zone bleue (la copie défilante de l'éditeur
  Win32). `Pas de zone de fin` la supprime ;
- `Luminosité` (-50 à 50), `Contraste` (affiché comme facteur, 0.25 à 2.00) et `Flou` (0 à 10
  pixels) modifient l'image comme dans l'éditeur Win32 ; `Mise à l'échelle` vaut `Plus proche`
  (un pixel de l'image chacun, comme dans l'éditeur Win32) ou `Lissé`. Ils sont conservés pour
  l'import suivant ;
- `Destination` : la sélection des frames sélectionnées, ou l'arrière-plan sélectionné (le
  rectangle de la sélection, ou tout l'arrière-plan). Les plans : l'image 128x32 et l'image
  256x64 d'un projet ordinaire, l'une ou les deux ; une frame ou un arrière-plan sans HD le
  reçoit d'abord (comme `Créer HD` avec `Plus proche`), le "copy to extra resolution (create if
  needed)" de l'éditeur Win32. La sélection est reportée sur l'autre plan : doublée, ou divisée
  par deux là où l'un des pixels que couvre un pixel est sélectionné ;
- `La sélection reçoit` montre le résultat pour la première frame ; les pixels hors de la
  sélection, qui gardent les leurs, sont sombres ;
- `Zones enregistrées` garde la zone, la zone de fin et les réglages de l'image sous un nom dans
  le projet (les enregistrements de zone de recadrage de l'éditeur Win32) : saisissez un nom et
  `Enregistrer la zone` (un nom qui existe est remplacé), choisissez un nom dans la liste pour
  les reprendre, `Supprimer la zone` supprime celui choisi. Une zone enregistrée est conservée
  comme une partie de l'image, de sorte qu'elle convient à une image d'une autre taille, et elle
  garde les proportions de la sélection en cours. Les zones enregistrées font partie du projet
  dès qu'elles sont enregistrées, même quand la fenêtre est ensuite fermée sans importer ; ce ne
  sont pas des étapes d'annulation. Les enregistrements de zone de recadrage de l'éditeur Win32
  étaient conservés en pixels d'écran de sa fenêtre et ne peuvent pas être repris : ils restent
  dans le projet tels quels, inutilisés.

Pour un clip vidéo, la fenêtre comporte aussi le temps du clip : le curseur, `◀` et `▶` reculent
ou avancent de l'unité choisie (`Heure`, `Minute`, `Seconde` ou `Image`), et les frames
sélectionnées suivantes reçoivent le clip au fil de la lecture des frames (la durée de chaque
frame plus loin, comme le fait l'éditeur Win32), une image toutes les 5 à 3000 ms, ou cette
image, pour toutes.

`Importer` écrit les frames dans leur ordre, chaque frame étant une étape d'annulation. Les
frames dont le temps dépasse la fin du clip restent telles quelles ; la barre d'état indique
combien, et combien de frames HD ont été créées. Un long import affiche sa progression et peut
être annulé ; les frames faites jusque-là gardent leurs images.

La fenêtre reste ouverte après `Importer`, avec l'image, le temps du clip, les zones et les
réglages tels qu'ils étaient, jusqu'à `Fermer`. Elle ne bloque pas l'éditeur : annulez un essai,
regardez les frames, sélectionnez d'autres frames ou une autre partie du canevas, et importez à
nouveau. Chaque `Importer` va dans ce qui est sélectionné dans l'éditeur à ce moment (frames,
sélection du canevas, arrière-plan) ; quand la fenêtre redevient la fenêtre active,
`Destination` et `La sélection reçoit` le montrent, et la zone garde sa place et sa largeur et
prend les proportions de la nouvelle sélection. Ouvrir un autre projet ferme la fenêtre.

## Projets décompressés

Utilisez `Fichier -> Enregistrer décompressé sous...` pour enregistrer le projet comme un
dossier au lieu d'un fichier. Il demande un dossier : un dossier qui contient déjà un projet
décompressé reçoit ce projet (l'éditeur demande d'abord), tout autre reçoit le dossier du projet
`<nom>.cdmd`. Le dossier du projet est nommé comme un fichier de projet (`<nom>.cdmd`), avec
les mêmes parties que le fichier de projet, chacune dans son propre fichier : `manifest.json`,
`order.json`, un fichier par frame dans `frames/`, par masque de comparaison dans `masks/`, par
arrière-plan dans `backgrounds/` et par sprite dans `sprites/`. Un tel dossier est fait pour un
gestionnaire de versions comme git : faites un commit du dossier, et chaque modification peut
être suivie et annulée.

- Ensuite, `Enregistrer` écrit dans le dossier. Un enregistrement ne réécrit que les fichiers
  dont le contenu a changé et supprime les fichiers des frames, masques, arrière-plans et
  sprites que le projet n'a plus, de sorte que le gestionnaire de versions voit exactement ce
  qui a changé.
- Tous les autres fichiers du dossier restent tels quels : `.git`, un `README`, un
  `.gitattributes`.
- Le `.gitignore` du dossier reçoit la ligne `*.cdmd`, pour que git laisse de côté les fichiers
  de projet qui se trouvent dans le dossier, par exemple une copie compressée. Ses autres lignes
  restent. Une ligne sur `*.cdmd` que vous avez écrite vous-même l'emporte, par exemple
  `!*.cdmd` pour les ajouter aux commits.
- `Fichier -> Ouvrir un projet décompressé...` ouvre un tel dossier (choisissez le dossier
  lui-même) ; il figure dans `Fichier -> Projets récents` comme un fichier de projet.
- `Enregistrer sous...` écrit de nouveau un fichier de projet ; le dossier reste tel quel.
- La sauvegarde automatique d'un projet décompressé est un fichier de projet à côté du dossier
  (voir « Sauvegarde automatique et récupération »).
- Un projet décompressé prend un peu plus de place sur le disque qu'un fichier de projet, qui
  est compressé.

## Enregistrer sur GitHub

`Fichier -> Enregistrer sur GitHub...` enregistre le projet et l'envoie en commit dans un dépôt
privé sur GitHub, avec le compte GitHub auquel l'éditeur se connecte pour les projets d'équipe
(voir « Travailler en équipe »). Rien d'autre que l'éditeur n'est à installer : il envoie
lui-même le commit à GitHub.

- La fenêtre demande le dépôt : `Nouveau dépôt privé` en crée un dans votre compte sous le nom
  donné (le nom du projet est proposé), `Dépôt` en prend un qui existe déjà (`propriétaire/nom`
  ou son adresse) et dans lequel vous pouvez pousser.
- `Chaque enregistrement fait aussi un commit dans ce dépôt` : dès lors, chaque `Enregistrer`
  fait aussi un commit du projet là-bas. Sans cette option, seul
  `Enregistrer sur GitHub...` fait un commit. Les sauvegardes automatiques ne font jamais de
  commit.
- Le message du commit est le message facultatif donné, sinon `Enregistrement de <nom>`, suivi
  des étapes depuis le dernier enregistrement, telles que l'annulation les nomme (`(frame 12)`,
  le nom de l'étape d'un plugin) : l'historique du dépôt sur GitHub montre ce qui a été fait à
  chaque enregistrement, et chaque version peut y être consultée et restaurée.
- Le dépôt contient le projet comme un projet décompressé (voir « Projets décompressés »), que
  le projet soit enregistré comme fichier ou comme dossier. Les autres fichiers du dépôt (son
  `README`) restent tels quels ; un dépôt sans `.gitignore` en reçoit un qui laisse de côté les
  fichiers de projet (`*.cdmd`). Un clone du dépôt est un projet décompressé que l'éditeur ouvre.
- Une copie du projet (`Enregistrer sous...`, `Enregistrer décompressé sous...`, ou le fichier
  copié) ne fait pas de commit dans le dépôt du projet sans qu'on vous le demande. À son premier
  enregistrement, l'éditeur demande si c'est `Le même projet`, qui continue d'y faire ses
  commits, ou `Une copie`, qui n'en fait nulle part tant que `Enregistrer sur GitHub...` ne lui
  donne pas son propre dépôt. Il pose la même question une fois pour un fichier de projet que
  vous avez déplacé ou renommé, et une fois pour chaque projet qu'une version antérieure de
  l'éditeur a enregistré sur GitHub.
- Le dépôt et le choix sont conservés sur cet ordinateur pour le fichier de projet ; un fichier
  de projet
  transmis à quelqu'un d'autre ne fait de commit nulle part. Sur un autre ordinateur,
  `Ouvrir depuis GitHub...` (ci-dessous) relie de nouveau le projet à son dépôt.
- Le projet est toujours enregistré d'abord ; si le commit échoue (pas de réseau, pas d'accès
  au dépôt, ou quelqu'un d'autre y a poussé entre-temps), l'éditeur dit pourquoi et le projet
  reste enregistré. Un commit sans changement n'est pas fait.
- Vous pouvez continuer à travailler et enregistrer de nouveau pendant qu'un commit est encore en
  cours d'envoi : les commits sont envoyés l'un après l'autre.
- Sans connexion, `Enregistrer sur GitHub...` demande d'abord de se connecter, et le commit
  automatique après `Enregistrer` est omis avec une note dans la barre d'état.

### Ouvrir depuis GitHub, autres ordinateurs et versions antérieures

`Fichier -> Ouvrir depuis GitHub...` ouvre sur cet ordinateur un projet enregistré sur GitHub,
par exemple sur un deuxième ordinateur, ou après la perte d'une version ici. Choisissez le
dépôt dans la liste des vôtres (ceux dans lesquels vous pouvez pousser), ou saisissez-le ou
collez-le : `propriétaire/nom` ou son adresse (`https://github.com/propriétaire/nom`). Ses
versions s'affichent aussitôt (`Afficher les versions` les demande de nouveau) : les commits de
sa branche par défaut, la plus récente en premier, avec l'heure, l'auteur et la première ligne
de leur message. La plus récente est marquée `[la plus récente]`, les plus anciennes
`[point de restauration]`.

La fenêtre montre aussi où va le projet sur cet ordinateur (`Le projet va dans :`), et en
dessous si ce dossier est nouveau (créé par `Ouvrir`), contient déjà le projet ou existe avec
d'autres fichiers : celui d'une ouverture précédente, sinon un nouveau `<nom>.cdmd` dans le dossier des projets
(`<nom>_unpacked.cdmd` si le fichier de projet `<nom>.cdmd` s'y trouve : un dossier ne peut pas
porter son nom). `Changer...` en
choisit un autre : un dossier qui contient le projet est utilisé tel quel, tout autre reçoit le
dossier du projet. Le projet s'ouvre comme projet décompressé et fait ensuite ses commits dans le
dépôt.

- Si le dossier contient déjà la version choisie (elle y a été ouverte ou y a fait son commit),
  il est ouvert tel quel, sans téléchargement.
- Sinon la version est téléchargée dans le dossier : ses fichiers de projet sont remplacés
  (l'éditeur demande d'abord ; ce qui y a été enregistré sans commit est perdu), les autres
  fichiers restent.
- `Ouvrir` ouvre la version la plus récente, le projet tel qu'il a été enregistré en dernier.
- `Restaurer cette version` (pour un `[point de restauration]`) restaure le projet tel qu'il
  était alors : il s'ouvre avec des modifications non enregistrées, et le prochain
  enregistrement en fait la version la plus récente, avec `Restauration de la version ...` dans
  son message. Les versions suivantes restent dans l'historique du dépôt, si bien qu'une
  restauration s'annule en restaurant la plus récente.

`Fichier -> Restaurer une version antérieure...` est la même fenêtre pour le projet ouvert : son
dépôt et son dossier sont fixés, choisissez la version à laquelle revenir.

L'éditeur retient sur quelle version du dépôt le projet de cet ordinateur est basé :

- Ouvrir un projet dont le dépôt a une version plus récente (enregistrée entre-temps sur un
  autre ordinateur) le signale : ouvrez la plus récente avec `Ouvrir depuis GitHub...` avant de
  modifier celle-ci.
- Un commit est refusé tant que le dépôt a une version plus récente que celle sur laquelle le
  projet est basé, pour que le travail de l'autre ordinateur ne soit pas remplacé sans être vu.
  Le projet est enregistré ici ; l'éditeur demande s'il faut `Committer par-dessus` (cette
  version devient la plus récente, l'autre reste dans l'historique) ou pas maintenant.

## Comportement de l'enregistrement

- L'enregistrement se fait en arrière-plan. Un enregistrement terminé en un instant (environ
  0.3 s) n'affiche rien ; un plus long fait apparaître la fenêtre `Enregistrement du projet` :
  `Écriture du projet : N sur M parties` avec une barre, puis `Remplacement des fichiers du
  projet…`. Tant qu'elle est affichée, la fenêtre principale n'accepte absolument aucune
  saisie : rien ne peut être édité, aucun menu ni raccourci ne fonctionne, de sorte que le
  fichier contient exactement le projet tel qu'il était quand `Enregistrer` a été choisi. Le
  projet est enregistré à partir de ses blocs tels qu'ils sont en mémoire, sans copie de
  ceux-ci, si bien qu'un enregistrement n'a besoin que de peu de mémoire en plus du projet.
- `Annuler` (ou Escape, ou la fermeture de la petite fenêtre) arrête l'enregistrement : le
  fichier temporaire est supprimé, le fichier de projet sur le disque reste exactement tel qu'il
  était, le projet garde ses modifications non enregistrées, et la barre d'état indique
  `Enregistrement annulé : le fichier de projet sur le disque est inchangé`.
  Une fois que le fichier est en cours de remplacement, `Annuler` est désactivé.
- Le fichier est d'abord écrit entièrement à côté de sa cible (sous `<file>.saving`) puis mis à
  sa place, de sorte qu'un enregistrement échoué ou interrompu ne laisse pas de projet tronqué.
- Les parties sont compressées à un niveau rapide. GoT (34 000 frames, beaucoup avec HD)
  s'enregistre en environ 20 s en 500 MB, là où son `.cRZ` et son `.cRPX` prenaient 34 s pour
  546 MB ; `afm_113b` s'enregistre en 0.8 s en 8 MB.
- Le temps passé sur le projet est écrit tel que compté jusque-là (voir "Canevas").
- Les pixels HD que l'éditeur Win32 a laissés dans une frame ou un arrière-plan dont le HD est
  désactivé sont conservés jusqu'à ce que le HD soit créé ou supprimé pour celui-ci ici.
- Les données 96x32 d'un projet avec des frames originales en 192x64 ne sont pas conservées. Si
  les fichiers depuis lesquels il a été ouvert avaient des images 96x32 utilisées, le premier
  enregistrement demande d'abord (voir "Projets avec des frames originales en 192x64").
- Marque le projet comme enregistré après un enregistrement réussi.

Ce que l'éditeur transmet à libserum (dans la vue Runtime, le testeur de frames et l'export du
`.cROMc`) est le contenu d'un cROM de révision d'en-tête 21 et de version de format 1 (voir
"Fichiers de projet"), transmis directement, sans fichier :

- Les hashs d'identification des frames sont recalculés à partir de la frame originale, de son
  masque de comparaison et de son mode forme.
- L'indicateur "frame active" est recalculé : une frame de moins de 15 ms reste inactive jusqu'à
  ce qu'elle soit colorisée ou reçoive un contenu dynamique. La liste des frames marque les
  frames que le runtime ignore pour cette raison, voir "Liste des frames".
- Les pixels colorisés couverts par un masque dynamique sont écrits à 0, comme le fait l'éditeur
  Win32, sur le plan de la frame de la ROM. Le plan HD d'un projet ordinaire est écrit tel quel :
  son masque dynamique HD stocké n'est utilisé ni par le runtime ni par l'éditeur (voir "Masques
  dynamiques"), si bien que l'image HD est jouée telle que le canevas l'affiche.
- Les blocs 96x32 d'un projet avec des frames originales en 192x64 sont écrits comme "pas de
  données extra".

## Exporter un GIF animé

`Fichier -> Exporter un GIF animé` écrit les frames sélectionnées, dans l'ordre des frames, sous
forme de GIF animé qui boucle, comme l'export GIF de CDMD. Ses entrées indiquent ce que contient
chaque image :

- `Frames colorisées...` : l'image que l'éditeur compose sur le plan affiché par le canevas (SD
  ou HD ; le plan natif d'un projet 256x64 ou 192x64). Chaque frame doit avoir ce plan.
  Maintenir `Shift` en la choisissant ajoute les originaux, comme le faisait le Shift+clic de
  l'éditeur Win32.
- `Avec les originaux...` : chaque frame originale au-dessus de son image colorisée, dans les
  nuances dans lesquelles l'éditeur affiche les originaux.
- `Les deux plans...` : l'image 128x32 au-dessus de l'image 256x64, comme le GIF de l'éditeur
  Win32 pour un projet qui a les deux. Une frame sans image 256x64 laisse sa partie noire ;
  quand aucune des frames n'en a, il n'y a que l'image 128x32.
- `Originaux et les deux plans...` : l'originale, l'image 128x32 et l'image 256x64.

Les deux entrées avec `deux plans` ne sont présentes que dans un projet avec un plan 128x32 et un
plan 256x64.
Les parties sont espacées de 15 pixels d'image avec la même taille de point, les plus étroites
centrées :

- Les images colorisées ont l'arrière-plan quand le calque d'arrière-plan du canevas est activé.
- Comme dans l'éditeur Win32, chaque pixel de frame devient un point de 4x4 pixels d'image sans
  ses coins, avec un espace noir de un : 5 pixels d'image par pixel de frame sur chaque plan, de
  sorte qu'une image 128x32 fait 640x160 et une image 256x64 1280x320.
- Les rotations de couleurs avancent comme dans l'aperçu de l'éditeur : une image à chaque pas
  pendant la durée de la frame ; elles recommencent à chaque frame.
- Chaque image s'affiche pendant la durée de sa frame ou jusqu'au pas de rotation suivant. Le GIF
  compte le temps en 1/100 s : les durées sont arrondies au fur et à mesure qu'elles
  s'additionnent, si bien que le total reste juste. Une image qui s'afficherait moins de
  2/100 s (que les visionneuses étirent à environ 1/10 s), comme une frame de moins de 15 ms,
  est laissée de côté et son temps est donné à l'image suivante.
- Une image de plus de 256 couleurs garde ses 255 couleurs les plus fréquentes ; les autres
  pixels prennent la plus proche d'entre elles.
- L'export affiche sa progression et peut être annulé ; un fichier existant n'est remplacé que
  lorsque le nouveau est complet.

## Exporter le .cROMc

`Fichier -> Exporter .cROMc...` écrit le fichier qu'une machine charge, `<rom>.cROMc`, proposé à
côté du projet. libserum le produit à partir du projet.

Le `.cROMc` est le seul fichier dont un joueur a besoin et le seul que libserum 3.0 charge : un
`.cROM` ou un `.cRZ` dans le dossier de la colorisation n'est plus chargé, et le journal de
libserum le signale. Publiez un `.cROMc` exporté par cet éditeur,
et demandez aux joueurs de retirer du dossier les anciens fichiers d'une colorisation. Les
colorisations de Serum v1 (64 couleurs par frame, les projets de l'éditeur Win32 antérieurs au
RGB565) ne sont plus jouées ; ouvrez un tel projet dans cet éditeur et exportez un `.cROMc`.

Un `.cROMc` appartient à la libserum qui le produit : celle de l'éditeur
(`Aide -> À propos de PPUC Colorizing DMD` la nomme). Une machine a besoin de libserum 3.0 ou
ultérieur pour le charger ; libserum 2.8 et les versions de développement antérieures à 3.0
(2.99.x) ne peuvent pas le lire. Mettez à jour la libserum de la machine.

- L'export demande sa version ; voir "La version d'un export" plus bas.
- L'export est signé avec votre clé de signature, sauf si le projet le désactive, et le premier
  export signé ajoute l'avis de signature du projet ; voir "Signature".
- Le projet est pris tel qu'il est dans l'éditeur, enregistré ou non, et transmis directement à
  libserum, sans `.cROM` sur le disque. Il porte les scènes et les réglages de mise à l'échelle
  du projet (voir "Scènes et mise à l'échelle"), qui sont donc dans le `.cROMc`. Uniquement pour
  un projet qui n'en a pas (un projet de l'éditeur Win32 pas encore ouvert avec des scènes), le
  `<rom>.pup.csv` et le `scaling.txt` du dossier du projet y sont joints, s'ils s'y trouvent
  (quelle que soit la casse des lettres) ; la barre d'état les nomme alors. libserum lui-même ne
  lit ni l'un ni l'autre à côté d'un `.cROMc`.
- Les masques de comparaison, arrière-plans et sprites qu'aucune frame ne nomme (marqués
  `Inutilisé` dans la barre latérale gauche) sont laissés de côté : libserum ne les regarde
  jamais. Les autres sont renumérotés dans le `.cROMc`, dans leur ordre ; le projet garde ses
  propres numéros. La barre d'état indique combien ont été laissés de côté. Un sprite ou un
  arrière-plan destiné à être réutilisé plus tard n'est donc pas dans le `.cROMc` tant qu'aucune
  frame ne le nomme.
- La partie de libserum ne peut pas être interrompue et prend d'environ une seconde à une
  demi-minute pour les grands projets HD.
- Un fichier existant n'est remplacé qu'une fois le nouveau complet. Un nom de cible autre que
  `<rom>.cROMc` est permis ; la barre d'état rappelle que libserum cherche `<rom>.cROMc`.
- La vue Runtime est désactivée pour l'export et réactivée ensuite ; la lecture s'arrête.
- Sous Windows, libserum ouvre les fichiers par des chemins dans la page de code du système. Si
  le dossier temporaire contient d'autres caractères (un nom d'utilisateur dans une autre
  écriture) et que Windows ne garde pas de nom court pour lui, l'export travaille dans
  `%ProgramData%\PPUC-Colorizing-DMD` à la place et supprime ses fichiers ensuite.
Pour un projet non édité, le résultat était octet pour octet le `.cROMc` que libserum jusqu'à
2.99.13 générait à partir du `.cROM` du projet (vérifié sur `afm_113b`, `hook_501`, `trn_174h`,
`smb3` et le `frankst1` en 192x64).

### La version d'un export

Avant la boîte de dialogue de fichier, l'export demande une version, avec une suggestion déjà
saisie et ce sur quoi elle se fonde : combien de frames sont colorisées, combien ont changé depuis
le dernier export, et le temps passé sur le projet (affiché, mais non pris en compte).

- Le premier export reçoit de 0.01 à 0.95, selon la part de frames colorisées. Les frames vides,
  celles que le runtime saute et l'avis de signature ne comptent pas. Une frame laissée dans ses
  couleurs d'origine compte comme non colorisée.
- 1.0 n'est jamais suggéré : c'est à vous de dire qu'une colorisation est terminée. Saisissez-le
  quand elle l'est.
- En dessous de 1.0, chaque export avec des modifications ajoute 0.01, ou plus si la part de
  frames colorisées a davantage augmenté.
- À partir de 1.0, des modifications sur un dixième des frames ou plus augmentent le deuxième
  nombre (1.2 devient 1.3), moins que cela le troisième (1.2 devient 1.2.1). Une frame compte aussi
  comme modifiée quand son masque de comparaison, son arrière-plan ou l'un de ses sprites l'est.
- Sans modification, la version reste, et une version d'une autre forme ("final") est suggérée
  de nouveau telle quelle.

Saisissez toute autre version jusqu'à 32 caractères, ou aucune. Le `.cROMc` la nomme, lisible à
son début (voir "Licence" dans "Fichiers de projet"), et le projet la garde pour la suggestion
suivante : enregistrez donc le projet après l'export. Dans un projet d'équipe, chaque copie ne
connaît que ses propres exports. L'export d'un `.cROMc` modifié pour les tests ne demande rien et
garde la dernière version.

## Sauvegarde automatique et récupération

Toutes les 10 minutes, comme dans CDMD, un projet dont des modifications n'ont pas encore été
sauvegardées automatiquement est écrit dans `<name>(auto).cdmd` à côté de son fichier de projet
(`afm_113b(auto).cdmd` pour `afm_113b.cdmd`), compressé comme lors d'un enregistrement. Un projet
sans fichier de projet (un nouveau, ou un projet converti depuis les fichiers d'un éditeur
précédent) est sauvegardé automatiquement sous son nom de ROM dans le dossier propre de
l'éditeur (sous Windows `%LOCALAPPDATA%\ppuc.org\PPUC Colorizing DMD\autosave`, sous macOS
`~/Library/Application Support/ppuc.org/PPUC Colorizing DMD/autosave`, sous Linux
`~/.local/share/ppuc.org/PPUC Colorizing DMD/autosave`).

- Le fichier est écrit en arrière-plan pendant que vous continuez à travailler ; il montre le
  projet tel qu'il était au début de la sauvegarde automatique. La barre d'état indique
  `Sauvegarde automatique dans <file> à <time>`, ou pourquoi elle a échoué. Rien n'est écrit
  tant qu'une boîte de dialogue est ouverte ou que le projet n'a pas changé.
- Une sauvegarde automatique ne remplace jamais le fichier de projet et ne note ni auteur ni
  heure de modification : seul un enregistrement le fait. Une sauvegarde automatique arrêtée
  par la fermeture de l'application laisse la sauvegarde automatique précédente telle qu'elle
  était.
- Ouvrir un projet dont la sauvegarde automatique est plus récente que son fichier demande
  d'abord : `Ouvrir la sauvegarde` ouvre la sauvegarde automatique comme ce projet avec des
  modifications non enregistrées (`Enregistrer` l'écrit alors dans le fichier de projet),
  `Ouvrir un projet` ouvre le fichier de projet. La sauvegarde automatique est conservée dans
  les deux cas, comme CDMD la conserve.
- Après `Abandonner les modifications`, la sauvegarde automatique contenant ces modifications
  n'est plus proposée ; le fichier reste. La sauvegarde automatique d'un projet sans fichier de
  projet est supprimée quand ses modifications sont abandonnées ou quand il est enregistré pour
  la première fois.
- Au démarrage, l'éditeur propose la sauvegarde automatique la plus récente d'un projet sans
  fichier de projet : `Ouvrir` (comme un nouveau projet avec des modifications non
  enregistrées), `Supprimer` ou `Plus tard`.
- Ouvrir directement un fichier `(auto)` fonctionne comme pour tout projet ; sa sauvegarde
  automatique va alors dans le même fichier.
- Les sauvegardes automatiques des versions antérieures (`<name>(auto).cRZ` et `.cRPX`) ne sont
  plus proposées ; elles peuvent être ouvertes comme les fichiers d'un éditeur précédent.
