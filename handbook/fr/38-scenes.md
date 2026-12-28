# Scènes et mise à l'échelle

Une scène est une courte séquence que libserum joue de lui-même quand un déclencheur PUP se
déclenche : une animation devant les frames du jeu, ou derrière elles comme arrière-plan. Chaque
frame d'une scène est une frame du projet. Son original n'est pas une frame de ROM mais un
marqueur que libserum génère pour elle ("PUP SCENE ID", "FRAME GROUP", "FRAME NUMBER" avec les
numéros). Le projet indique à libserum quelle frame est quelle frame de quelle scène, et libserum
joue cette frame à chaque étape de la scène ; il ne trouve une frame de scène par son marqueur que
dans une colorisation de l'éditeur Win32, qui ne le lui indique pas. La frame se colorise comme
n'importe quelle autre.

Le projet conserve ses scènes, avec les réglages de mise à l'échelle de libserum, et les transmet
à libserum avec la colorisation, dans le `.cROMc` (dans un bloc de réglages à la fin de son cROM).
Une colorisation n'a donc plus besoin de `<rom>.pup.csv` ni de `scaling.txt` : libserum prend les
scènes et les réglages de mise à l'échelle dans la colorisation et ignore ces fichiers placés à
côté. Le fichier de projet conserve les scènes et quelle frame est quelle frame de quelle scène.

## La section Scènes

La section `Scènes` de la barre latérale gauche, sous les sprites, liste les scènes du projet : une
vignette de la première frame de la scène dans le projet (avec le badge bleu `HD` quand cette frame
a des données HD), et en dessous l'ID de la scène, les groupes et les frames, la durée par défaut
des frames, combien de ses frames s'affichent pendant une durée propre, la base et la vitesse d'une
variante, `arrière-plan` pour une scène d'arrière-plan et combien de ses frames manquent dans le
projet. Les scènes sont listées par leurs ID.

