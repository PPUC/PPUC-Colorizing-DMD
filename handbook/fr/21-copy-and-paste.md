# Copier et coller

`Édition -> Copier` (`Ctrl/Cmd+C`) copie les pixels sélectionnés de la frame courante : leurs
couleurs sur le plan, les nuances originales des pixels de la ROM qu'ils montrent et, sur le plan
où se trouvent les zones dynamiques (voir "Masques dynamiques"), leurs valeurs de masque
dynamique ainsi que les couleurs et l'ombre de chaque jeu dynamique qu'ils utilisent. Ce qui est
conservé est le rectangle englobant de la sélection. Les couleurs vont aussi dans le
presse-papiers du système sous forme d'image PNG (transparente hors de la sélection). Le
presse-papiers interne est vidé à l'ouverture d'un projet.

`Édition -> Coller` (`Ctrl/Cmd+V`) lance le mode collage : les pixels copiés flottent au-dessus du
canevas de la frame, d'abord là où ils ont été collés la dernière fois (le premier collage après
une copie : là d'où ils ont été copiés), puis centrés sur la souris. Coller un objet qui entre
frame par frame ne demande alors que `Ctrl/Cmd+V`, quelques appuis sur les flèches et `Enter` sur
chaque frame. Chaque collage commence sans retournement, comme dans l'éditeur Win32. Une fine
ligne autour d'eux montre le rectangle copié ; elle passe entre les pixels et n'en recouvre
aucun. En mode collage :

- les flèches les déplacent d'un pixel, avec `Shift` de 10 ; les touches `2`, `4`, `6`, `8` du pavé
  numérique comme dans l'éditeur Win32 ;
