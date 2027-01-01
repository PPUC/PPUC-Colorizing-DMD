# Plugins

L'éditeur héberge des plugins comme le fait VPX : chacun est un dossier avec son `plugin.cfg` et
sa bibliothèque dans le dossier des plugins de l'éditeur (voir "Sortie DMD" pour savoir où il se
trouve). Les paquets livrent les plugins DMDUtil et PUP de VPX, les mêmes que ceux qu'utilisent
VPX et PPUC ; PUP apporte ffmpeg, que l'import de clips vidéo de l'éditeur utilise aussi. Outre
ceux-ci, que l'éditeur charge lui-même, un plugin peut travailler avec l'éditeur : lire le projet
ouvert, le modifier, afficher des frames et ajouter des entrées à un menu `Plugins`.

## La boutique de plugins

`Plugins -> Boutique de plugins...` liste les plugins que d'autres auteurs ont mis dans la boutique,
avec leur version, leur auteur, leur licence et leurs sources. `Installer` télécharge le plugin
sélectionné et l'utilise aussitôt ; ni redémarrage ni compte GitHub ne sont nécessaires. La liste
indique `installé` ou `mise à jour disponible` derrière les plugins que vous avez, et
`Mettre à jour` remplace une version plus ancienne par celle de la boutique. Un plugin que vous avez
décoché dans `Réglages -> Plugins` reste désactivé lors de sa mise à jour. Dans de rares cas,
l'éditeur doit être redémarré avant d'utiliser la nouvelle version ; la fenêtre le dit alors.

`Installer` reste désactivé pour un plugin qui demande une version plus récente de l'éditeur, qui
n'existe pas pour votre plateforme ou qui se trouve dans le dossier des plugins du programme ; la
raison est indiquée sous sa description. `Voir les sources` ouvre le dépôt du plugin dans le
navigateur.

Chaque version de la boutique a été approuvée par un groupe de relecture, et la boutique l'a
compilée à partir des sources que le groupe a approuvées. L'éditeur vérifie qu'il a reçu exactement
ce paquet. Ce n'est pas une garantie : un plugin s'exécute dans l'éditeur et peut faire tout ce que
vous pouvez faire sur votre ordinateur.

Pour mettre votre propre plugin dans la boutique, appuyez sur `Publier un plugin...` : le formulaire
de demande de la boutique s'ouvre dans le navigateur et demande le dépôt du plugin, le tag de la
version et la plus ancienne version de l'API de l'éditeur avec laquelle il fonctionne. La page de la
boutique (`https://github.com/PPUC/colorizing-plugins`) explique comment le plugin doit se compiler.
Chaque nouvelle version demande une nouvelle demande et une nouvelle approbation.

## Installer un plugin à la main

Un plugin qui n'est pas dans la boutique peut être installé à la main. Comme ceux de la boutique, il
va dans un dossier propre à vos plugins, pas dans celui du programme :

- Windows : `%APPDATA%\ppuc.org\PPUC Colorizing DMD\plugins`
- macOS : `~/Library/Application Support/ppuc.org/PPUC Colorizing DMD/plugins`
- Linux : `~/.local/share/ppuc.org/PPUC Colorizing DMD/plugins`

`Réglages -> Plugins` l'indique, avec `Ouvrir le dossier`, qui le crée s'il n'existe pas encore.
Décompressez-y le plugin de sorte que son dossier (celui qui contient `plugin.cfg`) se trouve
directement dans `plugins`, puis redémarrez l'éditeur et cochez le plugin dans
`Réglages -> Plugins`. Pour mettre à jour un plugin, remplacez son dossier ; pour le retirer,
supprimez son dossier. Le dossier est conservé lors des mises à jour de l'éditeur, et le dossier
du programme, le paquet d'application sur macOS et l'AppImage sur Linux restent tels quels.
L'éditeur regarde d'abord dans le dossier des plugins du programme : un plugin qui s'y trouve
n'est pas remplacé par un plugin de même identifiant dans votre dossier.