- `Nouveau` ouvre la fenêtre de scène pour une nouvelle scène et ajoute une frame pour chacune de
  ses frames derrière la dernière frame du projet, groupe par groupe : non colorisée, avec le
  marqueur comme original, d'une durée égale à la durée par défaut des frames de la scène. Pour
  leur donner les images de frames déjà colorisées, comme l'animation que la scène remplace,
  copiez ces frames et collez-les sur les frames de la scène (voir "Coller des frames sur des
  frames" dans "Copier et coller").
- Un double clic sur une scène règle le filtre de frames sur `Frames de la scène ...`, une entrée
  pour cette scène, pour que le bandeau liste ses frames, et affiche sa première frame sur le
  canevas de la frame ; la section `Scène` de l'Inspecteur affiche alors ses réglages. Le `<` de
  la barre d'outils revient à la frame et à la chronologie précédentes (voir "Canevas"), `>`
  retourne dans la scène. `Quitter la scène`, sous le filtre de frames tant que les frames d'une
  scène sont listées, revient aux frames précédentes en une seule étape, quel que soit le nombre
  de frames de la scène visitées.
- Une scène glissée de la liste sur le canevas devient le déclencheur des frames sélectionnées,
  comme le définit le champ `Scène` de la section `Frame` de l'Inspecteur : chacune d'elles
  démarre la scène (une scène d'arrière-plan joue alors derrière les frames qui suivent, là où
  leurs masques d'arrière-plan la laissent passer). Leurs déclencheurs PUP et leurs replis
  monochromes restent. Une étape d'annulation, comme avec le champ.
- `Supprimer` retire la scène sélectionnée. La question propose de supprimer aussi ses frames ou
  de les garder comme frames ordinaires.
- `Utilisés par la frame courante` au-dessus des listes de la barre latérale gauche ne montre que
  la scène que la frame courante utilise : la scène dont elle est une frame, ou la scène qu'elle
  démarre par son déclencheur (la `Scène` de la section `Frame`) ; aucune pour une frame qui n'est
  ni l'une ni l'autre.
- `Utilisés par aucune frame` y liste les scènes qu'aucune frame du jeu ne démarre.

La section `Scène` de l'Inspecteur (la barre latérale droite) montre les réglages de la scène à
laquelle appartient la frame sur le canevas, les mêmes champs que la fenêtre de scène. Elle n'est
présente que tant qu'une frame d'une scène est sur le canevas de la frame (pas pendant l'édition
d'un arrière-plan ou d'un sprite), s'ouvre quand elle arrive (l'Inspecteur masque entre-temps les
sections de masque de comparaison, de sprite et dynamiques),
et
suit la frame une fois que celle-ci est restée un quart de seconde. Les modifications attendent
`Appliquer` ; `Rétablir` réaffiche les réglages de la scène. Les modifications non appliquées
restent tant que des frames de la même scène sont affichées et disparaissent quand une frame d'une
autre scène arrive. Avec `Appliquer`, les frames de la scène suivent :

- les frames que la scène gagne (plus de frames ou de groupes) sont ajoutées derrière sa dernière
  frame ;
- les frames qu'elle n'a plus sont supprimées, après une question, avec leur colorisation ;
- avec un autre ID de scène, ses frames reçoivent les nouveaux marqueurs comme originaux et
  gardent leur colorisation ;
- une nouvelle durée par défaut des frames est donnée à ses frames qui s'affichaient pendant
  l'ancienne ; une frame avec une durée propre la garde (voir "Durées des frames" ci-dessous) ;
- une frame de la scène supprimée auparavant du bandeau est de nouveau ajoutée. Appliquer les
  réglages après avoir modifié un champ puis l'avoir remis comme avant ramène donc les frames
  manquantes.

Chaque modification est une étape de `Annuler` et `Rétablir`, dans l'ordre avec l'ajout, la
suppression et le déplacement de frames.

Les scènes nécessitent un projet avec des frames de ROM en 128x32 : libserum ne les joue dans
aucun autre. Dans les autres projets, la section l'indique et ne propose pas `Nouveau`.

## Supprimer des frames d'une scène

libserum joue les frames d'une scène par leur numéro de groupe et de frame : les numéros d'une
scène ne doivent pas avoir de trou. Supprimer des frames d'une scène dans le bandeau
(`Supprimer des frames`, `Delete` dans le bandeau, ou toute autre suppression de frames) réduit
donc la scène : elle a autant de frames en moins, et chaque frame située derrière une frame
supprimée prend le numéro précédent, avec le nouveau marqueur comme original ; sa colorisation
reste. La question avant la suppression nomme les scènes qui perdent des frames.

Tous les groupes d'une scène ont le même nombre de frames. Dans une scène à plusieurs groupes, le
même numéro de frame part dans chaque groupe (sélectionnez-le dans chacun), ou des groupes entiers
partent, et les groupes qui les suivent sont renumérotés. Tout le reste est refusé avec un
message, et rien n'est supprimé. Une scène garde au moins une frame : supprimer toutes ses frames
est refusé ; supprimez plutôt la scène dans la section `Scènes`. La suppression est une étape de
`Annuler`, qui ramène les frames, les numéros et les marqueurs.

## La fenêtre de scène

Ce que dit une ligne d'un `<rom>.pup.csv`, ainsi que le nom et les frames de la scène :

| Champ | Signification |
| --- | --- |
| ID de scène (déclencheur PUP) | Le déclencheur qui démarre la scène. Chaque scène a le sien. Une nouvelle scène, ou une scène qui reçoit un autre ID, en prend un entre 50000 et 61999, la plage de déclencheurs réservée aux scènes ; `Nouveau` propose le plus bas qui est libre. Une scène d'un `pup.csv` importé garde l'ID qu'elle a. |
| Nom | Un nom pour la scène, affiché avec son ID dans les listes (`50087 Jackpot`) ; le projet le conserve, un `pup.csv` n'en a pas. |
| Joue les frames de | `Ses propres frames`, ou une autre scène du projet : la scène est alors une variante (voir ci-dessous). Choisi pour une nouvelle scène ; une variante peut choisir une autre base, une scène avec ses propres frames les garde. |
| Frames | Frames de chaque groupe. |
| Groupes | Ensembles de frames que la scène peut montrer ; à chaque lecture, elle montre un groupe. |
| Choisir le groupe au hasard | Sinon, les groupes jouent à tour de rôle. |
| Durée par défaut des frames | Combien de temps s'affiche une frame qui n'a pas de durée propre (voir "Durées des frames" ci-dessous) ; 33 ms pour une nouvelle scène (environ 30 frames par seconde). C'est aussi le temps qu'attend `Après une durée de frame`. Une variante affiche la durée que donne sa vitesse et ne peut pas la modifier. |
| Vitesse | Pour une variante uniquement : combien plus vite que sa base elle joue les frames (voir "Variantes" ci-dessous). |
| Lecture | Une fois, en boucle, ou plusieurs fois. |
| Aller-retour | À chaque fois, les frames jouent jusqu'à la dernière puis en sens inverse : 1 à 100, 99 à 2, puis de nouveau 1 à 100, de sorte qu'aucune frame ne s'affiche deux fois de suite. La dernière fois se termine sur la première frame ; une scène à plusieurs groupes choisit son groupe chaque fois qu'elle repart de la première frame. Le canevas joue aussi une scène d'arrière-plan de cette façon. Nécessite libserum 2.99.7. |
| Interruptible | Une frame du jeu identifiée pendant que la scène joue y met fin. |
| Démarre | Quand la scène démarre une fois son déclencheur déclenché. `Après une durée de frame` : la frame du jeu qui déclenche s'affiche d'abord pendant la durée des frames de la scène. `Immédiatement` : la première frame de la scène remplace cette frame. `Avec la frame suivante` : cette frame reste jusqu'à ce que le jeu envoie sa frame suivante, quel que soit le temps que cela prend, et la première frame de la scène remplace celle-ci (voir "Démarrer avec la frame suivante" ci-dessous). Désactivé pour une scène d'arrière-plan, qui démarre immédiatement. |
| Puis joue | `Aucune autre scène`, ou une autre scène du projet qui démarre quand celle-ci a été jouée (voir "Une scène après l'autre" ci-dessous). |
| Une fois jouée | Garder sa dernière frame, noir, ou la frame affichée avant la scène. Désactivé tant qu'une autre scène suit. |
| Garder la dernière frame pendant / Démarrer d'elle-même après | Pour une scène non interruptible qui garde sa dernière frame : combien de temps cette frame reste. Sinon : la scène démarre d'elle-même après ce nombre de secondes sans nouvelle frame. `Désactivé` pour ni l'un ni l'autre. |
| Jouer en arrière-plan | La scène s'affiche derrière les frames du jeu, là où leur masque d'arrière-plan la laisse passer. La frame qui la démarre n'a pas besoin d'arrière-plan propre ; le canevas montre la première frame de la scène à travers son masque (voir "Arrière-plans"). |
| Ne garder que le contenu dynamique devant | Des frames du jeu, seuls les zones dynamiques, les sprites et les ombres s'affichent par-dessus la scène. |
| Les pixels dynamiques noirs montrent la scène | Avec une scène d'arrière-plan : les pixels noirs des zones dynamiques laissent passer la scène et ne projettent pas d'ombre. |
| Reprendre au déclenchement suivant | Un déclencheur peu après l'arrêt de la scène la poursuit au lieu de la recommencer. |

La fenêtre indique combien de frames la scène a dans le projet et pourquoi elle ne peut pas être
acceptée (un ID qu'une autre scène a déjà), et `OK` attend que ce soit possible.

## Variantes

Les réglages d'une scène disent comment elle joue : devant ou en arrière-plan, une fois ou en
boucle, etc. Pour utiliser les mêmes frames d'une autre façon, une scène peut jouer les frames
d'une autre scène, sa base, avec ses propres réglages : par exemple la scène 50087 joue une fois
devant, et la scène 50088 joue les frames de 50087 comme arrière-plan en boucle. Une variante peut
aussi tourner plus lentement ou plus vite que sa base : sa `Vitesse` dit combien plus vite, `1x`
aussi vite que la base, `2x` deux fois plus vite (chaque frame s'affiche pendant la moitié de son
temps), `0.5x` à la moitié de la vitesse, de `0.1x` à `10x`. Les frames gardent leurs durées les
unes par rapport aux autres : une frame qui s'affiche trois fois plus longtemps que les autres
dans la base le fait aussi dans la variante. Sa `Durée par défaut des frames` montre celle de
la base à cette vitesse.

Une variante créée avant l'existence des vitesses jouait avec une durée des frames propre ;
l'ouverture du projet lui donne la vitesse qui conserve cette durée (une base de 40 ms et une
variante de 20 ms : `2x`).

- Une variante n'a pas de frames propres. Ses frames et ses groupes sont ceux de sa base, et
  changent avec eux ; la fenêtre de scène ne permet pas de les modifier. Pour d'autres frames,
  ajoutez une nouvelle scène.
- Une scène qui est une variante le reste (elle peut choisir une autre base), et une scène avec
  ses propres frames le reste aussi : on n'ajoute pas de frames à une variante et on n'en retire
  pas à une scène.
- La base est une scène avec ses propres frames, pas elle-même une variante.
- Un double clic sur une variante dans la section `Scènes` liste les frames de sa base ; tant
  qu'elles sont listées, la section `Scène` de l'Inspecteur montre et modifie la variante.
- Une base qui reçoit un autre ID garde ses variantes ; supprimer une base supprime aussi ses
  variantes, après que la question les a nommées. Les frames qui démarrent une variante jouent
  les frames de sa base, sur le canevas aussi.

Les variantes nécessitent libserum 2.99.10 ou ultérieur ; un `pup.csv` ne peut pas les décrire,
le projet et le `.cROMc` les conservent.

## Durées des frames

Chaque frame d'une scène peut s'afficher pendant une durée propre : une scène qui remplace une
animation de la ROM peut la jouer avec les durées de l'animation, une pause sur une frame, un
passage rapide sur d'autres. Une nouvelle frame d'une scène s'affiche pendant la
`Durée par défaut des frames` de la scène ; la `Durée` de la section `Frame` de l'Inspecteur la
modifie pour les frames sélectionnées (son infobulle indique la durée de la scène). Saisissez-y
de nouveau la durée de la scène pour qu'une frame suive celle de la scène.

- Une nouvelle `Durée par défaut des frames` de la scène va aux frames qui s'affichaient pendant
  l'ancienne ; les autres gardent la leur.
- Jouée en aller-retour, une frame s'affiche pendant sa durée dans les deux sens.
- La dernière frame avant une scène qui suit s'affiche pendant sa propre durée.
- Une variante joue chaque frame à sa vitesse : à `2x`, une frame de 100 ms s'affiche pendant
  50 ms.
- Le canevas joue une scène d'arrière-plan avec les durées des frames, comme libserum.

Pour reprendre les durées d'une animation à partir d'un dump de frames, chargez le dump dans le
`Testeur de frames` (voir "Testeur de frames"), allez à la première frame de l'animation et
appuyez sur `Durées vers la scène…`. Choisissez la scène et son groupe ; `À la frame du dump` suit
le nombre de frames de la scène. La première frame de la scène reçoit la durée de la première
frame du dump, la deuxième la durée de la suivante, et ainsi de suite, en une étape
d'annulation. Quand la plage et la scène diffèrent en longueur, seules les frames que les deux
ont sont réglées ; la barre d'état indique combien. Une durée inférieure à 1 ms compte comme
1 ms, une durée supérieure à 65535 ms comme 65535 ms.

Les durées de frame propres nécessitent libserum 2.99.20 ou ultérieur ; un libserum antérieur
joue chaque frame à la durée de la scène. Un projet enregistré par un éditeur qui ne les connaît
pas s'ouvre avec chaque frame d'une scène à la durée de sa scène, quoi que dise son champ
`Durée`, comme cet éditeur la jouait.

## Démarrer avec la frame suivante

Une animation de la ROM démarre souvent après une frame qui reste pendant un temps que personne ne
peut prévoir, par exemple pendant qu'une bille s'écoule. Une scène qui remplace l'animation doit
démarrer exactement quand la ROM passe à la suite, pas après un temps fixe. Déclenchez-la depuis
cette frame et réglez `Démarre` sur `Avec la frame suivante` : la frame s'affiche telle que le jeu
l'envoie, la scène attend, et la première frame que le jeu envoie ensuite est remplacée par la
première frame de la scène. Puis la scène joue avec les durées de ses frames.

- La même frame envoyée de nouveau, ou une frame identifiée comme la frame qui a déclenché le
  déclencheur, fait attendre la scène.
- Une scène non interruptible démarre sur n'importe quelle autre frame, y compris une frame du
  projet.
- Une scène interruptible ne démarre que sur une frame qui n'est pas une frame du projet. Une
  frame du projet abandonne la scène et s'affiche comme d'habitude, et son propre déclencheur peut
  se déclencher.
- Une scène qu'un plugin ou une autre scène démarre n'a pas de frame qui a déclenché son
  déclencheur ; elle démarre après une durée de frame.

Le `Testeur de frames` et la vue Runtime la montrent comme libserum la joue. Cela nécessite
libserum 2.99.21 ou ultérieur ; un libserum antérieur démarre une telle scène immédiatement. Un
projet enregistré avec ce réglage s'ouvre dans un éditeur antérieur avec la scène démarrant après
une durée de frame.

## Une scène après l'autre

Pour une animation qui joue lentement puis se termine vite, par
exemple une image à 90 ms par frame qui se dissout ensuite vers le noir à 16 ms par frame, créez
deux scènes et réglez `Puis joue` de la première sur la seconde. Quand la première scène a été
jouée (toutes ses répétitions), sa dernière frame s'affiche pendant sa propre durée (ou pendant
`Garder la dernière frame pendant`, si ce réglage est défini), puis la seconde scène démarre et
affiche immédiatement sa première frame, avec ses propres réglages. Aucune frame du jeu n'a besoin
de démarrer la seconde scène, de sorte qu'une frame qui apparaît plusieurs fois dans une
animation ne la démarre pas trop tôt.

