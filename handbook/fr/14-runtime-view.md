# Vue Runtime

`Affichage -> Vue Runtime` (`Ctrl/Cmd+R`) montre la frame courante sur le canevas telle que
libserum la rend, à la place des couches éditables. Le bouton à cocher `Runtime` de la barre
d'outils, à droite des
contrôles de lecture, est le même interrupteur et indique si la vue est active. L'image est la
sortie propre de libserum, pas le rendu de l'éditeur :
l'éditeur passe à libserum une petite colorisation qui contient cette frame et ce qu'elle utilise
(son masque de comparaison, son arrière-plan, les sprites de sa liste de sprites), lui transmet
l'original de la frame et montre le plan qui revient. Rien n'est écrit sur le disque.

Tant que la vue est active :

- Une ligne au-dessus de l'image indique
  `Vue Runtime : sortie de libserum, N lignes. Édition désactivée.`
  (`N lignes, en lecture` pendant la lecture), la ligne d'état de la frame indique
  `Frame N | Vue Runtime, N lignes | édition désactivée`, et les boutons des outils de dessin,
  `SD`, `HD`, `Masque`, `Dynamique` et `Arrière-plan` sont désactivés.
- Le canevas n'accepte ni clics ni traits, et aucune superposition n'est dessinée : ni masque de
  comparaison, ni masque dynamique, ni masque d'arrière-plan, ni limites de sprite, ni sélection,
  ni aperçu d'outil. La zone originale/de référence
  sous l'image reste.
- L'Inspecteur continue de fonctionner. Une modification du document apparaît aussitôt dans
  l'image : une modification faite dans l'Inspecteur, annuler et rétablir.
- `Voir le fond` et `Voir les sprites` n'ont aucun effet : libserum rend toujours l'arrière-plan
  attribué et les sprites qu'il trouve.
- Ouvrir le canevas du sprite (`Éditer sprite`) désactive la vue.

Désactiver la vue revient à l'édition exactement comme elle était : le même mode, le même outil,
les mêmes superpositions et la même sélection.

Quel plan est montré :

- Dans un projet ordinaire, `Affichage -> Plan runtime : 32 lignes` (`Ctrl/Cmd+3`) et
  `Plan runtime : 64 lignes`
  (`Ctrl/Cmd+6`) choisissent entre ce que reçoit un écran à 32 lignes et ce que reçoit un écran à
  64 lignes. Quand la vue
  est activée, elle démarre avec le plan du mode d'édition, 32 lignes en SD et 64 lignes en HD.
  Le plan à 64 lignes existe pour chaque frame : pour une frame sans HD, c'est la mise à l'échelle
  par libserum de l'image en 128x32, que l'éditeur ne peut montrer d'aucune autre façon.
- Un projet avec des frames originales en 256x64 ou en 192x64 a un seul plan et pas de choix ; les
  deux entrées de menu sont masquées.

Quand libserum n'a pas d'image, la raison est affichée à sa place :

- `libserum identifies this frame and shows no picture for it.` Dans un projet avec des frames
  originales en 256x64, c'est une frame sans ses données en 256x64, ou avec un arrière-plan ou un
  sprite qui ne les a pas.
- `libserum identifies this frame and skips it: it is inactive (shorter than 15 ms and not
  colorized), so a machine keeps the picture it shows.` Ce sont les frames que la liste des frames
  marque
  `inactive`, voir "Liste des frames". La ligne d'état de la frame se termine par `| inactive` pour
  elles.
- `libserum does not identify this frame.` Aucune frame du projet ne correspond à l'original.
- `libserum: ...` avec le texte d'erreur propre de libserum, si la frame n'a pas pu être chargée.

La lecture avec la vue active est faite par libserum. `Lire` lui transmet les frames de la liste
dans l'ordre de la liste, à partir de la frame courante, avec les durées habituelles ; libserum
garde son état d'une frame à la suivante comme sur une machine, et ses rotations de couleurs
tournent sur l'horloge propre de libserum : l'éditeur appelle l'étape de rotation de libserum quand
libserum indique que la suivante est due et montre les plans que libserum contient alors. Il ne
fait lui-même tourner aucune couleur dans cette vue. Hors lecture, la vue est une image fixe ; rien
n'y tourne. Une image fixe d'une frame qui démarre une scène montre ce que la lecture montre pour
cette frame : la scène démarre, de sorte que la première frame d'une scène d'arrière-plan est
derrière la frame. Une image fixe d'une frame d'une scène montre l'image propre de cette frame.
Changer la vue ou son plan arrête la lecture.

**L'identification des frames dépend de l'ordre.** libserum ne reconnaît pas une frame par son
image seule. Chaque frame a un masque de comparaison et un mode forme, et son hash est calculé à
partir de son original sous ce masque. Les masques sont partagés, de sorte que plusieurs frames
peuvent avoir le même hash : des frames qui ne diffèrent que là où leur masque les couvre, ou une
frame d'un masque qui ressemble à une frame d'un autre masque sous le masque de cette dernière.
Pour un tel original, la réponse de libserum dépend de ce qu'il a identifié avant :