## Utiliser des plugins

- `Réglages -> Plugins` liste les plugins trouvés dans les deux dossiers, avec leur version ;
  l'infobulle donne leur description. Les plugins intégrés, que l'éditeur charge lui-même quand
  il en a besoin, sont listés cochés et marqués `intégré` ; ils ne peuvent pas être décochés :
  DMDUtil pour la sortie DMD, et PUP (le Pin Up Player de VPX) pour le testeur PuP. Tout autre
  plugin coché est chargé immédiatement et à chaque démarrage de l'éditeur ; le décocher le
  décharge. Un plugin qui ne se charge pas est indiqué avec la raison.
- Ce que les plugins ajoutent au menu `Plugins` se trouve sous `Boutique de plugins...`.
- Un plugin qui a des réglages a son propre onglet dans `Réglages`, derrière ceux de l'éditeur,
  tant qu'il est chargé. `OK` conserve ce que vous y réglez, `Annuler` non. Un plugin que vous venez
  de cocher montre son onglet à la prochaine ouverture de `Réglages`. Les plugins plus anciens ont
  à la place une entrée du menu `Plugins` pour leurs réglages.
- Ce qu'un plugin modifie dans le projet est une seule étape de l'historique du projet, sous le
  nom que le plugin lui donne : un seul `Annuler` l'annule entièrement (la barre d'état indique
  `Annulation : <nom>`), quel que soit le nombre de frames modifiées. Elle est annulée dans
  l'ordre avec les ajouts et suppressions de frames, de sprites et d'arrière-plans. Les étapes
  d'annulation faites avant elle sur les frames qu'elle a modifiées ne sont plus disponibles.
