# Lumières de haut-parleur

Un DMD PPUC peut piloter des bandes de LED autour des haut-parleurs du fronton (des "speaker
lights" WS2812, jusqu'à quatre canaux ; en général le canal 1 est le haut-parleur gauche et le
canal 2 le droit). Une colorisation peut y jouer des effets : une frame démarre un effet, une
couleur fixe ou éteint un canal quand elle s'affiche. libserum 3.0 et versions ultérieures les
lisent dans la colorisation et les transmettent au DMD ; un libserum plus ancien les ignore. Le
nombre de LED et le fait qu'une bande soit RGB ou RGBW se règlent sur le DMD lui-même (son menu),
tout comme la luminosité.

## Effets lumineux

La section `Effets lumineux` de la barre latérale gauche liste les effets du projet, chacun avec
ses couleurs, son genre et le nombre de frames qui le démarrent. `Nouveau` en ajoute un,
`Supprimer` retire celui qui est sélectionné après confirmation ; les frames qui le démarrent
laissent alors ce canal inchangé.

L'effet sélectionné s'édite dans la section `Effet lumineux` de la barre latérale droite. Les
réglages sont ceux de la bibliothèque WS2812FX avec laquelle le firmware du DMD les joue :

- `Nom` : comment les frames et les paramètres du projet proposent l'effet.
- `Effet` : l'un des 80 effets de la bibliothèque (`Static`, `Blink`, `Rainbow Cycle`, `Larson
  Scanner`, `Fire Flicker`, ...). `Static` affiche `Couleur 1` sur chaque LED.
- `Couleur 1` à `Couleur 3` : les couleurs qu'utilise l'effet, chacune avec une valeur de blanc
  (`B`) pour les bandes RGBW ; une bande RGB l'ignore.
- `Vitesse` : la durée d'un cycle de l'effet en ms ; plus c'est bas, plus c'est rapide.
- `Options` : `Inversé` le fait tourner dans l'autre sens, `Gamma` applique une correction gamma
  aux couleurs ; `Fondu` règle la vitesse des effets qui font un fondu, `Taille` la taille des
  parties mobiles des effets qui en ont.
- `Luminosité` : une part de la luminosité réglée sur le DMD (100 % : telle que réglée là-bas).
- `Durée` : combien de temps l'effet joue avant que le canal revienne à sa valeur par défaut (voir
  ci-dessous), jusqu'à 65535 ms ; `Jusqu'à l'effet suivant` le garde jusqu'à ce qu'une frame en
  démarre un autre.

L'aperçu sous les champs joue l'effet tel que les champs le décrivent, sur 16 LED. `Appliquer`
modifie l'effet (une étape d'annulation), `Rétablir` réaffiche ses réglages.

## Ce que fait une frame

La section `Lumières de haut-parleur` de la barre latérale droite montre, pour la frame sur le
canevas, ce qu'elle fait à chaque canal quand elle s'affiche : `Inchangé` (le canal garde ce
qu'il joue), `Éteint`, une `Couleur fixe` (le bouton à côté choisit la couleur) ou l'un des
effets. Une modification s'applique à chaque frame sélectionnée, sur ce canal uniquement ; la
modification de chaque frame est une étape de son propre historique d'annulation. Les canaux sont
indépendants : une frame peut démarrer un effet différent sur chacun.

`Suggérer depuis la frame` règle les canaux 1 et 2 de chaque frame sélectionnée sur une couleur
fixe tirée de la frame elle-même, comme éclairage d'ambiance : le canal 1 sur la moyenne des
pixels allumés du contenu le plus à gauche de la frame, le canal 2 sur celle de son contenu le
plus à droite, chacun sur un quart de la largeur de la frame à partir de la première colonne
allumée vue de ce côté. Une marge noire, comme le bloc de score vide d'une partie à un joueur sur
de nombreuses ROM Stern, est ignorée, de sorte que la couleur vient de ce qui est affiché ; une
frame noire éteint les deux. Les couleurs peuvent être modifiées ensuite comme toutes les autres.

Les couleurs sont celles de l'image SD de la frame. Avec `Éclairage d'ambiance d'après l'image HD`
dans `Fichier -> Paramètres du projet...`, elles viennent de son image HD, partout où l'éclairage
d'ambiance est utilisé. Une frame sans HD, ou avec un arrière-plan sans image HD, garde les
couleurs de son image SD, car c'est celle que libserum agrandit alors. Le réglage appartient au
projet ; s'il concerne des frames qui ont déjà un éclairage d'ambiance, l'éditeur propose de les
mettre à jour. Un projet de frames 256x64 ou 192x64 n'a qu'une image par frame et ne montre pas
ce réglage. Les couleurs sont enregistrées dans les frames : un DMD qui affiche l'image 128x32 les
joue donc aussi.

