# Vérifier un projet

`Fichier -> Vérifier le projet...` cherche dans toutes les frames et tous les sprites les données
que le runtime ne peut pas utiliser telles quelles, et liste ce qu'il trouve. La vérification ne
modifie rien. Un clic sur une ligne affiche sa frame ou sélectionne son sprite dans la barre
latérale gauche. La fenêtre peut rester ouverte pendant le travail ; elle montre l'état de la
dernière vérification, et `Vérifier à nouveau` en fait une nouvelle.

## Erreurs

Les erreurs sont des données endommagées. Elles peuvent s'afficher mal sur une machine, ou pire :

- des pixels d'un original avec une nuance que la ROM n'a pas, par exemple la nuance 4 dans un
  projet à 4 couleurs, dont les nuances vont de 0 à 3 ;
- des pixels dynamiques d'un jeu dynamique qui n'existe pas : une frame a les jeux 0 à 31, un
  sprite 0 à 8 ;
- un masque de comparaison, un arrière-plan ou un sprite désigné par une frame et qui n'existe pas
  (`pb. de réf.` dans la liste des frames, voir "Liste des frames").

De telles données viennent le plus souvent d'un projet d'un éditeur antérieur. Une frame qui en est
pleine est rarement une image du jeu : regardez-la, et supprimez-la si ce n'en est pas une.

`Réparer la sélection` retire les dommages des lignes sélectionnées ; sélectionnez `Erreurs` pour
les prendre toutes. Ce qui était voulu ne peut pas être connu, l'éditeur ne devine donc rien :

- un pixel dont la ROM n'a pas la nuance prend la nuance 0 (éteint) ;
- un pixel dynamique d'un jeu qui n'existe pas n'est plus dynamique ;
- un masque, un arrière-plan ou un sprite qui n'existe pas n'est plus désigné. Les sprites placés
  derrière un tel sprite avancent d'un emplacement.

Une réparation est une seule étape, que `Annuler` reprend. Un sprite dont l'original a de mauvaises
nuances ne peut pas être réparé, car c'est par elles qu'il est trouvé : capturez-le à nouveau (voir
"Sprites"). Dans un projet d'équipe, rien n'est réparé tant qu'un partenaire travaille sur l'une
des frames ou l'un des sprites sélectionnés.

## Remarques

Les remarques concernent des données saines, mais peut-être pas terminées ou pas voulues :

- un emplacement de sprite vide suivi d'emplacements utilisés : le runtime laisse de côté les
  sprites qui suivent ;
- dans un projet qui n'affiche que son plan 256x64, une frame pour laquelle le runtime n'affiche
  rien, parce qu'elle, son arrière-plan ou l'un de ses sprites n'a pas d'image ;
- une frame avec plus de sprites que le nombre conseillé (voir "Sprites") ;
- une frame qui n'est jamais affichée : une autre frame est identique pour le runtime (le même
  original sous le même masque de comparaison et le même mode) et est toujours trouvée avant elle.
  Le runtime cherche à partir de la dernière frame trouvée ; de deux frames identiques qui se
  suivent, il n'atteint donc jamais la seconde. Sa colorisation est du travail perdu : supprimez la
  frame, ou distinguez les deux avec un autre masque de comparaison. Seuls les cas certains sont
  listés. Les frames avec un déclencheur et celles des scènes sont laissées de côté, et des frames
  identiques séparées par d'autres, comme dans une animation qui se répète, sont trouvées tour à
  tour.

## Quand l'éditeur vérifie de lui-même

- Après avoir ouvert les fichiers d'un éditeur antérieur : la fenêtre apparaît s'il y a des
  erreurs.
- Avant `Exporter .cROMc...` : s'il y a des erreurs, l'éditeur demande s'il faut les afficher ou
  exporter le projet tel quel.
- À chaque enregistrement. Les erreurs que le projet avait à son ouverture, ou qui sont venues avec
  un paquet ou les modifications d'un membre de l'équipe, ne sont pas mentionnées. Si des erreurs
  sont apparues depuis, le projet est enregistré quand même et l'éditeur le dit : c'est un défaut
  de l'éditeur, ou d'un plugin qui a modifié le projet. Merci de le signaler. `Signaler...` copie
  les détails (la version, les erreurs et vos étapes depuis le dernier enregistrement, visibles
  auparavant dans les détails du message) et ouvre la page des problèmes de l'éditeur sur GitHub
  pour les y coller. Rien n'est envoyé tout seul. Chaque erreur est mentionnée une seule fois.

Les remarques seules ne font rien apparaître. Une sauvegarde automatique ne vérifie pas.
