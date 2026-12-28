# Liste des frames

Les frames défilent en bas de la fenêtre, comme dans l'éditeur Win32, sous la barre latérale
gauche et le canevas (la barre latérale droite occupe toute la hauteur) : une seule rangée, de
gauche à droite, qui défile latéralement. Chaque frame montre sa vignette (colorisée en haut,
originale en bas) et en dessous son numéro (avec le nom d'une section qu'elle démarre) et une
ligne de métadonnées compactes : durée, `HD`, `Dyn`, `Fond n`, sprites, `inactive` et
autres. La liste des sections et le filtre de frames se trouvent à l'extrémité gauche de la
bande ; les masques de comparaison, les arrière-plans et les sprites sont dans les sections à
gauche de la fenêtre (voir "Sections").

La molette de la souris déplace la bande d'une frame entière par cran, de sorte que la première
frame affichée l'est toujours en entier, à la place de la frame 0 : tourner la molette sur une
animation la montre frame par frame au même endroit. Les petits pas d'un trackpad s'additionnent
jusqu'à une frame. Quelle que soit l'autre façon dont la bande défile (les touches fléchées, la
barre de défilement), elle s'arrête aussi sur une frame entière ; une barre de défilement que
l'on fait glisser se déplace en continu et se cale sur la frame la plus proche quand on la
relâche. Ce n'est qu'à la toute fin de la bande que la première frame peut être coupée.

Dans la suite de ce manuel, "la liste des frames" désigne cette bande.

## Sections et déclencheurs

À l'extrémité gauche de la bande des frames :

- La liste des sections affiche la section de la frame courante : celle dont la première frame
  est la plus récente à cette frame ou avant elle (`- Aucune -` avant la première section).
  Choisir une section va à sa première frame. La rangée d'une frame qui démarre une section en
  affiche le nom, par exemple `3 [Game]`.
- `Nom` démarre une section à la frame courante ; sur une frame qui en démarre déjà une, le
  bouton devient `Renommer` et la renomme. Un nom a de 1 à 31 caractères, n'est pas `- Aucune -`
  et n'est pas le nom d'une autre section ; sinon rien ne change et la barre d'état dit pourquoi.
  Un projet contient au plus 512 sections.
- `Supprimer` supprime la section de la frame courante, après une question. Ses frames restent
  et appartiennent alors à la section qui la précède.
- `Ordre` ouvre la liste dans son propre ordre, qui n'est pas forcément celui des premières
  frames (comme dans CDMD) : `Monter` et `Descendre` déplacent la section sélectionnée, `A-Z`
  trie par nom. Chaque étape est appliquée immédiatement.
- Chaque modification des sections est une étape d'annulation à part entière
  (`Annuler : modification des sections`), accessible depuis toutes les vues. Supprimer des
  frames déplace les premières frames (voir "Supprimer des frames") et abandonne les étapes
  d'annulation de sections faites auparavant.
- La liste des sections se déroule aussi large que son nom le plus long.
- La liste des déclencheurs de CDMD (chaque frame avec un déclencheur, une entrée chacune) n'existe
  pas : le filtre de frames `Avec déclencheurs` liste ces frames, et
  `Utilisant l'élément sélectionné` avec une scène sélectionnée les frames qui démarrent cette
  scène.

Les sections sont des données de l'éditeur dans le fichier de projet ; le runtime ne les utilise
pas.

Les vignettes sont dessinées quand leurs frames apparaissent dans la bande, pas à l'ouverture du
projet : une frame vers laquelle on n'a jamais fait défiler montre une case sombre vide de la
taille de la vignette, remplacée par l'image dès que la frame est visible (deux frames à gauche et
à droite de la partie visible sont aussi préparées). Les frames occupent la même place avec et
sans image, si bien que le défilement, la sélection, le filtrage et la navigation au clavier n'en
dépendent pas. Une vignette dessinée est conservée et redessinée quand
sa frame change ; il n'y a rien à faire pour la rafraîchir. L'ouverture d'un grand projet n'attend
donc plus une vignette par frame.

