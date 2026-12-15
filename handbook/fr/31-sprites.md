# Sprites

Les données des sprites sont chargées dans le projet et enregistrées dans le fichier de projet.
`Nouveau` et `Supprimer` au-dessus de la liste des sprites de la barre latérale gauche ajoutent un
sprite vide et suppriment celui qui est sélectionné, voir "Ajouter et supprimer des
enregistrements". Plusieurs sprites peuvent être sélectionnés dans la liste (`Ctrl/Cmd`+clic,
`Shift`+clic pour une plage), comme dans l'éditeur Win32 : `Supprimer` les supprime alors tous après
une seule question, en une seule étape d'annulation, et `Attribuer` place chacun d'eux sur les
frames sélectionnées (voir ci-dessous). Le dernier sprite cliqué est celui que les sections `Sprite`
affichent.

Les données de sprite actuellement conservées comprennent :

- Les noms des sprites issus du fichier annexe `.cRP`, lorsqu'ils sont disponibles.
- Les masques originaux des sprites.
- Les images en couleurs SD et HD des sprites.
- Les masques HD des sprites.
- Les dwords de détection, positions et zones des sprites.
- Les attributions de sprites et les rectangles englobants par frame.

L'Inspecteur a deux sections de sprites, chacune affichée sur son propre canevas :

- `Sprites de la frame`, sur le canevas de la frame : ce qui lie les sprites aux frames. Le sprite
  sélectionné, les sprites de la frame courante (chaque emplacement qu'elle utilise, une ligne
  chacun avec le numéro d'emplacement et les limites ; la section défile quand ils ne tiennent pas,
  et `Utilisés par la frame courante` dans la barre latérale gauche les montre aussi), le sélecteur
  d'emplacement, `Attribuer`, `Capturer`, `Retirer`, `Monter`, `Descendre`,
  `Copier vers les frames sélectionnées`, `Sél. capture`, `Effacer sél.`, `Voir limites`,
  `Contour des sprites`, `Frame source`, les limites de l'emplacement (`X min` à `Y max`),
  `Limites à tous les emplacements` et `Éditer sprite`.
- `Sprite`, dans l'éditeur de sprites : le sprite lui-même. Le sprite sélectionné, son nom,
  `Voir zones dét.` et les zones de détection, `Mode forme` et les jeux dynamiques,
  `Créer le sprite HD` et `Retirer le sprite HD`, `Appliquer sprite`, `Frame source`, et
  `Retour à la frame`, qui quitte l'éditeur de sprites comme le fait un nouveau clic sur
  `Éditer sprite`. Entrer dans l'éditeur de sprites ouvre cette section.

Les contrôles :

- Dans la liste des sprites de la barre latérale gauche, un clic ou les touches fléchées haut et bas
  sélectionnent un sprite. Ses vignettes montrent les pixels de chaque sprite aussi grands qu'ils
  tiennent ; `Réglages` -> `Apparence` -> `Liste des sprites` revient à toute la surface du sprite.
- Le sélecteur de sprite énumère les enregistrements de sprites chargés et affiche les noms de
  sprites du `.cRP` lorsqu'ils sont disponibles.
- Le champ de nom du sprite modifie le nom du sprite sélectionné. Les noms sont enregistrés dans la
  table de noms de sprites de taille fixe du `.cRP` lorsque cette table existe.
- Chaque sprite a un nom qui lui est propre. `Nouveau` redemande, avec un message, un nom qu'un
  autre sprite porte déjà, et un renommage vers un tel nom est refusé avec un message et conserve
  l'ancien nom.
- `Voir zones dét.` superpose les zones de détection valides du sprite sur le sprite original dans
  l'éditeur de sprites.
- Le sélecteur de zone de détection choisit l'une des zones de détection du sprite. Les champs `X`,
  `Y`, `L`, `H` modifient une zone définie ; ils sont désactivés tant que la zone sélectionnée n'est
  pas définie. Une nouvelle zone se crée en la traçant dans l'éditeur de sprites (voir ci-dessous).
