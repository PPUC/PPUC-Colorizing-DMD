# Ajouter des frames à partir d'un dump

`Fichier -> Ajouter des frames depuis un dump...` ajoute à la fin les frames d'un dump que le
projet ouvert n'a pas encore. La boîte de dialogue est celle de "Créer un projet à partir d'un
dump", sans le nom de ROM et avec une option de plus :

- `Ignorer les frames que le projet identifie avec ses masques et modes forme`, activée par
  défaut.
  - Activée : une frame du dump est écartée si le runtime l'identifierait comme une frame du
    projet, c'est-à-dire si une frame du projet a le même hash sous le masque de comparaison et
    le mode forme propres à cette frame. C'est exactement le test de libserum ; vérifié sur
    `smb3` en donnant à libserum les 25127 frames de son dump avec le projet chargé : les 11469
    frames que l'éditeur dit connues sont celles que libserum identifie, les 13658 autres ne le
    sont pas. Vérifié de la même manière sur `hook_501` avec son vrai dump 128x16 : 11661 des
    12838 frames du dump connues et identifiées par libserum, 1177 non, aucun désaccord ; sur
    les 10476 frames différentes, 9491 sont écartées comme connues et 985 sont ajoutées.
  - Désactivée : une frame n'est écartée que si une frame du projet a exactement la même
    originale, quel que soit le masque de cette frame.

Le résumé indique alors `N lues, a doublons, b trop courtes, c avec trop de couleurs, d déjà
dans le projet (x identiques, y identifiées par un masque ou le mode forme), e à ajouter`.

Le dump doit correspondre au projet :

- ses frames doivent avoir la taille des frames originales du projet (un dump 128x16 convient à
  un projet 128x32) ;
- un dump avec des nuances supérieures à 3 ne peut pas être ajouté à un projet à 4 couleurs
  originales. Un dump sans elles est ajouté tel quel à un projet à 16 couleurs ; les nuances 0 à
  3 y sont valides.

Sinon, la boîte de dialogue indique pourquoi et ne propose rien à ajouter. (L'éditeur Win32 ne
vérifie pas et endommage le projet.)

Un dump de luminance peut être lu avec le dump ici aussi (`Dump de luminance`, voir "Créer un
projet à partir d'un dump") : les frames ajoutées reçoivent ses images, les frames du projet ne
sont pas touchées.

Les nouvelles frames sont ajoutées derrière la dernière frame, dans l'ordre du dump, non
colorisées comme les frames d'un nouveau projet ou avec leurs images du dump de luminance. Les
sections et les frames source des sprites restent où elles sont. L'ajout est une seule étape
pour `Annuler`, qui retire exactement les frames ajoutées ; voir "Annuler et rétablir". Les
frames ajoutées sont ensuite sélectionnées.

Le document ne doit pas changer tant que la boîte de dialogue est ouverte, c'est pourquoi elle
est modale ; la lecture est arrêtée à son ouverture.