Les éléments de frame affichent le numéro de frame du projet, sa durée et des indicateurs
compacts tels que `HD`, `Dyn`, l'arrière-plan attribué (`Fond`) et le nombre de sprites attribués
quand il y en a.
`Dyn` signifie que la frame a une zone dynamique que le runtime rend : au moins un pixel de son
masque dynamique sur le plan dont libserum prend les zones dynamiques (le plan 128x32 d'un projet
ordinaire, le plan 256x64 ou 192x64 des autres dispositions). Chaque frame d'un projet chargé
porte des données dynamiques, le plus souvent entièrement "non dynamique", si bien que
l'indicateur ne dit pas simplement que les données existent. Il suit les modifications du masque
dynamique, leur annulation et leur rétablissement, tout comme la vignette de la frame.
Sélectionner une frame met à jour le canevas central et la ligne d'état de la frame. Avec
plusieurs frames sélectionnées, la ligne indique combien et leur durée totale
(`| 15 sélectionnée(s), 1875 ms`), la durée d'une scène faite de ces frames. La ligne se termine
par le nombre de frames identiques à la frame courante (`| N identique(s)`, voir "Frames
identiques et pixels communs").
Chaque fois que l'éditeur choisit lui-même la frame courante (après la suppression ou l'ajout de
frames, après l'annulation et le rétablissement d'une telle étape, après un changement de filtre,
pendant la lecture, `Go to frame`), cette frame devient la seule sélectionnée ; une sélection
multiple antérieure ne subsiste pas.

Une frame avec une référence que le runtime ne peut pas suivre porte la ligne `pb. de réf.`, et
son info-bulle ainsi que celle de la ligne d'état de la frame disent laquelle : un ID de masque de
comparaison, d'arrière-plan ou de sprite qui ne désigne aucun enregistrement, ou un emplacement de
sprite vide suivi d'emplacements utilisés (voir "Sprites"). Seuls les projets chargés peuvent en
avoir, puisque l'éditeur Win32 écrit ce qu'il contient ; l'éditeur les charge et les enregistre
sans les modifier et n'en crée jamais de nouvelles. Aucun des cinq projets de test 3.17.3 n'en a.

Une frame que le runtime saute porte la ligne `inactive`, et son info-bulle ainsi que celle de la
ligne d'état de la frame indiquent
`inactive : moins de 15 ms et non colorisée — le runtime l'ignore`.
Ce sont les frames qu'un enregistrement marque comme inactives (moins de 15 ms, chaque pixel encore
dans la couleur brute de l'original, aucune zone dynamique ; la règle du sérialiseur, qui est
celle de l'éditeur Win32) et qui n'ont pas non plus d'arrière-plan attribué : libserum identifie
une telle frame et ne rend rien pour elle, si bien qu'une machine garde l'image qu'elle affiche.
Une frame inactive avec un arrière-plan est rendue par libserum et n'est pas marquée. Le marqueur
suit les modifications : peindre la frame, lui donner une zone dynamique ou un arrière-plan, ou une
durée de 15 ms ou plus le supprime.

`Left` et `Right` vont à la frame précédente et à la frame suivante de la bande (avec `Shift`
pour étendre la sélection), y compris quand le canevas a le focus après un clic sur un pixel ; en
mode collage, les flèches déplacent plutôt le collage. Tant que la section
`Masque de comparaison` est affichée, les frames identiques à la frame courante sont entourées en
vert, et `Ctrl/Cmd+Left` et `Ctrl/Cmd+Right` font défiler jusqu'à elles sans changer la frame
courante (voir "Frames identiques et pixels communs"). Un projet nouveau ou ouvert démarre avec
`Toutes les frames`.

