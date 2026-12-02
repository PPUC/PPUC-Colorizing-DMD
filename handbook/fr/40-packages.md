# Paquets

Un paquet transporte des frames d'une colorisation vers une autre : des frames du mode attract
qu'un fabricant ou une époque partage, une police sous forme de sprites, des frames de test. C'est
un fichier à part, `<name>.cdmdpkg`, construit comme un fichier de projet (voir "Fichiers de
projet").

## Exporter des frames

Sélectionnez les frames dans la liste des frames, puis `Fichier -> Exporter les frames
sélectionnées en paquet...`. Le paquet contient les frames dans leur ordre, et tout ce qu'elles
utilisent :

- les masques de comparaison (avec leurs noms), les arrière-plans et les sprites (avec leurs noms)
  qui leur sont attribués ;
- les effets lumineux qu'elles démarrent (voir "Lumières de haut-parleur"), pas ceux par défaut du
  projet ;
- la licence du projet (voir "Licence"), et pour chaque frame qui l'a modifiée en dernier et quand.

Il ne contient pas les scènes, les sections, les palettes ni les autres données de l'éditeur. Une
frame d'une scène y figure comme une frame ordinaire. L'export ne modifie pas le projet.

## Importer un paquet

`Fichier -> Importer un paquet...` ajoute les frames d'un paquet au projet ouvert. Le paquet doit
avoir des frames de la taille du projet (128x32, 192x64 ou 256x64) avec autant de nuances ; sinon
l'import est refusé, avec la raison.

Avant tout changement, l'éditeur indique combien de frames contient le paquet, combien d'entre
elles le projet possède déjà, la licence du paquet et qui a fait ses frames. Une frame que le
projet possède déjà est une frame avec le même ID (elle vient de ce projet, ou a été importée
auparavant), ou une frame que libserum identifie par la même frame ROM : la même originale sous un
masque de comparaison aux mêmes pixels (ou sans masque), dans le même mode forme. Pour ces frames :

- `Les mettre à jour` : la frame du paquet remplace la frame du projet, qui garde sa place dans la
  liste des frames et son ID. Ses images, masques, réglages et attributions sont ceux du paquet.
- `Les ignorer` : seules les frames que le projet ne possède pas sont ajoutées.
- `Les ajouter comme nouvelles` : toutes les frames sont ajoutées, les frames connues comme copies.

Un paquet sans frames connues est importé avec `Importer`. `Annuler` ne change rien.

Les nouvelles frames viennent après la dernière frame. Un masque de comparaison, un arrière-plan ou
un sprite au contenu exactement identique à l'un de ceux du projet n'est pas ajouté une seconde
fois : les frames utilisent celui du projet. Les autres sont ajoutés après ceux du projet ; un
sprite dont le projet possède déjà le nom reçoit un numéro (`Ball 2`). Un effet lumineux est ajouté
sauf si le projet en a un avec les mêmes réglages. Les frames gardent leurs tags et leurs ID (une
frame dont le projet possède déjà l'ID en reçoit un nouveau), ainsi que qui les a modifiées en
dernier.

L'import forme une seule étape d'annulation. Il met aussi fin aux historiques d'annulation des
frames qu'il a mises à jour : leurs modifications antérieures ne peuvent plus être annulées une à
une. Un paquet d'une version antérieure avec 32 emplacements de sprites par frame reçoit les 128 du
projet (voir "Fichiers de projet", "libserum 2.9").

Sans projet ouvert, `Importer un paquet...` crée un nouveau projet à partir du paquet, comme
`Nouveau projet depuis un dump` le fait à partir d'un dump : ses frames avec les masques, les
arrière-plans, les sprites, les palettes et les effets lumineux qu'elles utilisent, le nom de ROM
et la licence du paquet. Le nouveau projet reçoit son propre ID de projet et n'appartient à aucune
équipe ; il n'est pas encore enregistré. Un paquet d'un projet sans palettes (celui d'un éditeur
antérieur peut n'en avoir aucune) donne au projet les palettes avec lesquelles commence un projet
créé à partir d'un dump : la palette 0 commence par les simples couleurs originales, les autres
sont noires. Cela prépare un projet ne contenant que les frames du paquet, par exemple pour un
autre auteur.

## Copier des frames vers une autre fenêtre

`Édition -> Copier les frames` place les frames sélectionnées dans le presse-papiers sous forme de
paquet, et `Édition -> Coller les frames` les importe dans le projet de cette fenêtre ou d'une
autre fenêtre de l'éditeur, avec la même question et les mêmes règles que `Importer un paquet`.
`Copier` (`Ctrl/Cmd+C`) avec plusieurs frames sélectionnées et aucun pixel sélectionné copie les
frames comme `Copier les frames` ; `Coller` (`Ctrl/Cmd+V`) les pose alors sur les frames
sélectionnées de la même fenêtre au lieu de les ajouter (voir "Coller des frames sur des frames"
dans "Copier et coller"). Les frames restent dans le presse-papiers jusqu'à ce
que quelque chose d'autre soit copié, elles peuvent donc être collées dans plusieurs projets.