- La scène qui suit remplace `Une fois jouée` ; ce qui s'affiche après la seconde scène est le
  choix de la seconde scène, et elle peut être suivie d'une troisième.
- Une scène ne peut pas se suivre elle-même (utilisez `Lecture` : en boucle ou plusieurs fois).
  Des scènes peuvent se suivre en cercle ; de telles scènes jouent jusqu'à ce qu'une frame du jeu
  interrompe l'une d'elles qui est interruptible.
- Une scène qu'une frame du jeu interrompt ne démarre aucune scène après elle.
- Une variante peut suivre une scène, et être suivie.
- Dans la section `Scènes`, une scène avec une suite indique `puis 50088`. La suite qui reçoit un
  autre ID suit toujours ; la supprimer laisse la scène précédente sans suite.

La scène qui suit nécessite libserum 2.99.18 ou ultérieur ; un libserum antérieur termine la
première scène comme le dit `Une fois jouée`. Un `pup.csv` ne peut pas la décrire ; le projet et
le `.cROMc` la conservent.

## Ce qu'une frame d'une scène peut avoir

Une frame d'une scène est l'image de la scène. libserum la rend sans rechercher de sprites et ne
démarre rien par son déclencheur, et un masque de comparaison, un mode de forme ou des zones
dynamiques n'agiraient que sur son original, le marqueur de la scène. Une frame d'une scène n'a
donc rien de tout cela :

