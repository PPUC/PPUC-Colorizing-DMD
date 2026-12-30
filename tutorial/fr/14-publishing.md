# Publier

## La licence

Avant de partager une colorisation, choisissez ce que les autres peuvent en faire :
`Fichier -> Paramètres du projet...`, `Licence`. Aucune des licences proposées ne permet à
d'autres de modifier votre colorisation ; quiconque veut l'améliorer y travaille avec vous au
sein de la communauté Serum.

- `Tous droits réservés` : les autres peuvent y jouer, mais pas la partager sans votre
  permission.
- `Creative Commons, sans modification` : partagée sans modification, en vous nommant ; usage
  commercial au choix.
- `Licence de colorisation PPUC` : utilisée et partagée sans modification, en vous nommant, avec
  des choix concernant l'usage commercial et les vrais flippers.
- `Personnalisée` : votre propre texte.

`Attribution`, `Lien` et `Contact` indiquent qui est nommé, où la colorisation se trouve et
comment vous joindre. Ils vont dans le fichier publié, lisibles à son début.

## Exporter

`Fichier -> Exporter .cROMc...` écrit `<rom>.cROMc`, le seul fichier dont un joueur a besoin. Il
est produit par le même libserum que celui de l'éditeur, à partir du projet tel qu'il est dans
l'éditeur, enregistré ou non. Les masques, arrière-plans et sprites qu'aucune frame n'utilise
sont laissés de côté.

L'export demande une version et en suggère une selon ce qui est colorisé et ce qui a changé depuis
le dernier export. Il ne suggère jamais 1.0 : saisissez-le vous-même quand vous jugez le travail
terminé.

Les joueurs placent le `.cROMc` dans le dossier de colorisation du jeu. Demandez-leur de retirer
de ce dossier les anciens fichiers d'une colorisation (`.cROM`, `.cRZ`) : libserum ne charge que
le `.cROMc`.

Un `.cROMc` nécessite libserum 3.0 ou plus récent sur la machine.
`Aide -> À propos de PPUC Colorizing DMD` nomme le libserum de l'éditeur.

## Signature

L'éditeur signe le fichier exporté avec votre clé de signature. libserum vérifie la signature
quand il charge le fichier : un fichier signé vous nomme dans son journal, et un fichier que
quelqu'un a modifié après votre signature affiche un avertissement sur l'afficheur. La signature
n'empêche personne de modifier le fichier ; elle indique aux joueurs s'il est toujours le vôtre.
`Réglages -> Signature` contient votre clé et son certificat.

## Travailler avec d'autres

- **Les paquets** (`Fichier -> Exporter les frames sélectionnées en paquet...`,
  `Fichier -> Importer un paquet...`) transportent des frames avec tout ce qu'elles utilisent
  d'un projet à un autre : des frames du mode attract, une police de sprites, des frames de test.
- **Les projets d'équipe** permettent à plusieurs auteurs de travailler en même temps sur une
  colorisation, chacun dans une copie du projet ; un dépôt GitHub de l'équipe transporte les
  modifications partagées. Voir le menu `Équipe`.
- **Les plugins** ajoutent des outils à l'éditeur. Installez-les avec
  `Plugins -> Boutique de plugins...`.

## Pour aller plus loin

Le manuel (`Aide -> Manuel`, `F1`) décrit chaque contrôle et chaque règle, avec une recherche.
La communauté Serum répond à ce que ni l'un ni l'autre ne couvre.

Manuel : "Fichiers de projet" ("Licence"), "Enregistrer" ("Exporter le .cROMc"), "Signature",
"Paquets", "Travailler en équipe", "Plugins".