Le filtre de la bande des frames peut afficher toutes les frames, seulement les frames avec des
données HD (`Frames HD`), les frames avec un arrière-plan attribué, les frames avec une zone
dynamique (les frames marquées `Dyn`), les frames avec des attributions de sprites, les frames
qui règlent des lumières de haut-parleur (`Avec lumières de haut-parleur`), les frames avec une
rotation de couleurs (`Avec rotation` : un emplacement de rotation de longueur supérieure à 0
sur un plan que la frame possède), les frames avec un déclencheur (`Avec déclencheurs` : un
déclencheur PUP, une scène ou le repli monochrome), les frames avec un signet (`Avec un signet`),
les frames encore dans les couleurs originales (`Non colorisées` : rien de peint sur le plan de la
frame originale et pas de zone dynamique sur ce plan, comme un enregistrement juge si une frame est
colorisée), les frames marquées `inactive` (`Inactives`), dans un
projet avec des scènes les frames de toutes les scènes (`Frames de scène` ; voir "Scènes et
mise à l'échelle"), ou
`Utilisant l'élément sélectionné` : les frames qui utilisent ce qui est sélectionné dans la
section utilisée en dernier à gauche (ouverte, ou dans laquelle on a cliqué) : le masque de
comparaison (`Masques de comparaison`), l'arrière-plan attribué (`Arrière-plans`), le sprite dans
l'un de leurs emplacements de sprite (`Sprites`), les frames du jeu dont le déclencheur démarre la
scène sélectionnée, y compris comme scène d'arrière-plan (`Scènes` ; pas les frames propres de la
scène), ou les frames qui démarrent l'effet lumineux sélectionné sur un canal (`Effets lumineux`) ;
avant qu'aucune n'ait été utilisée, la première ouverte. Il suit les deux : en choisir un autre,
ou utiliser une autre section, affiche ses frames.

`Inverser le filtre`, sous le filtre, retourne le filtre choisi : la bande liste les frames qu'il
laisse de côté. `Frames HD` inversé liste les frames sans HD, `Frames de scène` les frames du jeu
seules, un tag les frames sans ce tag. L'option reste active quand un autre filtre est choisi et se
désactive avec `Toutes les frames`, où il n'y a rien à inverser, comme pour les frames d'une seule
scène (ci-dessous). Les `<` et `>` de la barre d'outils la conservent aussi. La ligne en dessous
compte les frames que la bande liste actuellement, sur toutes les frames du projet :
`Frames listées : 12 sur 679`.

Un double clic sur une scène liste les frames propres de la scène : le filtre reçoit pour elle
l'entrée `Frames de la scène ...`. Tant qu'elles sont listées, `Quitter la scène` sous le filtre
revient aux frames et à la frame affichées auparavant (voir "Scènes et mise à l'échelle"). À la
fin de la liste viennent les tags du projet, une
entrée chacun (`Tag : Multiball`) : les frames portant ce tag.

Tant qu'une frame a des lumières de haut-parleur définies par l'éclairage d'ambiance, le filtre
propose aussi `Éclairage d'ambiance` (ces frames) et `Éclairage d'ambiance obsolète` (celles dont
les couleurs ont changé depuis). Les frames qui n'agissent pas sur les lumières de haut-parleur,
comme celles d'un dump importé plus tard, sont `Avec lumières de haut-parleur` inversé ; voir
"Lumières de haut-parleur".

### Signets

Un signet marque une frame à laquelle revenir, sans nom et sans rien changer à la frame.
`Affichage -> Signets` contient les trois actions : `Basculer le signet` (`Ctrl/Cmd+Shift+B`)
pose ou retire le signet de la frame courante, `Signet suivant` (`Alt+B`) et `Signet précédent`
(`Alt+Shift+B`) vont à la frame suivante ou précédente qui en a un et recommencent à l'autre
extrémité. Ils sautent les frames que le filtre masque. Le numéro de la frame dans la bande
l'indique par une étoile, comme `★ 123`, et le filtre `Avec un signet` liste ces frames seules.

Un signet reste sur sa frame quand d'autres sont supprimées ou déplacées ; supprimer la frame
emporte le signet, et l'annulation rétablit les deux. Les signets sont enregistrés dans le fichier
de projet : en poser un est donc une modification à enregistrer, mais pas une étape d'annulation.
Dans un projet d'équipe, ils restent les vôtres : `Partager mes modifications` et
`Fusionner les modifications...` ne les transmettent pas. Seule une copie du fichier de projet
entier les emporte.

### Tags

Les tags regroupent les frames selon ce qu'elles montrent, comme `Menu des réglages`,
`Multiball` ou `Wizard Mode`, pour lister un groupe dans la bande avec le filtre. Une frame peut
avoir plusieurs tags, elle peut donc faire partie de plusieurs groupes. Le champ `Tags` de la
section `Frame` de l'Inspecteur affiche les tags de la frame courante, séparés par des virgules,
et propose les tags du projet pendant la saisie. Modifier le champ modifie toutes les frames
sélectionnées : un tag ajouté là est ajouté à chacune, un tag retiré là est retiré de chacune, et
leurs autres tags restent. La modification de chaque frame est une étape de l'historique de ses
réglages (`Annuler`). Les tags s'affichent sous les vignettes sous la forme `#Multiball` et sont
enregistrés dans le fichier de projet ; libserum ne les voit pas. Un tag qu'aucune frame ne porte
plus quitte le filtre ; un filtre sur ce tag revient à toutes les frames. Les `<` et `>` de la
barre d'outils conservent le tag d'un filtre par tag.
L'édition vise toujours le vrai numéro de frame du projet affiché dans l'étiquette de l'élément,
pas le numéro de rangée visible.

