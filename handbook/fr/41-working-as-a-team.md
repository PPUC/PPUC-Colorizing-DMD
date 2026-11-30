# Travailler en équipe

Plusieurs auteurs peuvent travailler en même temps sur une colorisation, chacun dans une copie du
projet. Ce que l'un modifie parvient aux autres sous forme de modifications partagées, qu'ils
fusionnent dans leurs copies. Un dépôt GitHub de l'équipe transporte les modifications partagées
et les réservations (qui travaille sur quoi) ; le projet lui-même parvient une seule fois aux
partenaires, par exemple via Google Drive. Les auteurs qui travaillent seuls n'ont besoin de rien
de tout cela.

Tout se trouve dans le menu `Équipe`, et les étapes les plus utilisées se trouvent aussi dans la
section `Équipe` de la barre latérale droite.

## Se connecter

`Équipe -> Se connecter à GitHub...` affiche un code et ouvre la page de GitHub dans le navigateur
(le code est aussi dans le presse-papiers). Saisissez-le là-bas et autorisez l'accès à PPUC
Colorizing DMD. L'éditeur ne voit jamais le mot de passe ; il garde l'accès que GitHub lui donne
jusqu'à `Se déconnecter`. Le menu indique alors `Connecté en tant que <login>`.

Indiquez votre nom dans `Réglages -> Projets -> Votre nom` : un enregistrement l'écrit comme
auteur de ce que vous avez modifié. Dans un projet d'équipe sans nom, c'est votre login GitHub qui
est écrit.

## Démarrer un projet d'équipe

Ouvrez le projet et choisissez `Équipe -> Démarrer un projet d'équipe...` :

- `Organisation` : l'organisation GitHub où va le dépôt (par exemple celle de l'équipe Serum), ou
  vide pour votre propre compte ;
- `Dépôt` : son nom, `<ROM name>-colorization` par défaut. Il contient les réservations et les
  modifications partagées, jamais le projet ;
- `Partenaires` : leurs logins GitHub, séparés par des virgules. Ils sont invités au dépôt.

L'éditeur crée un dépôt privé, invite les partenaires et enregistre le projet comme projet
d'équipe. Donnez ensuite une fois aux partenaires le fichier de projet enregistré (`.cdmd`) : c'est
l'instantané à partir duquel tout le monde commence. Ils l'ouvrent, se connectent, et travaillent
depuis le menu `Équipe` comme vous. Vous êtes le propriétaire du projet.

## La section Équipe

Un projet d'équipe a une section `Équipe` dans la barre latérale droite (elle n'est pas là pour
les autres projets) :

- le dépôt de l'équipe et le compte sous lequel vous êtes connecté, ou `Se connecter à GitHub...` ;
- les modifications partagées des partenaires en attente de fusion, les plus anciennes d'abord,
  chacune avec qui l'a partagée (et sa photo GitHub), quand, et son commentaire ; un double-clic
  les fusionne, comme le fait `Fusionner les modifications (2)...` ci-dessous ;
- quand l'éditeur les a cherchées pour la dernière fois (`Vérifié à 14:05:12`) ;
- `Fusionner les modifications...`, `Partager mes modifications` et `Historique...`, comme dans le
  menu `Équipe`, et `Ajouter un fichier...` pour les modifications partagées qui arrivent sous
  forme de fichier (voir plus bas).

Sous les boutons, `Temps passé` liste le temps que chacun de vous a passé sur le projet, dans la
mesure où les modifications partagées l'ont apporté à votre copie : vos modifications partagées
transportent votre temps, une fusion reprend celui du partenaire. Le temps du projet dans la barre
d'état en est la somme.

Tant que des modifications partagées attendent, l'en-tête de la section affiche une cloche et leur
nombre, même quand la section est fermée ; elle disparaît une fois qu'elles sont fusionnées.

## Partager et fusionner