- L'attribution de sprites laisse de côté les frames de scènes (la barre d'état indique combien),
  `Capturer` en refuse une, et le canevas n'y dessine aucun sprite.
- Les zones dynamiques ne peuvent pas y être peintes ; la barre d'état indique pourquoi.
- Un masque de comparaison, le mode de forme et un déclencheur n'y sont pas définis ; une
  modification sur plusieurs frames la laisse de côté.
- L'ouverture d'un projet retire tout cela de ses frames de scènes, avec une note dans la barre
  d'état ; le projet compte alors comme modifié.

Son arrière-plan, ses rotations de couleurs et ses lumières de haut-parleur restent : libserum les
rend sur les frames d'une scène (une seule image d'arrière-plan pour toutes les frames d'une
scène, des couleurs qui tournent, des lumières qui suivent la scène).

## Le bandeau de frames

Une frame d'une scène l'indique sous sa vignette : `Scène 1001 (3)` pour sa troisième frame, avec
des groupes `Scène 1001 (2.3)` pour la troisième frame du groupe 2. Le filtre de frames propose,
pour un projet avec des scènes, `Frames de scène` ; avec `Inverser le filtre`, il liste les
frames du jeu seules. Les frames d'une scène sont listées par un double clic sur elle
(`Frames de la scène ...`) ; `Utilisant l'élément sélectionné` avec une scène sélectionnée dans la
section `Scènes` liste les frames du jeu qui la démarrent, par leur déclencheur, y compris comme
scène d'arrière-plan.