Dans un projet avec des frames originales en 256x64 ou 192x64, les éléments n'ont pas
d'indicateur `HD`, les vignettes n'ont pas de badge bleu `HD` et le filtre n'a pas d'entrée
`Frames HD`, et la ligne d'état du projet au-dessus de la liste omet le nombre de frames HD
(`<rom> : 5 frames, 2 arrière-plans, 3 sprites`). La ligne d'état de la frame désigne le plan par
sa taille : `Frame <n> | 256x64 | <duration> ms`.
Dans un projet avec des frames originales en 256x64, le filtre a à la place l'entrée
`Pas de rendu`, et les frames pour lesquelles le runtime n'affiche rien sont marquées dans la
liste ; voir "Projets avec des frames originales en 256x64".

La liste des frames prend en charge la sélection multiple native (`Ctrl/Cmd`+clic ajoute ou
retire une frame, `Shift`+clic une plage). Comme dans l'éditeur Win32, un simple clic sur une
frame d'une sélection de plusieurs frames conserve la sélection et fait seulement de cette frame
la frame courante, si bien que le canevas peut montrer chacune d'elles tour à tour (la sélection
du canevas reste, voir "Sélection") ; un simple clic sur une frame hors de la sélection
sélectionne cette frame seule (et abandonne la sélection du canevas). Un double clic sur une
frame sélectionne aussi cette frame seule, y compris à l'intérieur d'une sélection de plusieurs
frames (comme dans l'éditeur Win32), et revient à l'édition de la frame depuis l'éditeur de
sprites ou un arrière-plan. `Esc` réduit une sélection de plusieurs frames à la frame affichée,
dans la bande et sur le canevas (où elle annule d'abord un collage ou un clic en attente) ;
`Ctrl/Cmd`+clic retire une seule frame de la sélection, et `Left` ou `Right` sélectionne la
frame suivante seule. Le dessin sur la frame, le dessin du masque de comparaison, le dessin du
masque dynamique, le dessin du masque d'arrière-plan et tous les réglages de frame (ID du masque
de comparaison, mode forme, ID de l'arrière-plan, déclencheur, durée) s'appliquent à toutes les
frames sélectionnées là où l'opération est valide. Les modifications de masque de comparaison
sont regroupées par ID de masque attribué, de sorte qu'un masque partagé n'est modifié qu'une
fois même si plusieurs frames sélectionnées l'utilisent. Chaque frame garde sa part dans son
propre historique, par résolution ou par masque partagé, et l'ensemble de la modification est
une seule étape pour Annuler et Rétablir (voir "Annuler et rétablir").

Quand une modification ne peut pas s'appliquer à certaines des frames sélectionnées, ces frames
sont ignorées et les autres sont modifiées. La barre d'état indique alors les deux nombres, par
exemple
`Arrière-plan 1 attribué sur 3 frame(s), 1 ignorée(s) (pas de données d'arrière-plan)`. Les
frames qui ont déjà la valeur demandée ne sont ni modifiées ni comptées.

Les frames sélectionnées sont supprimées avec `Édition -> Supprimer des frames...`, avec
`Supprimer des frames...` dans le menu contextuel de la liste des frames, ou avec la touche
`Delete` ou `Backspace` quand la liste des frames a le focus.
`Supprimer les frames plus brèves que...` (menu Édition et menu contextuel) supprime celles des
frames sélectionnées qui sont plus courtes qu'une durée. Voir "Ajouter et supprimer des
enregistrements".

Les frames sélectionnées peuvent aussi être déplacées. Un contour orange en pointillés dans la
bande montre les frames marquées avec `Marquer les frames à déplacer`, que le menu contextuel
d'une autre frame déplace ensuite avant ou après elle ; voir "Déplacer des frames" dans "Ajouter
et supprimer des enregistrements".