- `Équipe -> Partager mes modifications` enregistre le projet, demande un court commentaire pour
  les partenaires (ce que vous avez modifié, ce qui reste à faire ; il peut rester vide), puis
  envoie tout ce que vous avez modifié depuis la dernière fusion (frames, masques de comparaison,
  arrière-plans, sprites, palettes, l'ordre des frames, et les réglages : licence, scènes,
  lumières de haut-parleur, lignes d'aide, sections). Les modifications sont comptées par frame
  (et par masque, arrière-plan, sprite, palette), pas par pixel.
- `Équipe -> Fusionner les modifications...` liste d'abord les modifications que les partenaires
  ont partagées, les plus anciennes d'abord, avec qui les a partagées, quand, leur commentaire et
  ce qu'elles modifient (comme les montre `Équipe -> Historique...`, plus bas). Lisez-les, puis
  `Fusionner` les intègre, dans cet ordre ; `Annuler` les laisse en attente. Ce que seul un
  partenaire a modifié est repris ; les nouvelles frames arrivent à leur place, les frames
  supprimées disparaissent. La fusion forme une étape d'annulation par paquet partagé ; elle met
  fin aux historiques d'annulation des frames qu'elle a remplacées.
- Quand vous et un partenaire avez modifié la même frame, la fusion demande laquelle garder : pour
  chaque conflit, votre version, celle du partenaire et celle d'avant les deux modifications côte
  à côte, et `Garder la mienne` ou `Prendre la leur` (pour une frame que l'un de vous a supprimée,
  `Supprimer` ou `Laisser supprimé`). Ce que vous gardez de vos versions parvient au partenaire
  avec vos prochaines modifications partagées. `Toutes les miennes` et `Toutes les leurs`
  choisissent pour chaque ligne.
- Une fois que vous avez tous deux fusionné les modifications de l'autre, les deux copies sont de
  nouveau identiques.

Le projet est enregistré avant le partage et la fusion, et après la fusion : un enregistrement
donne aux frames modifiées leurs nouvelles révisions, grâce auxquelles les copies savent ce qui a
changé.

## L'historique des modifications partagées

`Équipe -> Historique...` (ou `Historique...` dans la section `Équipe`) liste les modifications
partagées dans le projet d'équipe, les plus récentes d'abord, afin que vous puissiez lire plus
tard ce qu'une fusion a intégré. Chacune indique :

- qui l'a partagée et quand ; `en attente de fusion` pour une modification d'un partenaire que vous
  n'avez pas encore fusionnée ;
- le commentaire que son auteur a saisi lors de `Partager mes modifications` (`Aucun commentaire`
  quand il est resté vide) ;
- ce qu'elle a modifié, avec les numéros tels que votre projet les a maintenant : `Frames
  ajoutées : 2360`, `Frames modifiées : 12-15, 40`, `Masques de comparaison modifiés : 36`, de
  même pour les arrière-plans, les sprites et les palettes, combien ont été supprimés, et si
  l'ordre des frames ou les réglages ont changé. Une frame qui n'est plus dans le projet est
  comptée, comme `1 n'est plus dans le projet` ; une frame qu'ajoute une modification en attente
  est comptée comme `pas encore dans le projet`.

Double-cliquez sur une ligne de frames pour les sélectionner dans la liste des frames. La fenêtre
reste ouverte pendant que vous travaillez, et suit les fusions et les nouvelles modifications des
partenaires.

Votre copie garde l'historique dans le fichier de projet : vos propres modifications partagées et
celles que vous avez fusionnées. Une modification en attente montre ce qu'elle modifie une fois
que l'éditeur l'a téléchargée (une modification qui arrive sous forme de fichier, une fois que vous
l'avez ajoutée) ; avant, son commentaire. Les modifications fusionnées avec un éditeur plus ancien,
qui ne gardait pas d'historique, sont reprises du dossier de téléchargement de l'éditeur, dans la
mesure où cet ordinateur les a téléchargées.

## Grandes modifications sous forme de fichier

GitHub n'est pas fait pour les gros fichiers : il n'en accepte aucun de plus de 100 MB, et le
dépôt garde chaque fichier qu'il a jamais contenu. Quand vos modifications partagées dépassent
20 MB (de nouvelles frames issues d'une longue vidéo, par exemple), `Partager mes modifications`
demande comment les envoyer :

- `Enregistrer comme fichier...` les enregistre dans un fichier (`.cdmdchanges`) que vous envoyez
  par un autre moyen, par exemple via Google Drive. GitHub ne reçoit qu'un avis : les partenaires
  voient aussitôt la modification dans leur section `Équipe`, avec sa taille et votre commentaire,
  et `Arrive sous forme de fichier`.
- `Par GitHub` les envoie comme d'habitude (non proposé au-delà de 70 MB).

Un partenaire qui a reçu le fichier l'ajoute avec `Ajouter un fichier...` dans la section
`Équipe`, ou l'y dépose. L'éditeur vérifie qu'il appartient à ce projet d'équipe et n'a pas encore
été fusionné ; la modification se fusionne ensuite comme n'importe quelle autre. Les modifications
partagées se fusionnent dans l'ordre où elles ont été partagées : une fusion s'arrête à une
modification dont le fichier n'a pas encore été ajouté, et le signale.

## Réservations

Votre première modification d'une frame (ou d'un masque, d'un arrière-plan, d'un sprite, d'une
palette) la réserve, enregistrée ou non : les partenaires la voient en lecture seule quelques
secondes plus tard. Une modification d'une frame qu'un partenaire a réservée est annulée
aussitôt ; la barre d'état indique qui y travaille et depuis quand, et la ligne de la frame sous le
canevas indique `réservée`. Dans la liste des frames, une frame sur laquelle travaille un
partenaire (ou qu'il a réservée) affiche la photo GitHub du partenaire dans son coin supérieur
gauche, un cadenas tant que la photo n'est pas chargée. Déplacer ou supprimer des frames réserve
l'ordre des frames, modifier les réglages réserve les réglages. Pendant qu'un partenaire modifie
les réglages, `Fichier -> Paramètres du projet...` le signale quand vous appuyez sur `OK` et ne
change rien ; fusionnez d'abord les modifications du partenaire. Les effets lumineux des
haut-parleurs font partie des réglages : `Nouveau`, `Supprimer` et `Appliquer` d'un effet lumineux
le signalent de la même façon.

Le `.cROMc` exporté d'un projet d'équipe nomme comme auteur celui qui l'a démarré (`Owner`), quel
que soit celui qui l'exporte, et les autres membres comme contributeurs (voir "Licence"), sauf si
l'`Attribution` de la licence nomme l'auteur.

- L'éditeur synchronise les réservations en arrière-plan, toutes les 15 secondes et un instant
  après que vous modifiez quelque chose de nouveau, sans vous faire attendre ; `Équipe ->
  Actualiser les réservations` le fait tout de suite et indique quand elles sont à jour.
- De la même façon, il cherche les modifications partagées des partenaires et les télécharge : la
  barre d'état indique quand il y en a de nouvelles, la cloche sur l'en-tête de la section
  `Équipe` et `Équipe -> Fusionner les modifications (2)...` combien attendent. Les fusionner ne
  demande alors aucune attente du réseau.
- `Équipe -> Réserver les frames sélectionnées` réserve des frames avant que vous les modifiiez
  ("je fais le mode attract ce soir") ; `Libérer mes réservations` les rend.
- Une fois que vous avez fusionné une modification d'un partenaire, sa frame (ou l'ordre des
  frames, les réglages) est libre pour vous, même tant que la réservation du partenaire est encore
  listée : vous avez sa version. Elle est de nouveau verrouillée quand le partenaire la modifie
  encore, enregistrée ou non.
- Une réservation prend fin quand votre modification est parvenue à chaque partenaire : quand ils
  l'ont fusionnée et que vous avez fusionné leurs modifications partagées suivantes. Une
  modification que vous annulez et enregistrez sans changement met aussi fin à sa réservation.
- Attribuer un masque, un arrière-plan ou un sprite qu'un partenaire a réservé est permis : cela
  modifie la frame, pas le masque. Le masque peut encore changer jusqu'à la prochaine fusion.

## Travailler sur deux ordinateurs

Vous pouvez partager un projet avec vous-même, par exemple le travail de la journée sur un
ordinateur de bureau et celui du soir sur un portable. Faites-en un projet d'équipe (`Équipe ->
Démarrer un projet d'équipe...`, les partenaires peuvent rester vides), puis :

1. Sur le premier ordinateur, partagez vos modifications (`Équipe -> Partager mes modifications`),
   enregistrez le projet, et copiez le fichier de projet sur le deuxième ordinateur.
2. Ouvrez-le là, connecté à GitHub avec le même compte. L'éditeur voit que la copie a été
   utilisée en dernier sur un autre ordinateur et demande :
   - `Autre ordinateur...` : c'est un ordinateur de plus sur lequel vous travaillez. Donnez-lui un
     nom court (par exemple `laptop`). La copie devient un membre à part entière de l'équipe,
     affiché comme `kraken (laptop)`, sous votre compte.
   - `Déplacé ici` : vous avez déplacé le projet sur cet ordinateur et n'utilisez plus l'ancienne
     copie ; elle reste le même membre.
   - `Plus tard` : rien n'est partagé, fusionné ni réservé depuis cette copie jusqu'à ce que vous
     la rouvriez et choisissiez.
3. Dès lors, chaque ordinateur partage ce qu'il a modifié, et l'autre le fusionne, comme avec un
   partenaire : fusionnez au début d'une session, partagez à sa fin. Vos frames que l'autre
   ordinateur a modifiées et pas encore partagées sont en lecture seule, comme celles d'un
   partenaire, et indiquent `kraken (laptop) y travaille`.

Les partenaires voient votre deuxième ordinateur comme un membre de plus, et une modification ne
compte comme fusionnée par tous qu'une fois que tous vos ordinateurs l'ont fusionnée aussi. Ne
copiez le fichier de projet qu'une fois par ordinateur ; ensuite les modifications passent par
GitHub. Copiez aussi la clé de signature, voir "Signature".

## Briser le verrou

Quand un partenaire ne peut pas être joint, n'importe qui peut continuer seul avec `Équipe ->
Briser le verrou...` :

- Le propriétaire continue dans le dépôt du projet avec un nouvel instantané. Les réservations des
  partenaires et les modifications partagées pas encore fusionnées ne comptent plus ; redonnez aux
  partenaires le fichier de projet enregistré, et ils repartent de celui-ci.
- Toute autre personne continue dans un fork du dépôt dans son propre compte, comme propriétaire
  du fork. Le dépôt de l'équipe reste tel quel.

Un partenaire dont le verrou a été brisé en est informé ; le partage et la fusion s'arrêtent dans
cette copie. Ce qu'il a modifié entre-temps peut encore parvenir aux autres sous forme de paquet
(voir "Paquets").

## Prérequis

Les fonctions d'équipe nécessitent un compte GitHub et une version de l'éditeur dotée d'une
application GitHub par laquelle se connecter (les versions de PPUC en ont une). La fusion et le
partage nécessitent le réseau ; tout le reste fonctionne sans.
