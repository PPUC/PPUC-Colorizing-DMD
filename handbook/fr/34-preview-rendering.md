# Rendu de l'aperçu

libserum fait foi pour chaque pixel composé à l'exécution. Il existe deux moteurs de rendu :

- La **vue Runtime**, la lecture à l'exécution et `Exporter la frame courante en PNG...` montrent
  la sortie propre de libserum, voir "Vue Runtime".
- Le **canevas d'édition et les vignettes** utilisent le moteur de rendu propre de l'éditeur, qui
  dessine les couches en cours d'édition et doit rester peu coûteux. Il suit les règles de
  libserum et est vérifié par rapport à libserum par des tests automatisés sur des projets
  construits dans les trois dispositions et par `colorizing_qt_v2_preview_diff` sur des projets
  réels (voir "Testing Checklist").

Les règles que suit le moteur de rendu de l'éditeur, dans l'ordre de libserum :

- Les pixels de la frame sont déterminés à partir des données d'arrière-plan, statiques et
  dynamiques en un seul parcours. L'arrière-plan apparaît là où son masque est mis et où
  l'original vaut 0 ; une zone dynamique prend la couleur de son jeu pour la nuance de l'original.
- Un pixel dynamique allumé projette l'ombre de son jeu sur ses voisins dans les directions du
  jeu. Une ombre ne couvre jamais un contenu dynamique allumé, et la première ombre sur un pixel
  reste.
- Les sprites sont recherchés sur la frame originale et dessinés après la frame et ses ombres,
  dans l'ordre où ils ont été trouvés. Les règles sont listées dans "Sprites".
- Dans un projet avec des frames originales en 256x64, une frame sans ses données 256x64 est
  noire, et la règle de libserum pour les données dynamiques 256x64 des sprites s'applique : le
  sprite numéro N ne les garde que si la frame numéro N a des données 256x64.

Sur le plan qui a la taille de la frame originale (128x32 dans un projet ordinaire, 256x64 et
192x64 dans les deux autres dispositions), le moteur de rendu de l'éditeur et libserum donnent les
mêmes pixels, avec une exception voulue : dans un projet avec des frames originales en 256x64, une
frame dont l'arrière-plan ou le sprite n'a pas ses données 256x64 est tout de même dessinée sans
elles, afin de pouvoir être éditée, alors que libserum n'affiche rien pour cette frame. Dernière
mesure : `afm_113b` 3047 frames sur 3047, `trn_174h` 5211 sur 5211, `hook_501` 3897 sur 3897,
`smb3` 4430 sur 4430, `frankst1` 303 sur 303 frames échantillonnées.

Sur le plan HD d'un projet ordinaire, le moteur de rendu de l'éditeur suit les couches de
libserum : la frame HD et l'arrière-plan HD tels quels, et par-dessus les zones dynamiques du plan
SD avec les couleurs SD (le masque dynamique HD et les couleurs HD enregistrés ne sont pas
utilisés, voir "Masques dynamiques"), un pixel de zone éteint sous le masque d'arrière-plan SD
laissé à l'image HD, et des ombres générées sur le plan HD, d'un pixel de large, à partir des
tables d'ombres SD. Un test automatisé compare l'ensemble du plan HD avec libserum pour une frame
avec des statiques HD, des zones, des ombres et un arrière-plan, construite en rangées pour que
l'agrandissement de libserum n'ait rien à arrondir, et vérifie que d'autres masques dynamiques et
couleurs HD enregistrés ne changent rien.

Différences connues, toutes sur le plan HD d'un projet ordinaire. libserum agrandit une fois
(Scale2x) ce qu'il rend en 128x32 avant de le placer par-dessus. L'éditeur double les pixels à la
place.

- **Bords des zones dynamiques.** Scale2x arrondit les coins : un pixel au bord d'un glyphe prend
  la couleur d'un pixel 128x32 voisin, ou est laissé à la frame HD en dessous. Devant un
  arrière-plan, l'image d'arrière-plan ou une scène d'arrière-plan, les zones sont agrandies comme
  si elles se trouvaient sur du noir, puis placées sur l'arrière-plan, qu'il ait une image HD ou
  non : un coin arrondi montre l'arrière-plan, et les coins intérieurs d'une diagonale prennent la
  couleur du glyphe par-dessus l'arrière-plan. La texture de l'arrière-plan ne change pas la forme.
  C'est tout ce qui reste des différences dynamiques : dans `trn_174h`, 113940 pixels dans 4222
  des 5211 frames, 27 par frame, chacun étant un tel pixel de bord (avant que l'éditeur n'utilise
  les zones SD : 151384). Les ombres suivent la forme arrondie dans libserum et la forme doublée
  dans l'éditeur.
- **Bords des sprites et des arrière-plans.** libserum lit la frame originale agrandie là où il
  décide entre arrière-plan et frame, et arrondit les bords des sprites agrandis. L'éditeur double
  les pixels : un sprite sans HD est son image 128x32 avec chaque pixel doublé, et un sprite HD
  garde les pixels 128x32 doublés là où le sprite est dynamique. Des pixels isolés diffèrent le
  long de ces bords, par exemple dans les frames 1455 et 697 de `trn_174h` (782 pixels en tout).
- **Les frames sans HD** n'ont pas du tout de plan HD dans l'éditeur. L'image agrandie de 64
  lignes qu'en fait libserum n'est visible que dans la vue Runtime.
- **Une frame avec HD dont l'arrière-plan n'a pas d'image HD** est, d'après le code de libserum
  (`HasHdStaticContent()`), rendue comme une frame sans HD, agrandie à partir du 128x32. L'éditeur
  montre la frame HD sans l'arrière-plan. Non mesuré : aucun des projets réels n'en a.

Pour tous ces cas, la vue Runtime avec `Plan runtime : 64 lignes` montre l'image réelle.