- Une zone de détection doit contenir au moins quatre pixels du sprite côte à côte sur une ligne :
  le runtime cherche une telle ligne dans une frame pour trouver le sprite. Une zone sans elle ne le
  trouverait jamais, donc l'éditeur la refuse avec un message et garde la zone telle qu'elle était,
  qu'elle ait été tracée ou saisie. L'éditeur Win32 refusait d'enregistrer une telle zone.
- `Effacer zone` désactive la zone de détection de sprite sélectionnée à l'aide du marqueur hérité
  `0xffff`.
- `Éditer sprite` fait passer le canevas principal à un grand éditeur de sprites. Il est divisé
  comme le canevas de la frame : le sprite colorisé dans la moitié supérieure, le sprite original
  dans la moitié inférieure, les deux montrant la même partie. Un double-clic sur une frame dans la
  liste des frames quitte l'éditeur de sprites et affiche cette frame pour l'édition.
- Choisir ou capturer un sprite ajuste la vue de l'éditeur de sprites à celui-ci : ses pixels et ses
  zones de détection sont affichés aussi grands qu'ils tiennent, jusqu'à 8 fois la taille de toute
  la surface du sprite. Redimensionner la fenêtre ajuste de nouveau la vue jusqu'à ce que vous
  zoomiez ou déplaciez la vue vous-même.
- L'éditeur de sprites zoome comme le canevas : `Affichage -> Zoom avant` / `Zoom arrière`
  (`Ctrl/Cmd++`, `Ctrl/Cmd+-`) autour du milieu, `Ctrl/Cmd` avec la molette de la souris et un
  pincement sur un trackpad autour de la souris, jusqu'à 8 fois la taille qui tient ;
  `Afficher la frame entière` (`Ctrl/Cmd+0`) et un clic sur le zoom de la barre d'outils montrent
  toute la surface du sprite à cette taille. Une fois zoomé, des barres de défilement en bas et à
  droite, la molette de la souris (avec `Shift` latéralement), un trackpad et un glisser en
  maintenant `Space` déplacent la partie affichée. Tant que l'éditeur de sprites est affiché, ces
  entrées et les boutons `-`, zoom et `+` de la barre d'outils le zooment lui, pas le canevas de la
  frame, et la barre d'outils affiche son zoom.
- `Créer le sprite HD` dans la section `Sprite` crée le masque et les couleurs HD du sprite
  sélectionné en agrandissant ses données SD à 2x : les couleurs avec le filtre choisi dans la
  fenêtre qu'il ouvre (celui utilisé en dernier, par n'importe quel `Créer HD`, est présélectionné),
  le masque doublé. `Retirer le sprite HD` efface son indicateur de présence HD. Chaque bouton est
  activé quand il s'applique. Les deux peuvent être annulés ; l'annulation restaure le masque HD et
  les couleurs HD précédents du sprite.