- sa recherche commence à la frame qu'il a identifiée en dernier (la première frame du projet après
  le chargement) et parcourt les frames dans l'ordre du projet, en recommençant au début une fois
  la fin atteinte ;
- la première fois qu'il rencontre un masque et un mode forme, il calcule le hash de la frame
  entrante avec eux et cherche des frames de ce masque et de ce mode avec ce hash ; le premier
  masque et mode qui en a une décide ;
- parmi ces frames, il prend la première à partir de l'endroit où il a rencontré ce masque et ce
  mode.

La lecture dans la vue Runtime suit cela exactement comme le fait une machine qui a chargé tout le
projet, en démarrant comme une machine qui vient de charger le projet. Ainsi, parmi plusieurs
frames qui correspondent à un original, elle montre celle qu'une machine montre après les frames
jouées auparavant, qui n'est pas forcément
la frame sélectionnée dans la liste. Là où les deux diffèrent, la vue le signale : la ligne d'état
de la frame se termine par `| identified as frame N`, la ligne au-dessus de l'image ajoute
`Remarque : libserum identifies this ROM frame as frame N.`, et l'infobulle de la ligne d'état
l'explique. Un auteur qui voit cela a deux frames qu'une machine ne peut pas distinguer dans cet
ordre, ce qui signifie généralement que l'une d'elles a besoin d'un autre masque de comparaison.

Hors lecture, la vue montre la frame sélectionnée rendue seule, quoi qu'une machine fasse de son
original. Si une machine venant de la frame qui la précède dans le projet (de la
première frame, pour la première) identifiait l'original comme une autre frame, la ligne d'état
se termine par `| after frame M: frame N` et la ligne au-dessus de l'image ajoute
`Remarque : after frame M a machine identifies this ROM frame as frame N.` L'image reste celle de
la frame sélectionnée. Cette indication est calculée à partir de la règle de recherche ci-dessus et
ne coûte aucun rendu.

Comment la lecture est chargée : le projet n'est jamais chargé en entier dans libserum. L'éditeur
charge une fenêtre : les prochaines frames à jouer, au plus 48, avec toutes les autres frames du
projet qui participent à leur identification. Ce sont les frames qui correspondent à l'original
d'une frame jouée (celles où la recherche peut s'arrêter et à partir desquelles elle peut
commencer) et, pour chacune d'elles et chacun de leurs masques et modes forme, la première frame
avec ce masque et ce mode à partir d'elle (les frames où la recherche rencontre le masque). Avec
elles, la recherche se déroule dans la fenêtre comme dans tout le projet.
Une fenêtre contient généralement quelques frames de plus qu'elle n'en joue ; elle cesse de
grandir à 160 frames, et joue alors moins de 48. Quand la lecture dépasse une fenêtre, la suivante
est chargée et l'état d'identification de libserum est repris : la nouvelle fenêtre commence avec
la frame identifiée en dernier, et l'original transmis en dernier est transmis une fois de plus,
sans être vu. Charger une fenêtre prend de 15 à 100 ms sur les projets réels mesurés (environ 3 à
14 Mo chacun) ; un projet entier de 11199 frames se joue en 234 fenêtres.

Limites de cela :

- Ce que libserum garde des frames d'avant une fenêtre en dehors de l'identification, à savoir un
  passage en monochrome déclenché par une frame antérieure et la phase des rotations de couleurs en
  cours, recommence avec la fenêtre.
- Sur le plan à 64 lignes, libserum laisse des pixels isolés tels qu'une frame antérieure les a
  peints (vu sur un ou deux pixels dans 19 des 4430 frames jouées de `smb3` et 13 des 5211 de
  `trn_174h`). La frame antérieure en question diffère entre une fenêtre et une machine qui a joué
  tout le projet. Le plan à 32 lignes était identique dans chaque frame jouée.

Scènes et mise à l'échelle : la colorisation transmise porte les scènes et les réglages de mise à
l'échelle du projet (voir "Scènes et mise à l'échelle"), de sorte que ses scènes se jouent ici et
dans le testeur de frames, scènes d'arrière-plan comprises, et que le plan à 64 lignes est mis à
l'échelle comme le projet l'indique. Un `<rom>.pup.csv` à côté du projet n'est lu que pour un projet
sans scènes propres.

Ce que la vue ne montre pas :

- Les déclencheurs, et ce qu'un déclencheur fait sur une machine. Une frame avec un repli
  monochrome est affichée colorisée.

Ce que montre le canevas d'édition, par comparaison : c'est le rendu propre de l'éditeur des
couches en cours d'édition. Sur le plan qui a la taille de la frame originale, il suit les règles
de libserum et donne les mêmes pixels (voir "Rendu de l'aperçu" pour la façon dont cela est
vérifié). Sur le plan HD d'un projet ordinaire, il les suit aussi, avec des pixels doublés là où
libserum met à l'échelle avec des bords arrondis ; voir les différences connues à cet endroit.