## Mise à l'échelle

`Fichier -> Paramètres du projet...` ouvre les réglages de toute la colorisation : le nom de ROM et
la licence (voir « Fichiers de projet »), les réglages de mise à l'échelle et les valeurs par défaut des lumières de haut-parleur (voir "Lumières de
haut-parleur" ; leur modification est une étape d'annulation à part). `Agrandissement` est la
façon dont libserum crée l'image 256x64 d'une frame qui n'en a pas : `Scale2x` (la valeur par
défaut de libserum) ou `Doublement des lignes`. `Décalage des ombres agrandies` est la distance à
laquelle tombe une ombre dynamique sur le plan 256x64 : 1 pixel (natif, par défaut) ou 2 pixels
(proportionnel, aussi épais que sur le plan 128x32). C'est ce que réglait autrefois un
`scaling.txt`. `Signer le .cROMc exporté` (activé par défaut) signe l'export du projet, voir
"Signature". `OK` les applique en une étape d'annulation, `Annuler` laisse le projet tel qu'il
était.

## Projets de l'éditeur Win32

L'éditeur Win32 ne connaît pas les scènes : leurs réglages étaient un `<rom>.pup.csv` à côté du
projet, les frames un dump de l'outil de scènes de libdmdutil importé comme frames. Quand un
projet de l'éditeur Win32 (ou un projet enregistré par cet éditeur avant qu'il ne conserve les
scènes) est ouvert, l'éditeur reprend dans le projet le `<rom>.pup.csv` et le `scaling.txt` situés
à côté de son `.cROM`, les lit comme libserum le fait, et relie à sa scène chaque frame dont
l'original est un marqueur de scène. La barre d'état indique ce qui a été repris. Les fichiers
sont laissés tels quels ; une fois le projet enregistré, ils ne sont plus nécessaires (et libserum
les ignore). Un projet sans ces fichiers n'a pas de scènes et utilise la mise à l'échelle par
défaut de libserum.