- `Peindre transp.` (à côté d'eux, pour un sprite avec des données HD, affiché tant que le canevas
  montre la HD ; passer en SD le désactive) rend transparents des pixels du sprite HD, de sorte que
  la frame apparaît à travers eux en HD, tandis que l'original, par lequel le sprite est trouvé,
  reste tel quel : par exemple pour omettre le contour qu'un sprite a dans l'original et ne garder
  que ses pixels intérieurs en HD. Sur le canevas du sprite (`Éditer sprite`, passé en HD), les
  traits des outils point, ligne et forme rendent les pixels transparents ; avec `Shift` ils les
  recouvrent de nouveau, là où l'original se trouve sous eux, avec leurs couleurs d'avant. Les
  pixels HD transparents sur l'original sont marqués d'un motif tant que le mode est activé. L'outil
  de remplissage ne peint pas la transparence, et `Dynamique` et `Peindre transp.` ne sont pas
  activés ensemble : l'un désactive l'autre. Chaque trait est une étape d'annulation du sprite. Dans
  un projet 256x64, le bouton travaille sur le sprite 256x64.
  - Pourquoi ne pas capturer le sprite sans ces pixels : un sprite capturé commence à son pixel en
    haut à gauche, donc sans le contour son original est plus petit et commence aux pixels
    intérieurs. Le sprite est alors aussi trouvé là où le contour manque, et l'art HD fait pour le
    sprite complet est dessiné un pixel trop haut et trop à gauche. Gardez plutôt le sprite complet
    et rendez le contour transparent en HD.
  - Pas à pas : sélectionnez le sprite (d'abord `Créer le sprite HD` s'il n'a pas de données HD),
    activez `Peindre transp.`, ouvrez `Éditer sprite` et passez le canevas en HD, puis peignez sur
    les pixels à omettre. `Shift` pendant la peinture ramène des pixels.
- Dans le canevas de l'éditeur de sprites, faites glisser sur le sprite colorisé pour repeindre les
  pixels existants non noirs du sprite avec la couleur de dessin active. Avec le remplacement par
  jeu de couleurs (le mode de dessin des couleurs d'édition, comme sur le canevas de la frame),
  chaque pixel peint prend à la place la couleur d'édition de la nuance de l'original du sprite en
  dessous (sur le plan HD, la nuance aux coordonnées divisées par deux) ; l'aperçu montre ces
  couleurs. Un pixel au-dessus d'une partie transparente de l'original garde sa couleur. Un sprite
  capturé avec `Capturer` ou `Sél. capture` peut ainsi être coloré jeu par jeu.
- Maintenez `Shift` en faisant glisser sur le sprite colorisé pour remettre en noir les pixels
  existants non noirs du sprite.
- L'éditeur de sprites prend en charge les outils point, ligne, rectangle, rectangle plein, cercle,
  cercle plein, ellipse et ellipse pleine de la barre d'outils sur le sprite colorisé.
- L'éditeur de sprites prend aussi en charge les outils pipette et remplissage de la barre d'outils
  sur le sprite colorisé.
- Les outils de forme pour sprites affichent un aperçu en direct et valident le trait complet au
  relâchement de la souris.
- Les modifications de pixels du sprite mettent à jour l'éditeur de sprites immédiatement. Les
  vignettes des frames et l'aperçu composé de la frame ne sont actualisés qu'après
  `Appliquer sprite`, en quittant le canevas du sprite ou à l'enregistrement.
- L'annulation et le rétablissement des modifications de couleurs du sprite sont propres à chaque
  sprite et à la résolution SD/HD active, et sont disponibles tant que le canevas de l'éditeur de
  sprites est actif.
- Faites glisser sur le canevas inférieur du sprite original pour définir la zone de détection
  sélectionnée. Les modifications des zones de détection mettent à jour l'éditeur de sprites
  immédiatement. Les vignettes des frames et les aperçus composés des frames ne sont actualisés
  qu'après `Appliquer sprite`, en quittant le canevas du sprite ou à l'enregistrement.
- Les pixels source/originaux du sprite ne sont pas modifiables à main levée.
- `Mode forme` (`IDC_SHAPEM` de CDMD) : libserum trouve le sprite par sa forme, allumée ou non, au
  lieu de ses nuances. Une étape d'annulation du sprite.
- Contenu dynamique du sprite (la fenêtre de sprite de CDMD) : un pixel de sprite dynamique affiche,
  au runtime, la couleur que son jeu donne à la nuance originale de la frame en dessous, comme le
  fait le dessin des sprites de libserum ; le canevas et la vue Runtime l'affichent ainsi. Un sprite
  a 9 jeux (`Jeu 1` à `Jeu 9`). Le canevas du sprite affiche un pixel dynamique dans la couleur que
  son jeu donne à la nuance de l'original propre au sprite à cet endroit, sans `Appliquer sprite`.
  - Le bouton `Dynamique` de la barre d'outils, comme pour les frames : sur le canevas du sprite
    (`Éditer sprite`), les traits des outils point, ligne et forme placent les pixels du sprite dans
    le jeu sélectionné ; avec `Shift` (effacement), ils l'en sortent. Chaque pixel couvert peut être
    peint, y compris les noirs ; les pixels transparents ne deviennent jamais dynamiques. Tant que
    `Dynamique` est activé, les zones sont entourées comme sur le canevas de la frame : en jaune
    pour le jeu sélectionné, en cyan pour les autres, y compris là où deux jeux se touchent, et
    chaque zone (ses pixels qui se touchent, y compris seulement par un coin) porte le numéro de son
    jeu (1 à 9) en haut à gauche dès qu'un pixel fait au moins 5 pixels d'écran de large. L'outil de
    remplissage ne peint pas de zones dynamiques. Les zones sont sur le plan où se trouvent les
    zones dynamiques des frames : le sprite 128x32 d'un projet ordinaire (passez le canevas en SD),
    le sprite natif sinon.
  - Le bouton droit peint aussi les zones, avec les outils point, ligne et forme, `Shift` effaçant,
    comme dans l'éditeur Win32. Un clic droit pendant que `Dynamique` est désactivé l'active et ne
    peint encore rien ; avec `Peindre transp.` activé, il ne peint rien.
  - Avec `Réglages -> Apparence -> Zones dynamiques -> Bouton gauche avec Dynamique actif` réglé sur
    `Peint les couleurs`, `Dynamique` ne fait qu'afficher les zones du sprite : le bouton gauche
    peint les couleurs, le bouton droit les zones (voir "Masques dynamiques").
  - La grille de couleurs montre la couleur du jeu pour chaque nuance originale, 4 dans un projet à
    4 couleurs et 16 dans un projet à 16 ; un clic en change une, et une couleur glissée sur une
    autre échange les deux (avec `Shift` maintenu au moment d'appuyer, les couleurs entre elles se
    fondent de l'une à l'autre). `Couleurs d'édition > Jeu` copie les couleurs d'édition dans le
    jeu, `Jeu > Couleurs d'édition` les couleurs du jeu dans les couleurs d'édition (une étape des
    couleurs d'édition).
  - Chaque trait et chaque changement de couleur est une étape d'annulation du sprite ; les
    modifications de pixels du sprite qui précèdent restent annulables.
- `Frame source` mène à la frame d'où le sprite a été pris, comme le "to source frame" de CDMD : la
  frame sur laquelle il a été ajouté ou capturé en dernier (le `.cRP` la conserve ; supprimer des
  frames la décale). Son infobulle nomme la frame. Dans l'éditeur de sprites, il quitte d'abord
  l'éditeur, comme `Retour à la frame`.
- `Capturer` copie les pixels originaux et colorisés de la frame courante dans un sprite, en
  utilisant les limites de l'emplacement de sprite sélectionné comme rectangle source. Les pixels
  capturés sont placés à l'origine du sprite, les pixels originaux noirs deviennent des pixels de
  sprite transparents, la zone de détection `0` est définie sur le rectangle capturé, et le sprite
  sélectionné est attribué à l'emplacement de la frame courante. Le `.cRP` enregistre la frame
  courante comme frame source du sprite, comme le fait CDMD. Quand le sprite capturé n'a pas quatre
  pixels côte à côte sur une ligne, la barre d'état indique que le runtime ne peut pas le trouver.
- La confirmation propose `Remplacer l'actuel` (le sprite sélectionné) et `Créer un nouveau`.
  `Créer un nouveau` demande le nom du nouveau sprite comme le fait `Nouveau` et capture dans le
  nouveau sprite ; l'ajout du sprite et la capture sont deux étapes d'annulation. Sans sprite
  sélectionné, seul `Créer un nouveau` est proposé. Comme dans CDMD, une capture conserve le masque
  dynamique et les couleurs du sprite, tant que le masque convient encore : si la capture change la
  forme du sprite, par exemple parce que la sélection commence maintenant un pixel plus à gauche, ou
  si le masque se trouve sur des pixels transparents du sprite, il montrerait ses couleurs sur les
  mauvais pixels. La capture retire alors le masque, et la barre d'état l'indique. Les couleurs des
  jeux dynamiques restent, et `Annuler` ramène le masque. Comme les limites d'un emplacement vide ne
  peuvent pas être modifiées, capturer un rectangle dans un emplacement vide demande d'abord
  `Attribuer`, puis les limites, puis `Capturer` ; ou utilisez `Sél. capture`, qui n'a pas besoin de
  limites.
- `Sél. capture` active une sélection de capture persistante et de forme libre sur la frame
  originale. Utilisez les outils normaux point, ligne, rectangle, cercle, ellipse et formes pleines
  sur la frame originale pour ajouter des pixels sélectionnés ; maintenez `Shift` pour effacer des
  pixels sélectionnés. `Effacer sél.` retire la sélection. Elle reste active après une capture, pour
  capturer le sprite suivant, et ne concerne que la frame originale : sur la frame colorisée, les
  outils peignent, et `Ctrl/Cmd` sélectionne, comme toujours. Tant qu'aucun
  sprite ou emplacement n'est sélectionné et que le bouton est désactivé, la frame originale
  fonctionne comme sans elle.
- Quand une sélection de capture existe, `Capturer` utilise les pixels sélectionnés au lieu du
  rectangle de l'emplacement. Les pixels sélectionnés sont copiés dans le sprite par rapport aux
  limites de la sélection, les pixels non sélectionnés à l'intérieur de ces limites restent
  transparents, et les pixels originaux noirs sélectionnés restent de vrais pixels du sprite.
- `Capturer` remplace l'enregistrement de sprite sélectionné après confirmation. Pour capturer dans
  un nouveau sprite, ajoutez-en d'abord un avec `Nouveau` dans la section `Sprites` et capturez
  dedans. Le bouton `Créer un nouveau` de la boîte de dialogue est toujours désactivé.
- La capture rectangulaire sans sélection de capture traite toujours les pixels originaux noirs
  comme transparents.
- Les emplacements d'attribution de sprites et les rectangles englobants de la frame courante sont
  affichés sous forme de texte.
- Une frame a 128 emplacements de sprites (voir "Fichiers de projet", "libserum 3.0") ; restez à 32
  par frame partout où vous le pouvez. Chaque sprite supplémentaire allonge le temps dont libserum a
  besoin pour chaque frame, donc dépasser 32 est réservé à une frame isolée qui ne peut pas être
  faite autrement et ne doit jamais devenir une bonne pratique. Dans les anciens jeux Williams
  System 3 à 6, comme Flash, quelques millisecondes de latence ne gênent pas ; dans un mode vidéo,
  évitez-le.
  - Placer un 33e sprite sur une frame (`Attribuer` ou `Capturer`) demande d'abord confirmation,
    avec ce conseil ; `Utiliser plus de sprites` continue, `Annuler` laisse la frame telle quelle.
  - Tant que la frame courante utilise plus de 32 sprites, la section affiche l'avertissement
    au-dessus de la liste.
- Les emplacements de sprites d'une frame n'ont jamais d'emplacement vide avant un emplacement
  utilisé : libserum arrête de chercher des sprites au premier emplacement vide, donc les sprites
  qui suivent seraient ignorés. Chaque modification garde la liste resserrée :
  - `Attribuer` écrit le sprite sélectionné dans l'emplacement sélectionné pour toutes les frames
    sélectionnées. Là où cet emplacement d'une frame est vide, le sprite va à la place dans le
    premier emplacement vide de la frame (l'emplacement lui-même ou un emplacement avant lui), avec
    les limites de cet emplacement ; la barre d'état indique sur combien de frames c'est arrivé, et
    la sélection d'emplacement de la frame courante suit.
  - Avec plusieurs sprites sélectionnés dans la liste, `Attribuer` place chacun d'eux sur chaque
    frame sélectionnée, comme le faisait `Add Sprite` de l'éditeur Win32, chacun dans le premier
    emplacement vide de la frame. Un nouvel emplacement reçoit les limites et le décalage de
    l'emplacement sélectionné de la frame courante quand cet emplacement contient un sprite ; un
    sprite que la frame a avec ces limites et ce décalage y est déjà, tandis qu'un sprite qu'elle a
    ailleurs reçoit un autre emplacement. Avec un emplacement vide sélectionné, un nouvel
    emplacement a toute la frame comme limites, et un sprite que la frame a dans n'importe quel
    emplacement y est déjà. Ainsi, pour les dix chiffres d'un score, configurez l'emplacement d'un
    chiffre (limites et décalage), puis sélectionnez les neuf autres dans la liste et appuyez sur
    `Attribuer`, et faites de même pour la position suivante du score. Une frame dont tous les
    emplacements sont utilisés n'en reçoit pas d'autres ; la barre d'état compte les sprites
    ajoutés, ceux déjà présents et ceux laissés de côté. C'est une seule étape d'annulation.
  - `Capturer` attribue le sprite capturé selon la même règle.
  - Un sprite peut être dans plusieurs emplacements d'une frame, chacun avec ses propres limites,
    par exemple pour le même chiffre à deux positions d'un score ; le runtime le cherche dans chacun
    d'eux (libserum 2.99.12 et versions ultérieures ; avant, seulement dans le premier).
  - `Retirer` fonctionne comme dans l'éditeur Win32 (`IDC_DELSPRITE2`) : il prend le sprite de
    l'emplacement sélectionné de la frame courante et le retire de chaque frame sélectionnée qui
    l'a, de l'emplacement sélectionné là où celui-ci contient le sprite et sinon du dernier
    emplacement qui le contient ; les emplacements suivants remontent avec leurs limites, et le
    dernier emplacement devient vide, en gardant ses limites. Les frames sélectionnées sans ce
    sprite sont ignorées et comptées dans la barre d'état
    (`Sprite 2 retiré de 3 frame(s), 1 ignorée(s) (sans ce sprite)`).
  - `Monter` et `Descendre` changent l'ordre des emplacements, qui est l'ordre dans lequel libserum
    dessine les sprites : là où des sprites se chevauchent, celui de l'emplacement le plus tardif
    est dessiné par-dessus celui de l'emplacement le plus précoce. Le sprite de l'emplacement
    sélectionné de la frame courante change de place avec le sprite d'un emplacement au-dessus ou
    au-dessous, tous deux avec leurs limites, dans chaque frame sélectionnée qui l'a (dans
    l'emplacement sélectionné, ou sinon dans le premier emplacement qui le contient) ; la sélection
    d'emplacement le suit. Une frame sans sprite dans l'emplacement avec lequel échanger est ignorée
    et comptée dans la barre d'état. La modification de chaque frame est une étape d'annulation à
    part, comme avec `Retirer`.
  - `Copier vers les frames sélectionnées` donne aux autres frames sélectionnées les emplacements de
    sprites de la frame courante, chacun avec son sprite, ses limites et son décalage, par exemple
    pour une frame trouvée plus tard qui montre la même chose que des frames déjà configurées. Il
    ouvre `Édition -> Copier les réglages de frame...` (voir "Copier et coller") avec seulement
    `Sprites et leurs limites` choisi : les emplacements copiés remplacent les emplacements des
    cibles, la boîte de dialogue indique combien de frames changent, et c'est une seule étape
    d'annulation. D'autres réglages peuvent être ajoutés dans la boîte de dialogue ; les choix de la
    boîte de dialogue du menu restent tels qu'ils étaient.
  - Un projet chargé depuis un fichier peut avoir un tel trou (l'éditeur Win32 d'avant le
    resserrement par `Retirer` pouvait en laisser un ; aucun des cinq projets de test 3.17.3 n'en
    a). Il est conservé tel quel, et la frame est marquée : son élément de liste porte la ligne
    `pb. de réf.` et son infobulle ainsi que l'infobulle de la ligne d'état de la frame indiquent
    `L'emplacement de sprite N est vide : les sprites après l'emplacement N sont ignorés par le
    runtime`.
    Retirer un sprite devant le trou ou en attribuer un dans le trou le referme.
- `X min`, `Y min`, `X max` et `Y max` modifient le rectangle englobant de l'emplacement sélectionné
  pour toutes les frames sélectionnées dans lesquelles cet emplacement a un sprite. Ils sont
  désactivés tant que l'emplacement de la frame courante est vide. Un minimum ne peut pas être porté
  au-dessus de son maximum et un maximum ne peut pas être abaissé sous son minimum ; la valeur
  modifiée s'arrête à l'autre.
- `Limites à tous les emplacements` donne à chaque emplacement qui contient un sprite, dans toutes
  les frames sélectionnées, les limites de l'emplacement sélectionné de la frame courante, par
  exemple pour les chiffres d'un score, qui sont tous cherchés au même endroit : réglez les limites
  d'un emplacement et appuyez dessus. Les décalages restent, et les emplacements vides n'en
  reçoivent pas. Le changement de chaque frame est une étape d'annulation à part, comme avec
  `Attribuer` ; la barre d'état compte les emplacements et les frames qui ont changé.
- `Décalage X` et `Décalage Y` déplacent le sprite que l'emplacement trouve : il est toujours
  cherché dans le rectangle englobant, mais dessiné autant de pixels plus à droite (négatif : à
  gauche) et plus bas (négatif : plus haut) que là où il est trouvé, à partir de libserum 2.99.11.
  Un seul jeu de sprites de chiffres peut ainsi afficher des nombres à un autre endroit que celui où
  le jeu les dessine, au lieu d'un second jeu de sprites avec une marge noire. Comme les limites,
  ils s'appliquent à l'emplacement sélectionné de toutes les frames sélectionnées qui y ont un
  sprite.
  - Le sprite est découpé à son rectangle englobant comme toujours, puis dessiné dans le rectangle
    englobant déplacé du décalage, dans la mesure où celui-ci se trouve dans la frame ;
    `Voir limites` entoure ce rectangle d'une ligne orange en tirets à côté du rectangle englobant
    rempli.
  - Là où le sprite a été trouvé, la frame montre sa propre image colorisée, comme partout sans
    sprite : peignez l'endroit tel qu'il doit apparaître (par exemple en noir). Une zone dynamique à
    cet endroit colorerait toujours les pixels du jeu, donc laissez ces endroits en dehors des zones
    dynamiques.
  - Les pixels dynamiques du sprite prennent les nuances des pixels du jeu là où il a été trouvé.
  - Un sprite déplacé n'empêche pas un autre sprite d'être trouvé : les sprites sont toujours
    cherchés dans la frame du jeu. Là où deux sprites dessinés se chevauchent, l'emplacement le plus
    tardif est dessiné par-dessus le plus précoce (`Monter`, `Descendre`).
  - `Attribuer` dans un emplacement utilisé garde ses limites et son décalage ; `Capturer` définit
    de nouvelles limites et aucun décalage.
- `Voir limites` active ou désactive une superposition translucide remplie pour le rectangle
  englobant de l'emplacement sélectionné sur la frame originale. Elle est désactivée par défaut. Un
  emplacement vide n'a pas de limites, donc la superposition n'y montre rien, même avec le bouton
  activé.
- Tant que `Voir limites` est activé et que la frame elle-même est modifiée (pas de mode masque,
  zone dynamique ou arrière-plan), les outils `Rectangle` et `Rectangle plein` dessinent les limites
  sur la frame originale : tracez la surface dans laquelle le sprite est cherché, et au relâchement
  elle devient les limites de l'emplacement sélectionné (`X min` à `Y max`), remplie ou non, depuis
  n'importe quel coin, comme en les saisissant : pour toutes les frames sélectionnées dans
  lesquelles cet emplacement a un sprite, en une seule étape d'annulation. Un clic sans glisser ne
  change rien. Un emplacement vide n'en reçoit pas ; la barre d'état l'indique. Sur la frame
  colorisée, les outils peignent comme toujours.
- `Contour des sprites` (activé par défaut) dessine un contour vert sur la frame colorisée autour
  des pixels que peignent les sprites que libserum trouve sur la frame, exactement ceux-là, de sorte
  qu'un sprite trouvé se distingue des couleurs propres de la frame. Il fonctionne aussi avec
  `Voir les sprites` désactivé : le contour montre alors où seraient les sprites. La superposition
  montre aussi les limites que contient un emplacement vide.
- `Éditer sprite` et `Sél. capture` sont désactivés à l'ouverture d'un projet. `Éditer masque` et
  `Éditer le fond` désactivent `Éditer sprite`, puisqu'ils reviennent à la vue de la frame.
- Le canevas, les vignettes et l'export PNG composent les sprites détectés de la frame par-dessus
  l'aperçu résolu de la frame. `Voir les sprites` dans la section `Frame` de l'Inspecteur les masque
  sur le canevas, la sortie DMD et l'export GIF (pas dans les vignettes), pour voir la frame en
  dessous. Les sprites sont cherchés et dessinés selon les règles de libserum :
  - la liste des sprites d'une frame se termine à son premier emplacement vide, donc un sprite dans
    un emplacement situé après un emplacement vide n'est pas cherché ;
  - un sprite attribué à deux emplacements est cherché une seule fois, dans les limites de son
    premier emplacement ;
  - une zone de détection peut se terminer sur `X max` et `Y max` : un sprite qui remplit ses
    limites est trouvé ;
  - un sprite en mode forme est comparé par pixels allumés et éteints, quelles que soient les
    nuances ;
  - un pixel de sprite dynamique prend la couleur que son jeu dynamique donne à la nuance de la
    frame originale à cet endroit.

Les sprites en HD sont dessinés sur la grille doublée : au double de la position où ils sont
trouvés, leur art HD couvrant le double de la taille de leur original. L'art HD d'une frame peint
hors de cette grille, par exemple un score peint une ligne HD plus bas pour laisser une ligne vide
au-dessus, ne s'aligne pas sur eux : un chiffre qui est un sprite apparaît une ligne plus haut que
les chiffres peints dans la frame. Déplacer le pixel art n'aide pas, puisque l'art de la frame
autour (barres, bandeau derrière le score) sauterait entre les frames avec et sans le sprite. Faites
plutôt de tous les chiffres des sprites, de sorte qu'ils soient tous dessinés sur la même grille :

- Capturez chaque chiffre (`0` à `9`) une fois dans un sprite qui lui est propre. Utilisez
  `Sél. capture` et sélectionnez toute la cellule du chiffre, ses pixels noirs compris : ils restent
  partie du sprite, qui couvre alors la cellule, de sorte qu'aucun chiffre peint dans l'art HD de la
  frame n'apparaisse autour. Sinon, peignez la zone du score de l'art HD de la frame sans chiffres.
- Un emplacement par chiffre suffit, pas un par position : un sprite est dessiné partout où il est
  trouvé dans les limites de son emplacement, donc un seul sprite `0` avec des limites sur tout le
  score dessine tous ses zéros. Configurez les limites de l'emplacement d'un chiffre, sélectionnez
  les autres chiffres dans la liste des sprites et appuyez sur `Attribuer` : les nouveaux
  emplacements reçoivent les mêmes limites et le même décalage.
- Les chiffres s'alignent alors entre eux, mais le score dans son ensemble reste décalé d'une ligne
  HD par rapport à l'art de frame peint hors de la grille (son bandeau a une ligne de marge de plus
  d'un côté que de l'autre). Seul l'art HD de frame peint sur la grille doublée évite cela.

Dans les projets avec des frames originales en 256x64, les sprites sont détectés, délimités,
capturés et dessinés sur l'original en 256x64, `Créer le sprite HD` est `Créer le sprite 256x64` et
il n'y a pas de `Retirer le sprite HD` ; voir "Projets avec des frames originales en 256x64". Dans
les projets avec des frames originales en 192x64, tout cela se passe sur l'original en 192x64 et il
n'y a pas de sprites HD ; voir "Projets avec des frames originales en 192x64".

Les modifications du nom d'un sprite sont limitées à 31 caractères pour que l'emplacement de nom
fixe hérité de 32 octets du `.cRP` reste terminé par un caractère nul.
