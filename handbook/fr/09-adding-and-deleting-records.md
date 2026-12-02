# Ajouter et supprimer des enregistrements

Les frames peuvent être supprimées ; les sprites, les arrière-plans et les masques de comparaison
peuvent être ajoutés et supprimés. Chaque numéro qui renvoie à un tel enregistrement suit, dans
le projet et dans le `.cRP`, et chacune de ces opérations peut être annulée (voir "Annuler et
rétablir").

Où :

| Opération | Où |
| --- | --- |
| Supprimer les frames sélectionnées | `Édition -> Supprimer des frames...` ; le menu contextuel de la liste des frames ; `Delete` ou `Backspace` dans la liste des frames |
| Supprimer les frames sélectionnées plus courtes que N ms | `Édition -> Supprimer les frames plus brèves que...` ; le menu contextuel de la liste des frames |
| Ajouter les frames d'un dump | `Fichier -> Ajouter des frames depuis un dump...`, voir "Ajouter des frames à partir d'un dump" |
| Ajouter une frame peinte dans les couleurs originales ("fausse frame") | `Édition -> Nouvelle frame depuis les couleurs originales`, voir ci-dessous |
| Supprimer les frames identiques à d'autres | la section `Masque de comparaison` de l'Inspecteur, voir "Frames identiques et pixels communs" |
| Nouveau masque de comparaison, supprimer celui qui est sélectionné | `Nouveau` et `Supprimer` au-dessus de la liste dans la section `Masques de comparaison` du navigateur de gauche |
| Nouvel arrière-plan à partir de la frame courante, supprimer celui qui est sélectionné | `Nouveau` et `Supprimer` dans la section `Arrière-plans` |
| Nouveau sprite, supprimer celui qui est sélectionné | `Nouveau` et `Supprimer` dans la section `Sprites` |

Limites : au moins 1 frame et au plus 64 masques de comparaison, 65535 sprites et 65535
arrière-plans (voir "Fichiers de projet", "libserum 2.9"). `Nouveau` est désactivé à la limite,
`Supprimer` tant que rien n'est sélectionné, les deux entrées de frames tant qu'aucune frame
n'est sélectionnée ou que le projet n'a qu'une seule frame.

Chaque suppression demande d'abord confirmation. La question nomme ce qui disparaît et ce qui en
découle (combien de frames restent, combien de frames utilisent l'enregistrement), `Annuler` est
le bouton par défaut, et la barre d'état indique le résultat avec ses nombres, par exemple
`3 frame(s) supprimée(s), il en reste 12` ou
`Arrière-plan 1 supprimé, 4 frame(s) n'ont plus d'arrière-plan ; il reste 6 arrière-plan(s)`.
Ajouter ne demande rien, sauf le nom d'un nouveau sprite. Supprimer des frames d'une scène rend
la scène plus petite et renumérote ses frames suivantes, voir "Scènes et mise à l'échelle".

Après une opération, et après son annulation ou son rétablissement, la sélection est sur
l'enregistrement nouveau ou rétabli, ou sur l'enregistrement qui a pris la place d'un
enregistrement supprimé (le dernier si l'enregistrement supprimé était le dernier). Supprimer des
frames alors que la frame courante n'en fait pas partie (les frames identiques à elle, par
exemple) laisse cette frame courante. Les frames rétablies sont toutes sélectionnées. Le filtre
de frames reste tel quel : si la frame
qui serait sélectionnée est masquée par le filtre, c'est la frame listée suivante qui l'est. La
lecture s'arrête, une sélection du canevas et un dégradé libre en attente sont abandonnés, et
après un changement des frames la sélection de capture de sprite aussi.

## Une frame peinte dans les couleurs originales

`Édition -> Nouvelle frame depuis les couleurs originales` (le `To Source Frame` de l'éditeur
Win32) ajoute une frame qu'aucun dump ne contient : une "fausse frame", par exemple pour un
sprite, une zone de détection, une séquence dynamique ou un arrière-plan. Peignez l'image de la
frame courante uniquement dans les couleurs originales brutes (les 4 ou 16 couleurs qu'affiche
une frame non colorisée, qu'un nouveau projet a aussi comme couleurs d'édition), sur le plan des
frames originales (SD dans un projet avec un plan 256x64 supplémentaire). La commande relit cette
image comme une frame originale, chaque pixel prenant la nuance de sa couleur, et l'ajoute après
la dernière frame, non colorisée et affichée pendant 100 ms, comme le fait l'éditeur Win32. La
frame courante garde son image ; l'annulation retire de nouveau la nouvelle frame. Si un pixel a
une autre couleur, rien n'est ajouté et un message nomme le premier pixel concerné.

## Dupliquer une frame

`Édition -> Dupliquer la frame...` (`Ctrl/Cmd+J`) copie la frame courante juste après elle, dans
sa section : le même original, la même image, la même durée et les mêmes tags, par exemple pour
la masquer autrement ou pour conserver son état pendant que vous travaillez dessus. Le menu
contextuel de la liste des frames la propose aussi, pour la frame cliquée.

- Une fenêtre liste les réglages que la frame utilise, et seulement ceux-là, regroupés comme
  dans `Copier les réglages de frame...` : zones dynamiques, leurs couleurs et ombres,
  arrière-plan et masque d'arrière-plan, sprites, rotations de couleurs, masque de comparaison et
  mode forme, déclencheur, lumières de haut-parleur et événements DOF. Cochez ce que la copie
  reprend. Au départ, tout est coché sauf le déclencheur et les événements DOF, qui feraient
  aussi se déclencher la copie ; votre choix est conservé pour la prochaine fois. Une frame qui
  n'utilise aucun d'entre eux est copiée sans question.
- Avec une sélection sur le canevas de la frame, la copie ne contient que les pixels
  sélectionnés : là, elle reprend l'original, l'image et les zones dynamiques de la frame. Tout le
  reste est noir, dans l'original (nuance 0) et dans l'image, sans zones dynamiques.
- Sans sélection, la copie a l'original de la frame, si bien que libserum trouve la frame qui la
  précède : la copie n'est identifiée qu'une fois qu'elle a un autre masque de comparaison ou un
  autre mode forme.
- Les frames d'une scène et l'avis de signature ne peuvent pas être dupliqués (une scène reçoit
  davantage de frames dans ses réglages).
- C'est une seule étape d'`Annuler`.

## Déplacer des frames

Les frames sélectionnées peuvent être placées ailleurs dans le projet, si bien qu'un projet peut
être trié sans autre outil. Elles se déplacent en un seul bloc, dans leur ordre, et sont
renumérotées avec les frames intermédiaires ; tout ce qu'une frame possède la suit. Une seule
étape d'annulation.

- Faites glisser les frames sélectionnées dans la bande des frames et déposez-les : sur la
  moitié gauche d'une frame, elles vont avant elle, sur la moitié droite après elle, après la
  dernière frame après la dernière. Une ligne verticale entre les frames indique où elles vont ;
  près des extrémités de la bande, celle-ci défile. (Appuyer sur une frame sélectionnée et
  déplacer la souris démarre le glissement ; sélectionnez des plages avec Shift+clic.)
- `Édition -> Avancer les frames` (`Alt+Left` ou `Alt+Up` dans la bande des frames) les place
  avant la frame affichée avant la première sélectionnée ; `Reculer les frames` (`Alt+Right` ou
  `Alt+Down`) après la frame affichée après la dernière sélectionnée. Avec un filtre de frames,
  c'est la voisine dans la bande, pas forcément dans le projet.
- `Édition -> Déplacer les frames vers...` demande le numéro de la frame avant laquelle les
  placer ; le nombre de frames les place après la dernière frame. Le numéro est celui que la
  frame a maintenant, y compris quand les frames vont vers la fin.
- Pour un chemin plus long, marquez les frames et cherchez l'endroit ensuite :
  `Marquer les frames à déplacer`, dans le menu `Édition` et le menu du clic droit de la bande
  des frames, retient les frames sélectionnées. Elles reçoivent un contour orange en pointillés,
  et la ligne d'état de la frame indique combien il y en a, y compris celles qu'un filtre de
  frames masque. Allez maintenant n'importe où (la bande, une section, un signet, un filtre, même
  d'autres modifications) ; la sélection peut changer, les marques restent. Faites un clic droit
  sur la frame où elles doivent aller et choisissez
  `Déplacer les frames marquées avant cette frame` ou
  `Déplacer les frames marquées après cette frame`, ou utilisez les entrées pour la frame
  courante dans le menu `Édition`. Les marques prennent fin avec le déplacement ; un
  déplacement qui ne peut pas s'exécuter les laisse. `Annuler le marquage des frames` y met fin
  sans déplacement, et marquer de nouveau les remplace. Les marques ne sont pas enregistrées avec
  le projet, et ces entrées n'ont pas de raccourci tant que vous ne leur en donnez pas (voir
  "Raccourcis clavier").
- Ensuite, les frames déplacées sont sélectionnées là où elles se trouvent désormais ; la barre
  d'état indique leurs nouveaux numéros.
- `Aller là où étaient les frames` (`Alt+R`), dans le menu `Édition` et le menu du clic droit de
  la bande des frames, revient en arrière pour continuer à partir de là après l'un de ces
  déplacements : à la première frame restée en place après la première frame déplacée, ou, quand
  elles venaient de la toute fin, à la frame qui les précédait. Il suit cette frame quand son
  numéro change, et reste disponible jusqu'au déplacement suivant.

Les sections suivent leurs frames :

- une section dont toutes les frames se déplacent va avec elles ;
- une section dont la première frame se déplace sans le reste : l'éditeur demande d'abord.
  `Laisser la section ici` la fait commencer à sa première frame qui reste ; les frames déplacées
  appartiennent à la section où elles arrivent. `Déplacer la section avec les frames` la fait
  commencer là où va sa première frame ; les frames qui restent appartiennent alors à la section
  qui les précède. `Annuler` ne déplace rien. Une seule réponse vaut pour chaque section que le
  déplacement scinde, et la barre d'état indique alors où chacune d'elles commence ;
- des frames déposées (ou déplacées avec `Déplacer les frames vers...`) juste avant la première
  frame d'une section rejoignent cette section, qui commence alors à la première frame déplacée,
  sauf si les frames apportent une section à elles ; `Reculer les frames` au-delà de la dernière
  frame d'une section les y maintient, tout comme
  `Déplacer les frames marquées après cette frame` sur sa dernière frame ;
- sinon, les frames déplacées appartiennent à la section de la frame qui les précède.

Les frames sources des sprites suivent leurs frames, tout comme les palettes importées des
anciens projets Win32. Un projet ne conserve celles-ci que pour ses premières frames, si bien
qu'une frame sans palette importée déplacée avant une frame qui en a une reçoit une palette vide
(noire).

## Supprimer des frames

Tout ce qu'une frame possède part avec elle : original, frame colorisée, données dynamiques,
masque d'arrière-plan, rotations, emplacements de sprite, attribution de masque et
d'arrière-plan, déclencheur et durée. Les frames qui la suivent remontent, si bien que les
numéros de frame changent. Les masques de comparaison, les arrière-plans et les sprites restent,
y compris ceux qu'aucune frame restante n'utilise.

Toutes les frames sélectionnées ne peuvent pas être supprimées : la barre d'état indique
`Non supprimé : les N frame(s) disparaîtraient toutes, et un projet garde au moins une frame`.

`Supprimer les frames plus brèves que...` demande une durée en millisecondes (préréglée : 15, la
durée en dessous de laquelle une frame non colorisée est inactive) et supprime celles des frames
sélectionnées dont la durée est inférieure. Une frame d'exactement cette durée reste. La question
indique alors combien de frames sélectionnées cela représente ; s'il n'y en a aucune, la barre
d'état le dit et rien n'est demandé.

Ce qui suit une frame supprimée dans le `.cRP`, selon les règles de l'éditeur Win32 :

- sa palette importée, si le projet a des palettes importées pour elle ;
- les sections : une section dont la première frame est supprimée commence à la frame restante
  suivante. Si une autre section commence entre son ancienne première frame et cette frame (la
  section n'a plus de frame), elle est retirée. Les premières frames situées après une frame
  supprimée remontent. Un cas diffère de l'éditeur Win32 : une section dont les frames vont
  jusqu'à la fin du projet et sont toutes supprimées est retirée aussi, alors que l'éditeur Win32
  la conserve avec une première frame située après la dernière frame ;
- les frames sources des sprites : le `.cRP` enregistre pour chaque sprite la frame dont il a été
  pris et le rectangle. Un numéro de frame source situé après une frame supprimée remonte ; un
  sprite dont la frame source est supprimée perd son rectangle source (la première valeur est
  mise à `0xFFFF`), comme dans l'éditeur Win32.

## Sprites

`Nouveau` demande un nom et ajoute un sprite vide après le dernier : aucun pixel, aucune zone de
détection, mode forme désactivé, aucun contenu dynamique. Un nom a de 1 à 31 caractères et ne
doit pas être le nom d'un autre sprite ; sinon rien n'est ajouté et la barre d'état dit pourquoi.
Le nouveau sprite est sélectionné. `Capturer` lui donne ensuite son image. Le `.cRP` enregistre
la frame courante comme sa frame source, sans rectangle source.

Ce qu'un nouveau sprite a en outre, selon le projet :

| Projet | Nouveau sprite |
| --- | --- |
| ordinaire | pas de HD (comme dans l'éditeur Win32) ; `Créer le sprite HD` l'ajoute |
| original 256x64 | ses données 256x64, vides, car le runtime ne rend une frame que si chaque sprite qui lui est attribué les a |
| original 192x64 | pas de données de plan supplémentaire, comme tous les sprites de ce projet |

`Supprimer` retire le sprite des emplacements de sprite de chaque frame. Les emplacements qui le
suivent se resserrent, afin que les sprites restants de la frame soient toujours recherchés (la
liste du runtime s'arrête au premier emplacement vide) ; l'emplacement vidé à la fin conserve les
limites du dernier emplacement. Les sprites de numéro plus élevé prennent un numéro de moins, dans
chaque frame et dans les tables du `.cRP` (noms, frames sources, rectangles sources et
indicateurs de miroir).

## Arrière-plans

`Nouveau` ajoute un arrière-plan avec l'image colorisée de la frame courante, telle qu'elle est
enregistrée : pas l'image composée avec l'arrière-plan propre de la frame, le contenu dynamique
et les sprites. Aucune frame ne lui est attribuée.

| Projet | Nouvel arrière-plan |
| --- | --- |
| ordinaire | l'image SD ; pas d'image HD (comme dans l'éditeur Win32) |
| original 256x64 | l'image 256x64, et nécessite une frame courante qui en a une : sinon `Non ajouté : la frame N n'a pas de frame 256x64 pour en faire un arrière-plan` |
| original 192x64 | l'image 192x64 |

`Supprimer` retire l'arrière-plan des frames qui l'utilisent (elles n'ont alors plus
d'arrière-plan) et donne aux arrière-plans de numéro plus élevé un numéro de moins dans chaque
frame.

## Masques de comparaison

`Nouveau` ajoute un masque vide (rien de masqué) après le dernier et le sélectionne. Aucune frame
ne l'utilise : `Attribuer masque` l'attribue, tout comme le fait de faire glisser le masque de la
liste `Masques de comparaison` sur le canevas (voir
"Glisser-déposer sur le canevas"). Le masque porte le nom qu'a son emplacement dans le `.cRP`.

`Supprimer` supprime le masque sélectionné. Si des frames l'utilisent, la question dit combien et
lesquelles, et qu'elles seront comparées sans masque, ce qui change la façon dont le runtime les
identifie ; elles sont mises à `Aucun`. Les masques de numéro plus élevé prennent un numéro de
moins dans chaque frame, et les noms de masques du `.cRP` les suivent. (L'éditeur Win32 n'a aucun
moyen de supprimer un masque. Les 64 emplacements de masque y existent toujours et le nombre de
masques dans le fichier est le numéro attribué le plus élevé plus un. L'éditeur Qt écrit les
masques que le projet possède ; une frame ne renvoie jamais à un masque qui n'est pas écrit.)