- Un plugin qui propose de nouvelles images (un agrandisseur, par exemple) les montre dans une
  fenêtre de revue : la liste de gauche nomme chaque frame, arrière-plan ou sprite avec son plan,
  cochés au départ ; à côté se trouvent l'image actuelle et l'image proposée. Une image que le
  plugin propose en plusieurs parties est une seule entrée et s'applique en entier. `Marquer les
  pixels que la proposition laisse tels quels` teinte les pixels que le plugin n'écrit pas (là où
  une frame montre son arrière-plan, par exemple). `Appliquer` écrit les images cochées en une seule
  étape de l'historique ; une frame, un arrière-plan ou un sprite sans HD la reçoit d'abord, comme
  `Créer HD` la crée. `Abandonner` n'écrit rien. La fenêtre ne bloque pas l'éditeur, on peut donc
  regarder les frames entre-temps ; mais dès que le projet change, la proposition est obsolète et
  ne peut plus être appliquée : redemandez au plugin.
- Un plugin peut afficher un formulaire pour ses propres réglages (une adresse de service, par
  exemple) ; `Enregistrer` les conserve pour le plugin. Un plugin peut aussi demander ce dont il a
  besoin avant de démarrer, dans un formulaire avec son propre bouton (`Démarrer`, par exemple) :
  un fichier se choisit avec `Choisir...` ou se saisit, et une case qui confirme quelque chose
  (que vous pouvez utiliser un fichier, par exemple) est décochée à chaque ouverture du
  formulaire ; le bouton reste désactivé tant qu'elle n'est pas cochée.
- Un plugin peut aussi afficher un formulaire qui reste ouvert à côté de l'éditeur et change à
  mesure que vous le remplissez : choisir une entrée peut activer un autre champ, le masquer ou
  lui donner d'autres choix, et le formulaire peut montrer des images, comme un aperçu de ce que
  le plugin produira à partir de la frame courante. Une courte liste d'entrées peut être affichée
  sous forme de boutons radio plutôt que de liste déroulante, de sorte qu'un clic choisit une
  entrée. Vous pouvez travailler dans l'éditeur pendant qu'il est ouvert, par exemple sélectionner
  d'autres frames. Outre son propre bouton et `Annuler`, un tel formulaire peut avoir d'autres
  boutons, comme `Précédent` pour revenir à l'étape précédente d'un plugin ; comme le bouton propre
  du plugin, ils conservent ce que vous avez saisi pour la prochaine fois, `Annuler` non.
- Ce qu'un plugin journalise se trouve dans `Aide -> Journal des plugins`.
- Les plugins qui ne font pas partie des paquets de l'éditeur viennent de leurs auteurs, y compris
  ceux de la boutique ; ne chargez que ceux en qui vous avez confiance, car ils s'exécutent dans
  l'éditeur.

Pour les auteurs de plugins : l'API de l'éditeur est l'en-tête C
`plugin-api/ColorizingDMDPlugin.h` dans les sources de l'éditeur, par-dessus le `MsgPlugin.h` du
SDK de plugins de VPX. La version 1 lit le projet (résumé, frames, masques de comparaison, zones
dynamiques, sections), la frame courante et les frames sélectionnées, affiche des frames, ajoute
des entrées de menu, affiche des messages et des lignes d'état, et conserve des réglages.
La version 2 ajoute les lots d'édition : entre `BeginEdit` et `EndEdit`, un plugin remplit des
frames avec une couleur ou les couleurs simples de l'original sauf là où il les garde, définit
des zones dynamiques et des arrière-plans, supprime des arrière-plans et efface des rotations de
couleurs ; les modifications s'appliquent immédiatement et sont enregistrées en une seule étape.
La version 3 lit les masques d'arrière-plan, les images d'arrière-plan et de sprite et les formes
de sprite, les sprites qu'une frame recherche, ainsi que l'arrière-plan et le sprite sur lesquels
l'auteur travaille ; écrit des images de frame, d'arrière-plan et de sprite dans des lots
d'édition ; et ouvre la fenêtre de revue et le formulaire de réglages.
La version 4 ajoute `ShowForm`, le formulaire de réglages avec son propre bouton de validation,
et des champs pour un fichier, un paragraphe de texte et une confirmation qui doit être cochée.
La version 5 fournit des frames de ROM à libserum avec tout le projet chargé (`RunOriginals` : ce
que libserum identifie pour chaque frame et ce que l'affichage montre ensuite), et, dans des lots
d'édition, définit le masque de comparaison et le mode de forme d'une frame, ajoute et modifie des
masques de comparaison, et définit les couleurs des jeux dynamiques d'une frame.
La version 6 ajoute une frame dans un lot d'édition (`AddFrame`) : une frame de ROM qui manque au
projet, comme un score avec plus de chiffres, avec les images colorisées et les réglages d'une
frame du même genre, comme `Édition -> Copier les réglages de frame...` les copie, sans son
déclencheur ni ses événements DOF. Elle déplace aussi des frames dans un lot d'édition
(`MoveFrames`, comme la liste des frames les déplace), et `EndEdit` indique au plugin quand
l'éditeur n'a pas enregistré son lot : dans un projet d'équipe, une modification de ce sur quoi
travaille un partenaire est annulée, et la barre d'état indique pourquoi.
La version 7 copie des réglages de frame dans un lot d'édition (`CopyFrameSettings`), les parties
que propose `Édition -> Copier les réglages de frame...`, comme les zones dynamiques, leurs
couleurs et leurs ombres.
La version 8 crée la HD pour des frames et des sprites avec les filtres de Créer HD
(`CreateFrameHd`, `CreateSpriteHd`), supprime des frames (`DeleteFrames`), et nomme, ajoute et
supprime des sections (`SetSection`, `DeleteSection`), le tout dans des lots d'édition.
La version 9 ajoute les formulaires dynamiques (`ShowLiveForm`) : un formulaire qui ne bloque pas
l'éditeur, avec jusqu'à quatre boutons supplémentaires, qui indique au plugin quel champ l'auteur
a modifié (`GetFormValue` lit les valeurs affichées) et que le plugin modifie pendant qu'il est
ouvert (`SetFormField` : activer, masquer, autre valeur, libellé, choix ou aide) ; un nouveau
genre de champ affiche une rangée d'images (RGB565, dessinées 2 à 8 fois leur taille sans
lissage, avec des légendes). `CloseForm` le ferme. Dans les lots d'édition, `CreateScene` ajoute
une scène dont les frames sont créées comme des frames du projet, avec les réglages de la fenêtre
de scène, et `SetFrameScene` définit la scène que démarre une frame. La frame courante
(`GetCurrentFrame`) est la dernière frame cliquée, normalement l'une des frames sélectionnées ;
une frame désélectionnée avec Ctrl+clic (Cmd+clic sur macOS) reste courante, donc un plugin qui
prend deux frames sélectionnées comme "de" et "à" vérifie que la frame courante en fait partie.
La version 10 ajoute un genre de champ pour chaque formulaire : un choix affiché sous forme de
boutons radio, toutes ses entrées à la fois, jusqu'à quatre par ligne (`CDMDPI_FIELD_RADIO`).
La version 11 indique à un plugin la langue et le thème de l'éditeur, pour qu'il puisse afficher
ses propres textes dans la langue des menus et dessiner pour une fenêtre claire ou sombre :
`GetLanguage` donne la langue en vigueur sous la forme `en`, `de` ou `fr` (un changement dans les
réglages s'applique à partir du prochain démarrage), et `IsDarkTheme` indique si le thème sombre
est affiché, `Suivre le système` étant résolu.
La version 12 permet à un plugin d'exécuter certaines fonctions propres de l'éditeur au lieu de
les reconstruire : `RunEditorAction` exécute une entrée du menu `Édition` comme si vous la
choisissiez, sur la frame affichée, les frames sélectionnées et la sélection, avec votre couleur
de dessin et votre jeu dynamique, en une étape d'annulation de l'éditeur ;
`IsEditorActionEnabled` indique si elle peut s'exécuter maintenant. Les entrées sont désignées
par les identifiants sous lesquels les réglages des raccourcis clavier les conservent, listés
dans l'en-tête du plugin. Sont prises en charge `Copier`, les entrées de sélection (tout
sélectionner, rien, inverser, annuler et rétablir la sélection, depuis le masque d'arrière-plan,
miroir), `Noir d'origine en noir`, `Retirer les zones dynamiques`, `Attribuer le jeu dynamique`,
`Rendre le dynamique fixe`, et chaque direction de `Ombre à côté de la sélection` et de
`Agrandir la sélection` ; aucune n'ouvre de fenêtre. Un plugin peut ainsi proposer des boutons
pour elles, par exemple les huit directions d'ombre.
La version 13 ajoute `SetFrameDuration`, une modification d'un lot d'édition : la durée
d'affichage d'une frame, comme la définit la `Durée` de la section `Frame`. Une frame d'une scène
s'affiche alors pendant ce temps quand la scène est jouée (voir "Scènes et mise à l'échelle",
"Durées des frames"), un plugin peut donc donner à une scène les durées d'une animation ;
`CDMDPI_NONE` redonne à une telle frame la durée de la scène.
La version 14 ajoute `CDMDPI_SCENE_START_WITH_NEXT_FRAME` pour `CreateScene` : la scène démarre
avec la frame suivante du jeu (voir "Scènes et mise à l'échelle", le réglage `Démarre`).
La version 15 atteint ce qui restait réservé aux fenêtres de l'éditeur. Elle lit un sprite
(nom, mode forme, HD, frame source, zones de détection, `GetSpriteInfo`) et les emplacements de
sprites d'une frame (`GetFrameSpriteSlots`), les palettes et les 64 `Jeux de couleurs`, les
rotations de couleurs d'une frame, ses trois déclencheurs séparément (PUP, scène, monochrome), ses
événements DOF et ce qu'elle fait des lumières de haut-parleur, ainsi que les `Effets lumineux`
du projet. Dans les lots d'édition, elle capture un sprite depuis une zone ou des pixels
sélectionnés d'une frame, nouveau ou à la place d'un autre (`CaptureSprite`, comme `Capturer` du
canevas), supprime et renomme des sprites, définit leur mode forme et leurs zones de détection,
et définit les emplacements de sprites d'une frame avec leurs limites et décalages comme
`Sprites de la frame` ; définit des couleurs de palette ainsi que les couleurs, le nom et l'état
d'un jeu de couleurs ; définit les rotations de couleurs d'une frame, son déclencheur PUP, son
déclencheur monochrome et ses événements DOF, ce qu'elle fait des lumières de haut-parleur, et
ajoute ou modifie des effets lumineux ; applique `Luminosité...` à l'image d'une frame, sur des
pixels sélectionnés ou sur toute l'image, et `Édition -> Coller les frames sur les frames
sélectionnées...` avec les parties des réglages de frame à reprendre.
La version 16 est destinée à un plugin qui ne travaille que sur des projets publiés sous
PPUC-CL-1.0-PDO et signés : `GetReleaseTerms` indique si vous pouvez signer et si le projet a ces
conditions, et `RequestReleaseTerms` fait que l'éditeur vous les demande et les fixe pour le projet
(voir "Une licence fixée" dans le chapitre "Fichiers de projet"). Un plugin ne peut pas les fixer
sans votre réponse, sauf si le projet les a déjà.
La version 17 donne à un plugin son propre onglet dans les réglages (`SetSettingsTab`), avec les
champs d'`EditSettings` et, nouveauté, des boutons (`CDMDPI_FIELD_BUTTON`). Le plugin d'un bouton
peut lire les valeurs affichées avant qu'elles soient conservées et modifier les champs, par exemple
pour tester une adresse et montrer le résultat.
La version 18 permet aux lots d'édition d'ajouter un arrière-plan, avec une image SD et, au
besoin, une image HD (`AddBackground`, qui donne son numéro pour les modifications suivantes du
lot), et de définir le masque d'arrière-plan d'une frame sur le plan SD ou HD
(`SetBackgroundMask`). Le masque HD demande une frame avec HD.
La version 19 permet aux plugins de lire les tags des frames (`GetFrameTags`) et aux lots d'édition
d'en ajouter à des frames et d'en retirer (`ChangeFrameTags`) ; les autres tags des frames restent
(voir « Liste des frames »).
La version 20 ajoute deux types de champ pour chaque formulaire : plusieurs lignes de texte brut
dans une zone qui défile (`CDMDPI_FIELD_LONG_TEXT`), affichées lettre par lettre et non conservées
comme réglage, et un fichier à écrire (`CDMDPI_FIELD_SAVE_FILE`).
La version 21 permet aux plugins de lire un fichier d'un dépôt GitHub (`ReadGitHubFile`) et d'y
ouvrir une issue (`OpenGitHubIssue`) avec le compte avec lequel vous êtes connecté (menu `Équipe`).
Avant la première demande d'un plugin à un dépôt, l'éditeur vous pose la question : `Autoriser`
vaut dès lors pour ce plugin et ce dépôt, `Ne pas autoriser` jusqu'à ce que le plugin redemande.
Le plugin ne reçoit ni votre mot de passe ni le jeton du compte. Les formulaires dynamiques
acceptent jusqu'à six boutons supplémentaires.
La version 22 permet aux plugins de chercher les erreurs de colorisation dans un dump du jeu
(`CheckDump`), comme le fait `Vérifier le dump` du testeur de frames (voir « Testeur de frames »).
L'éditeur montre l'avancement, et vous pouvez annuler. Le plugin lit ensuite les résultats, ce que
libserum a identifié à chaque frame du dump, les frames de la ROM et les images que la machine
montrait.
Ses fonctions s'exécutent sur le thread principal de l'éditeur ; un thread de plugin passe par
`RunOnMainThread`.
