# Scènes

## Qu'est-ce qu'une scène

Une scène est une courte animation que libserum joue de lui-même : quand une frame du jeu la
lance, la scène se déroule, frame après frame, devant les frames du jeu ou derrière elles comme
arrière-plan. Une explosion quand un jackpot est allumé, une séquence de titre en mode attract,
un ciel animé derrière le score.

Les frames d'une scène sont des frames de votre projet, colorées comme n'importe quelle autre.
Leurs originaux ne sont pas des frames de ROM mais des marqueurs qui nomment la scène et la place
de la frame dans celle-ci. Le jeu ne les affiche jamais ; libserum les joue dans l'ordre.

Les scènes nécessitent un projet avec des frames de ROM en 128x32.

## Créer une scène

1. Dans la section `Scènes` de la barre latérale gauche, appuyez sur `Nouveau`. La fenêtre de
   scène demande l'ID de la scène, ses groupes et ses frames, et la durée par défaut des frames.
   Une scène d'arrière-plan se joue derrière les frames du jeu.
2. L'éditeur ajoute une frame pour chaque frame de la scène, non colorée, après la dernière frame
   du projet.
3. Un double clic sur la scène liste ses frames dans la bande. Colorez-les comme n'importe quelle
   frame ; la HD, les arrière-plans et les sprites y fonctionnent aussi. `Quitter la scène` sous
   le filtre de frames permet de revenir.
4. Quand la scène remplace une animation déjà colorisée, inutile de la coloriser à nouveau :
   sélectionnez les frames de l'animation sans aucun pixel sélectionné et copiez-les
   (`Ctrl/Cmd+C`), listez les frames de la scène, sélectionnez-en autant et collez
   (`Ctrl/Cmd+V`). Chaque frame de la scène prend l'image de sa frame copiée, dans l'ordre, et
   garde son marqueur.

La section `Scène` de l'Inspecteur contient les réglages de la scène pendant que l'une de ses
frames est affichée. Les modifications attendent `Appliquer`.

Chaque frame commence avec la durée par défaut des frames de la scène. Une frame peut s'afficher
plus ou moins longtemps : réglez sa `Durée` dans la section `Frame`. Quand la scène remplace une
animation de la ROM, chargez-en un dump dans le `Testeur de frames`, allez à la première frame de
l'animation et appuyez sur `Durées vers la scène…` : les frames de la scène prennent les durées de
l'animation en une seule étape.

## La lancer

Une frame du jeu lance la scène par son déclencheur : choisissez la scène dans `Scène` de la
section `Frame`, ou faites glisser la scène de la liste sur le canevas, pour chaque frame
sélectionnée. `Avec déclencheurs` du filtre de frames liste les frames qui lancent quelque chose.

Une scène d'arrière-plan se joue à travers le masque d'arrière-plan des frames qui suivent, là où
elles laissent apparaître un arrière-plan.

`Démarre` dans la section `Scène` indique quand la scène démarre après son déclencheur. Quand la
scène remplace une animation de la ROM qui commence après une frame qui reste affichée pendant
une durée variable, déclenchez-la depuis cette frame et choisissez `Avec la frame suivante` : la
scène démarre exactement quand la ROM passe à la suite.

## La regarder

`Lire` avec la vue Runtime active (voir le chapitre suivant) joue les frames du jeu comme le
ferait libserum, scènes comprises. Le testeur de frames nomme la scène et sa frame pendant qu'une
scène se joue.

Manuel : "Scènes et mise à l'échelle", "Liste des frames".
