# Fichiers de projet

Un projet est un seul fichier, son fichier de projet : `<name>.cdmd`. Chaque enregistrement
l'écrit, et il contient tout le projet : les frames originales et colorisées, les masques de
comparaison, les arrière-plans, les sprites et les palettes, les scènes, les lumières de
haut-parleur, la licence et les données de l'éditeur (sections, tags, lignes d'aide, jeux de
couleurs, zones d'image enregistrées).

À l'intérieur, c'est une archive zip avec une partie par frame, masque de comparaison,
arrière-plan et sprite. Chacun d'eux a son propre ID, qu'il garde toute sa vie, même quand
d'autres frames sont supprimées ou déplacées, ainsi que le nom de qui l'a modifié en dernier
(`Réglages -> Projets -> Votre nom`) et quand. Un enregistrement ne le note que pour ce qui a
changé depuis le dernier enregistrement. C'est sur cela que reposeront le travail en commun sur
une colorisation et la reprise de frames d'une colorisation dans une autre.

Autres fichiers :

- `.cROMc` est ce qu'une machine charge. `Fichier -> Exporter .cROMc...` l'écrit (voir
  "Enregistrer").
- `.cROM`, `.cRZ` (une archive zip contenant le `.cROM`), `.cRP` et `.cRPX` sont les fichiers
  des éditeurs précédents : l'éditeur Win32 (CDMD 3.17.3) et les versions de cet éditeur
  antérieures au fichier de projet. Ils sont ouverts et convertis (voir "Ouvrir des projets"),
  jamais écrasés ; l'éditeur n'en écrit aucun.
- `.cdmdpkg` est un paquet : des frames d'un projet avec ce qu'elles utilisent, pour un autre
  projet (voir "Paquets").
- Un dump de frames (`.txt`) est ce dont part un projet et ce à partir de quoi des frames sont
  ajoutées : les frames qu'une ROM a affichées, sous forme de texte. Il est seulement lu, voir
  "Créer un projet à partir d'un dump".

L'ouverture est vérifiée avec des projets de révision d'en-tête cROM 19, 20 et 21.

## libserum 3.0

Les projets sont faits pour libserum 3.0 et ultérieur : ce qu'un projet peut contenir est ce
que cette libserum lit.

| | |
| --- | --- |
| Sprites par frame | 128 |
| Sprites dans le projet | 65535 |
| Arrière-plans dans le projet | 65535 |
| `.cROM` (dans le `.cROMc` et le runtime) | révision d'en-tête 21, version de format 1 |

La version de format 1 ajoute à l'en-tête la version de format et le nombre d'emplacements de
sprite par frame, et stocke les ID de sprite sur 16 bits ; un `.cROM` d'une version de format
plus récente que celles que connaît cet éditeur est refusé. Un projet de l'éditeur Win32 ou de
libserum 2.8 (32 emplacements de sprite par frame) est ouvert comme un tel projet : chaque frame
reçoit 128 emplacements, les nouveaux vides et cherchant dans toute la frame. Rien n'en est
perdu. Les machines ont besoin de libserum 3.0 ou ultérieur pour le jouer.

Les sprites fonctionnent exactement comme avant ; il peut seulement y en avoir davantage.
Restez à 32 sprites par frame au plus : cela reste la recommandation, et chaque sprite de plus
coûte du temps à libserum sur chaque frame. Aller au-delà est une décision pour une seule frame
qui ne peut pas se faire autrement, jamais une bonne pratique. Voir "Sprites" pour les
avertissements que donne l'éditeur.

Un fichier de projet stocke deux plans de données colorisées, un plan "original" et un plan
"extra". Les tailles qu'ils ont, et lequel des deux a la taille de la frame propre à la ROM,
dépendent du projet. L'éditeur ouvre trois dispositions et refuse toute autre combinaison de
tailles avec un message qui nomme les tailles trouvées :

| Frame de la ROM | Plan original | Plan extra | Affiché et édité |
| --- | --- | --- | --- |
| 128x32 (projet ordinaire) | 128x32, le SD de l'éditeur | 256x64, le HD de l'éditeur | les deux |
| 256x64 (indicateur de révision 20 "256x64 original") | 128x32, conservé tel quel | 256x64 | le plan 256x64 seulement |
| 192x64 | 192x64 | 96x32, abandonné | le plan 192x64 seulement |

Un plan plus petit que la frame de la ROM n'est jamais affiché ni édité. Les données 128x32
d'un projet 256x64 sont chargées et réécrites telles quelles. Les données 96x32 d'un projet
192x64 sont abandonnées à l'ouverture du projet et écrites comme "pas de données extra" à
l'enregistrement. Voir "Projets avec des frames originales en 256x64" et "Projets avec des
frames originales en 192x64".