- `K` les retourne horizontalement, `L` verticalement (à nouveau pour revenir) ;
- un clic ou `Enter` les colle sur la frame courante ou, avec plusieurs frames sélectionnées, sur
  chaque frame sélectionnée, et termine le mode collage (comme dans l'éditeur Win32) ;
- `Esc` annule.

Avec `Édition -> Rester en mode collage` coché, un clic ou `Enter` colle et le mode collage
continue : les pixels copiés peuvent être tamponnés à nouveau ailleurs, sur cette frame ou une
autre, jusqu'à ce que `Esc` y mette fin. La barre d'état l'indique après chaque tampon. Chaque
tampon est sa propre étape d'annulation. Le réglage est conservé pour tous les projets ; il est
désactivé au départ, comme fonctionne l'éditeur Win32.

Ce qu'un collage écrit, par frame : les couleurs, le masque dynamique, ainsi que les couleurs et
l'ombre des jeux dynamiques qu'utilisent les pixels copiés (`CopyDynaCol` de Win32). Variantes :

- `Coller où les originaux correspondent` (`Ctrl/Cmd+Shift+V`), ou `Shift` maintenu au clic ou à
  `Enter` : seulement les pixels dont la nuance originale sur la frame cible est égale à celle du
  pixel copié.
- `Coller le masque dynamique seul` (`Ctrl/Cmd+Alt+V`), ou `Alt` maintenu au clic : seulement le
  masque dynamique, sans couleurs ni couleurs de jeu. L'éditeur Win32 ne retourne pas cette
  variante ; ici, elle est retournée comme les autres.

Copier et coller agissent sur l'image de la frame dans tous les modes, aussi quand `Masque`,
`Dynamique`, `Arrière-plan` ou `Sél. capture` est actif. Ils ne sont refusés que pendant l'édition
d'un arrière-plan avec `Éditer le fond`.

Les pixels qui tombent hors du plan sont laissés de côté. Les frames sans image sur le plan HD ne
sont pas touchées lors d'un collage sur ce plan. Un collage est une seule étape annulable sur
toutes les frames qu'il a modifiées ; chaque frame garde sa part dans son propre historique de
pixels (en mode `Dynamique`, son historique de masque dynamique), voir "Annuler et rétablir".

Le contenu n'est collé que sur le plan d'où il a été copié (la vérification `Copy_Content` de
l'éditeur Win32) : un contenu SD sur le plan HD et un contenu HD sur le plan SD sont refusés avec
un message nommant les plans, de même qu'un contenu d'un projet d'une autre disposition. Sur le
plan HD d'un projet ordinaire, rien de dynamique n'est copié ni collé, puisque les zones sont
celles du plan SD. `Coller le masque dynamique seul` nécessite le plan dynamique.

Sur le canevas du sprite (`Éditer sprite`), `Copier` et `Coller` agissent sur le sprite, comme
dans la fenêtre de sprite de CDMD ; le presse-papiers est le même que sur le canevas de la frame :

- `Copier` place dans le presse-papiers les pixels du sprite qui ne sont pas transparents,
  rognés à leur rectangle englobant, avec leurs couleurs et leurs nuances originales (sans contenu
  dynamique). Collés dans des frames, ils se comportent comme une sélection de frame copiée.
- `Coller` remplace l'image du sprite, sur le plan qu'affiche le canevas, par le presse-papiers,
  placé dans le coin supérieur gauche du sprite ; le reste du sprite devient transparent. Une
  sélection copiée depuis une frame fait aussi de cette frame la frame source du sprite. C'est une
  étape d'annulation du sprite (`Annuler : modification du sprite`) ; ses modifications de pixels
  antérieures ne peuvent plus être annulées séparément.
- Le presse-papiers doit provenir du même plan (SD ou HD) d'un projet de même taille de frame et
  tenir dans un sprite (256x64) ; sinon, la barre d'état indique pourquoi. Sur le plan SD d'un
  sprite qui a des données HD, l'image HD est refaite à partir de l'image SD, comme le fait
  `Capturer`.
- Le retournement que fait CDMD avec K et L maintenus pendant le collage n'est pas proposé ici :
  collez retourné dans une frame et copiez depuis celle-ci.
- `Coller où les originaux correspondent`, `Coller le masque dynamique seul` et les outils de
  sélection ne fonctionnent que sur le canevas de la frame.

## Coller des frames sur des frames

Sans pixel sélectionné, `Copier` (`Ctrl/Cmd+C`) copie les frames sélectionnées elles-mêmes, comme
`Édition -> Copier les frames`. `Coller`
(`Ctrl/Cmd+V`) les pose alors sur les frames sélectionnées dans l'ordre, comme `Édition -> Coller
les frames sur les frames sélectionnées...` : la première frame copiée sur la première frame
sélectionnée, la deuxième sur la deuxième, et ainsi de suite. Une seule frame copiée va sur chaque
frame sélectionnée : pour garder l'image d'une frame sur une suite de frames, par exemple pour la
faire disparaître en fondu, copiez cette frame, sélectionnez la suite et collez. C'est ainsi qu'une animation déjà
colorisée devient une scène : sélectionnez ses frames, copiez-les, listez les frames de la scène
(voir "Scènes"), sélectionnez-les et collez. Avec des pixels sélectionnés, `Copier` copie ces
pixels comme avant ; la barre d'état indique alors comment copier les frames.

- Chaque frame sélectionnée prend l'image de sa frame copiée, en SD et en HD : une frame copiée
  avec HD lui donne la HD, une frame sans HD lui retire la sienne. Elle garde son original (les
  frames d'une scène gardent leurs marqueurs), sa durée, ses étiquettes et son déclencheur.
- Une fenêtre liste les réglages qu'utilisent les frames copiées, groupés comme dans `Copier les
  réglages de frame...`, sans le déclencheur, les événements DOF et la durée. Au départ, les
  réglages de l'image sont cochés, le masque de comparaison, le mode forme et les lumières de
  haut-parleur ne le sont pas ; votre choix est conservé pour la fois suivante. Une frame de scène
  ne prend que ce qu'elle peut avoir : outre l'image, l'arrière-plan, son masque, les rotations de
  couleurs et les lumières.
- Quand les nombres diffèrent et que plus d'une frame a été copiée, autant de frames sont collées
  que les deux listes en ont : la fenêtre indique combien de frames copiées sont laissées de côté, ou combien de frames
  sélectionnées restent telles quelles.
- Une frame sélectionnée qui est la frame copiée d'une autre est refusée, puisqu'elle changerait
  avant d'être copiée : sélectionnez d'autres frames.
- Le collage est une seule étape d'annulation pour toutes les frames.

Les frames copiées sont retenues par leur identité dans le projet de cette fenêtre : des frames
déplacées ou ajoutées depuis ne changent pas lesquelles elles sont, celles supprimées sont
laissées de côté. `Coller` les colle jusqu'à ce que des pixels soient copiés à nouveau ; `Édition
-> Coller les frames sur les frames sélectionnées...` les utilise aussi après. Ouvrir un projet
les oublie. Dans une autre fenêtre de l'éditeur, `Coller les frames` les ajoute après la dernière
frame (voir "Paquets") ; elles ne peuvent pas y être collées sur des frames.

## Copier les réglages de frame

`Édition -> Copier les réglages de frame...` applique des réglages de la frame courante aux autres
frames sélectionnées. Chaque réglage choisi remplace celui de la cible, il n'y est pas fusionné :
les zones dynamiques copiées sont ensuite exactement celles de la source, et celles de la cible
ont disparu. Les images (pixels colorisés) ne sont pas copiées ; c'est le rôle de Copier et
Coller.

La boîte de dialogue liste les réglages, chacun avec le nombre de frames sélectionnées qu'il
modifie :

- `Contenu dynamique` : les zones dynamiques, les couleurs de chaque jeu dynamique (avec
  l'information des jeux qui ne colorent que l'image SD) et l'ombre de chaque jeu, sur le plan où
  se trouvent les zones (voir "Masques dynamiques").
- `Arrière-plan` : l'arrière-plan attribué et les masques d'arrière-plan.
- `Sprites et couleurs` : chaque emplacement de sprite avec son sprite, ses limites et son
  décalage (`Sprites et leurs limites`), et les rotations de couleurs (`Rotations de couleurs`),
  chacun choisi séparément. `Copier vers les frames sélectionnées` dans la section
  `Sprites de la frame` ouvre la boîte de dialogue avec seulement les emplacements de sprite
  choisis (voir "Sprites").
- `Comment et quand la frame est jouée` : le masque de comparaison et le mode forme (ils décident
  de la façon dont libserum trouve les frames, ce que la boîte de dialogue signale quand ils sont
  choisis), le déclencheur, les lumières de haut-parleur, les événements DOF et la durée.

Au départ, les réglages de l'image sont choisis et ceux de la façon dont la frame est jouée ne le
sont pas ; les choix sont conservés pour la fois suivante. Les données HD ne passent qu'entre des
frames qui ont toutes deux du HD. Une frame d'une scène ne prend que ce qu'elle peut avoir :
l'arrière-plan, son masque, les rotations de couleurs, les lumières, les événements DOF et la
durée (voir "Scènes et mise à l'échelle") ; la boîte de dialogue et la barre d'état indiquent
combien ont été laissés de côté. La copie est une seule étape d'annulation pour toutes les frames.