Les couleurs réglées de cette façon sont marquées `automatique` à côté du canal dans la section
`Lumières de haut-parleur`. Si les couleurs de la frame ont changé depuis (la frame a été peinte
après), la marque indique `automatique, obsolète` ; le filtre `Éclairage d'ambiance obsolète` de
la liste des frames liste ces frames. `Édition -> Mettre à jour l'éclairage d'ambiance` met à
jour chaque canal automatique du projet avec les couleurs de sa frame, en une étape
d'annulation ; c'est la commande à lancer après avoir retravaillé des frames. Un canal que vous
réglez vous-même, y compris une couleur que vous choisissez pour un canal automatique, vous
appartient : il perd la marque et aucune mise à jour ne le modifie.

`Édition -> Éclairage d'ambiance pour les frames sans lumières de haut-parleur...` fait de même
pour chaque frame du projet qui n'agit encore sur aucun canal, en une étape d'annulation. Elle
est destinée à un projet créé avant les lumières de haut-parleur : les frames déjà configurées
sont laissées telles quelles, on peut donc la relancer après avoir ajouté des frames.

Un projet qui ne fait rien du tout avec les lumières de haut-parleur (aucun effet, aucune valeur
par défaut, aucune frame qui règle un canal) reçoit quand même cet éclairage d'ambiance dans le
`.cROMc` exporté : chaque frame joue les couleurs de sa partie gauche et droite sur les canaux 1
et 2. Le projet lui-même ne garde aucune lumière, la vue Runtime et le testeur de frames n'en
montrent donc pas ; la barre d'état nomme les frames après l'export. Réglez une lumière de
haut-parleur, ou lancez la commande ci-dessus, pour en décider vous-même.

Dans un projet avec éclairage d'ambiance, une frame qui n'agit pas sur les lumières a très
probablement été ajoutée après : un dump importé plus tard, les frames d'une nouvelle scène. Le
filtre `Avec lumières de haut-parleur`, avec `Inverser le filtre`, de la liste des frames les
liste, et `Fichier -> Exporter .cROMc...` pose d'abord la question :
`Ajouter l'éclairage d'ambiance` règle leurs canaux 1 et 2 d'après leurs couleurs avant l'export,
en une étape d'annulation ; `Exporter tel quel` les laisse ; `Les afficher` les liste dans la
liste des frames au lieu d'exporter. L'avis de signature n'en fait pas partie.

Une frame qui démarre l'effet qu'un canal joue déjà (les frames d'une animation qui le démarrent
toutes, une frame réaffichée) le laisse tourner, sauf si sa durée est écoulée.

## La valeur par défaut

`Fichier -> Paramètres du projet...` a un champ `Lumière de haut-parleur` par canal : ce que le
canal affiche tant qu'aucune frame n'a rien démarré et après un effet avec une durée. Sans valeur,
le canal est éteint. Un projet sans aucun réglage de lumière de haut-parleur est exporté avec
l'éclairage d'ambiance (voir plus haut).

## L'aperçu

`Affichage -> Aperçu des lumières de haut-parleur` affiche deux haut-parleurs à côté du canevas et
dans le testeur de frames (désactivé jusqu'à ce qu'on l'active).
`Réglages -> Apparence -> Aperçu des lumières de haut-parleur` les configure. Comme la taille des
pixels du canevas, c'est un réglage de l'éditeur, pas du projet, car les machines diffèrent : la
`Forme` (un anneau de LED, `Cercle`, ou des LED autour d'un `Rectangle` debout), le nombre de
`LED` par haut-parleur, et le canal que montrent le `Haut-parleur gauche` et le
`Haut-parleur droit`.

- À côté du canevas, les haut-parleurs se trouvent à la hauteur du milieu de la frame colorisée ;
  faire glisser la bordure entre un haut-parleur et le canevas agrandit ou réduit les deux
  haut-parleurs (conservé pour le prochain démarrage). Ils jouent ce que jouent les canaux
  pendant que la frame sur le canevas s'affiche : pour chaque canal, la dernière frame jusqu'à
  celle-ci dans la liste des frames qui modifie le canal, la valeur par défaut avant cela.
- Dans le testeur de frames, à côté du plan de 32 lignes et de celui de 64 lignes, ils jouent ce
  que libserum démarre pendant que les frames sont fournies, à partir des valeurs par défaut du
  projet chargé, comme le DMD le recevrait.

L'aperçu exécute le code d'effets du firmware du DMD lui-même, de sorte que les effets ont le même
aspect que sur la machine, aux couleurs propres des LED près.

## Dans les fichiers

Les effets, les valeurs par défaut et les réglages des frames sont conservés dans le fichier de
projet (avec les noms des effets), de même que l'origine des couleurs de l'éclairage d'ambiance.
Tout sauf cette dernière va dans le `.cROMc` et le `.cRZ` exporté pour les éditeurs antérieurs, où
libserum les lit.