"SD" et "HD" sont des noms que l'éditeur n'utilise que dans les projets ordinaires, où HD est une
résolution extra, mise à l'échelle, à côté de SD. Un projet de l'une des deux autres dispositions
a un seul plan, et l'éditeur n'affiche pour lui aucun libellé, badge, compteur, filtre ou bouton
SD ou HD ; là où le plan a besoin d'un nom, il est désigné par sa taille, `256x64` ou `192x64`.
Partout ailleurs, ce manuel décrit des projets ordinaires, où SD signifie 128x32 et HD 256x64.

Le modèle de projet en mémoire contient actuellement des données structurées de masques de
comparaison issues du `.cROM` :

- Le mode forme de comparaison par frame.
- L'ID du masque de comparaison par frame.
- Les bitmaps des masques de comparaison, à la taille des frames originales (128x32, 256x64 ou
  192x64, voir le tableau ci-dessus).

Il contient aussi des données structurées de masques dynamiques issues du `.cROM` :

- Les bitmaps des masques dynamiques SD et HD par frame.
- Les jeux de couleurs dynamiques SD et HD par frame.
- Les emplacements de rotation de couleurs SD et HD par frame.

Il contient aussi des données structurées d'arrière-plans issues du `.cROM` :

- Les images d'arrière-plan SD et HD partagées.
- Les attributions d'arrière-plan par frame.
- Les masques d'arrière-plan SD et HD par frame.

## Nom de ROM

`Fichier -> Paramètres du projet...` contient le `Nom de ROM` de la colorisation, tel qu'il a été
donné à la création du projet ou lu dans les fichiers d'un éditeur antérieur. Il est écrit dans le
`.cROMc` exporté ; libserum l'indique au programme qui joue la colorisation, un PPUC/DMD par
exemple. C'est aussi le nom que l'export du `.cROMc` propose pour le fichier.

- Il compte de 1 à 63 caractères, sans accents, et aucun de `/ \ : * ? " < > |` ; tant qu'il n'est
  pas utilisable, la ligne en dessous dit pourquoi et `OK` est désactivé.
- `OK` le modifie en une étape d'annulation à part. Le fichier ou dossier du projet garde son nom,
  et un `.cROMc` déjà exporté garde l'ancien nom de ROM : exportez-le de nouveau.
- libserum cherche une colorisation par le nom de son dossier et de son fichier. Pour une autre
  version de ROM, ils doivent eux aussi porter le nom de cette ROM :
  `<nom de ROM>/<nom de ROM>.cROMc`.

## Licence

`Fichier -> Paramètres du projet...` comporte une `Licence` pour la colorisation : ce que
d'autres peuvent en faire. Un projet commence sans licence (`Non choisie`). Aucune des licences
que propose l'éditeur ne permet à d'autres de modifier la colorisation : qui veut la modifier ou
la corriger est invité à y travailler avec vous dans la communauté Serum.

| Licence | Les autres peuvent |
| --- | --- |
| Tous droits réservés | la jouer, mais pas la partager sans votre permission |
| Creative Commons, sans modification | la partager inchangée, en vous nommant : CC BY-NC-ND 4.0, ou CC BY-ND 4.0 avec `Autoriser l’utilisation commerciale` |
| Licence de colorisation PPUC | l'utiliser et la partager inchangée, en vous nommant ; sur de vrais flippers comme l'indique le choix ci-dessous |
| Personnalisée | ce que dit votre propre texte, écrit dans le champ qui apparaît |

Les choix sous le champ :

- `Autoriser l’utilisation commerciale` (Creative Commons) : CC BY-ND 4.0 au lieu de
  CC BY-NC-ND 4.0.
- `Utilisation commerciale avec un PPUC/DMD` (CC BY-NC-ND) : utilisation commerciale sur un
  vrai flipper uniquement avec un PPUC/DMD, l'un des appareils listés sur
  [ppuc.org](https://ppuc.org) ou [ppucdmd.org](https://ppucdmd.org) ; pas avec un appareil qui
  n'y est pas listé, par exemple PIN2DMD ou PIN2DMD MMI. C'est une permission supplémentaire
  ("CC+") : une licence Creative Commons ne peut elle-même rien interdire de plus.
- `Vrais flippers : PPUC/DMD uniquement` (licence PPUC) : sur un vrai flipper, la colorisation
  ne peut être utilisée qu'avec un PPUC/DMD. Le flipper virtuel n'est pas concerné. C'est pour
  cela que la licence PPUC existe : Creative Commons ne peut pas le dire. La licence PPUC ne
  parle pas d'usage commercial. Avec ce choix, la licence est "PPUC Colorization License 1.0,
  PPUC/DMD only", sans lui "PPUC Colorization License 1.0" ; le chapitre
  [Licence de colorisation PPUC](44-ppuc-colorization-license.md) en donne le texte complet. Un
  projet dont la licence PPUC avait `Utilisation commerciale avec un PPUC/DMD` montre ce choix à
  la place.

Le texte sous les choix indique ce que la licence permet, et ce qu'est un PPUC/DMD.

Un projet avec l'une des anciennes licences Creative Commons qui permettent les modifications
(CC0, BY, BY-SA, BY-NC, BY-NC-SA) la garde et l'affiche comme n'étant plus proposée jusqu'à ce
qu'une autre soit choisie.

Les licences Creative Commons donnent un lien vers leur texte complet (le "deed") sous le champ.
`Attribution` indique qui doit être nommé, par exemple les auteurs ; `Lien` où la colorisation
ou sa licence peut être trouvée ; `Contact` comment vous joindre, par exemple une adresse e-mail
ou un nom Discord. Changer la licence est une seule étape d'annulation, avec les autres
paramètres du projet.

La licence est stockée dans le fichier de projet, et le `.cROMc` exporté la porte lisible à son
début, en texte brut : la ROM, la version de l'export (voir "Enregistrer"), l'auteur (`Attribution` ; dans un projet d'équipe sinon le
propriétaire, quel que soit celui qui exporte ; sinon `Votre nom` de `Réglages -> Projets`, ou
sinon le compte GitHub de votre certificat de signature ; "non nommé" sans aucun d'eux), le
contact, les contributeurs (les autres membres d'un projet d'équipe, ou toute autre personne qui
a modifié des frames, des masques, des arrière-plans, des sprites ou des palettes d'un projet
individuel, par exemple au moyen d'un paquet), la licence avec son adresse et ses termes, et les
termes que toute
colorisation a : le fichier ne doit pas être modifié, une signature ne doit pas être retirée, et
les modifications se font avec l'auteur dans la communauté Serum. libserum écrit le texte dans
son journal quand il charge le fichier. Quiconque ouvre le fichier le voit en premier, les outils
et les outils d'IA aussi. `Fichier -> Afficher l’en-tête du .cROMc...` affiche le texte tel que
le prochain export l'écrira, avec `Copier` ; sa version est celle du dernier export, car la
prochaine est demandée au moment de l'export.

### Une licence fixée

Certains plugins ne travaillent que sur des projets publiés sous la licence de colorisation PPUC,
PPUC/DMD uniquement (PPUC-CL-1.0-PDO), et signés. Avant qu'un tel plugin modifie un projet,
l'éditeur vous demande une seule fois : `Accepter` donne cette licence au projet et active `Signer
le .cROMc exporté`, les deux définitivement ; `Ne pas modifier` laisse le projet tel quel, et le
plugin ne le modifie pas. Pour un projet qui a déjà les deux, rien n'est demandé ; la barre d'état
indique qu'ils sont maintenant fixés. Si vous avez refusé et changez d'avis, choisissez donc cette
licence avec `Vrais flippers : PPUC/DMD uniquement` et `Signer le .cROMc exporté` dans les
paramètres du projet ; la prochaine modification du plugin les fixe alors.

- La licence, `Vrais flippers : PPUC/DMD uniquement` et `Signer le .cROMc exporté` sont alors
  verrouillés dans les paramètres du projet, qui disent pourquoi. `Annuler` ne les rétablit pas.
- L'auteur, le contact et le lien restent modifiables.
- L'export a besoin de votre clé de signature (voir [Signature](43-signing.md)).
- Dans un projet d'équipe, cela vaut pour tous dès la fusion suivante. N'acceptez que si tous
  ceux qui ont travaillé à la colorisation sont d'accord.
- Les copies déjà publiées gardent la licence qu'elles avaient.

## Les fichiers des éditeurs précédents

L'éditeur lit les projets de l'éditeur Win32 (`.cROM` ou `.cRZ` avec `.cRP`) et de ses propres
versions antérieures au fichier de projet (`.cRZ` avec `.cRPX`), avec tout ce qu'ils
contiennent : le `.cRPX` contient ce que contient un `.cRP`, derrière un en-tête que l'éditeur
Win32 ne connaît pas (`CDMDcRPX`, une version de format, la taille de cette partie), et après
lui, en parties balisées, le nom du pack PuP, les lignes d'aide (voir "Lignes d'aide"), les
scènes et les réglages de mise à l'échelle (voir "Scènes et mise à l'échelle"), les zones
enregistrées de la fenêtre Images, les tags des frames (voir "Liste des frames"), les lumières de
haut-parleur (voir "Lumières de haut-parleur"), la cible libserum des versions antérieures
(ignorée), la licence (voir "Licence") et les noms et données source des sprites au-delà des 255
pour lesquels un `.cRP` a de la place. Une partie que cet éditeur ne connaît pas est ignorée ; un
`.cRPX` d'une version de format plus récente que celles que connaît cet éditeur est refusé.

L'ouverture convertit le projet ; ses fichiers restent tels quels, et l'éditeur Win32 peut
toujours les ouvrir. Ce que le fichier de projet n'en garde pas : les octets que l'éditeur Win32
laissait dans ses tables sans signification (après la fin d'un nom, les entrées derrière la
dernière section ou le dernier sprite).
