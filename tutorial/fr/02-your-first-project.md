# Votre premier projet

## Le créer à partir d'un dump

Choisissez `Fichier -> Nouveau projet depuis un dump...` et sélectionnez le dump. La fenêtre le
lit aussitôt et affiche ce qu'elle a trouvé : la taille des frames, 4 ou 16 nuances, et le nombre
de frames. Rien n'est créé avant que vous n'appuyiez sur `Créer le projet` ; essayez donc les
options et lisez les chiffres.

- **Nom de ROM.** Proposé à partir du nom du fichier. C'est le nom sous lequel libserum cherche
  la colorisation ; il doit donc être le nom de ROM du jeu, par exemple `afm_113b`. La ligne
  sous le champ indique quand un nom ne peut pas être utilisé.
- **Ignorer les frames de transition (WPC).** Pendant qu'un afficheur WPC passe d'une image à la
  suivante, il montre un instant un mélange des deux, et le dump enregistre ces frames fantômes.
  Dans les animations fluides, elles peuvent représenter une frame sur deux. Activer l'option les
  ignore, souvent la moitié du dump. Elle ne fonctionne qu'ici, tant que le dump est lu dans
  l'ordre où la machine l'a affiché. Si un vrai fondu fait de pas très courts disparaît aussi,
  abaissez la limite.
- **Ignorer les frames affichées moins de N ms** et **de plus de N nuances.** Les frames très
  courtes et les frames avec beaucoup de nuances sont pour la plupart des fondus entre deux
  images.
- Les frames répétées sont toujours ignorées : chaque image entre une seule fois dans le projet.

Après avoir modifié une option, appuyez sur `Relire le dump` ; les chiffres indiquent combien de
frames le projet recevra. Appuyez ensuite sur `Créer le projet`.

Moins de frames, c'est moins de travail, mais une frame ignorée est une frame que libserum ne
trouvera pas. Dans le doute, gardez-la : les frames peuvent être supprimées plus tard, et
l'éditeur trouve les doublons pour vous (voir "Distinguer les frames").

## Ce que vous obtenez

Toutes les frames sont non colorisées. Chacune affiche son original dans les couleurs originales
simples, une rampe ambre allant du noir à la nuance la plus claire, comme sur le vrai afficheur.
Il n'y a encore ni masques, ni sprites, ni arrière-plans, ni sections.

Le titre de la fenêtre indique `<ROM name> (pas encore enregistré)`. Enregistrez maintenant :
`Fichier -> Enregistrer` demande où écrire le fichier de projet et propose `<ROM name>.cdmd` à
côté du dump. Dès lors, `Enregistrer` y écrit sans demander.

## Enregistrez souvent, et connaissez le filet de sécurité

Toutes les 10 minutes, l'éditeur écrit une sauvegarde automatique d'un projet qui a des
modifications non enregistrées, en arrière-plan, sans toucher à votre fichier de projet. Si
l'éditeur ou l'ordinateur s'arrête, rouvrir le projet propose sa sauvegarde automatique plus
récente (`Ouvrir la sauvegarde`) ; un nouveau projet jamais enregistré est proposé au démarrage
de l'éditeur. Le fichier de projet lui-même ne change que lorsque vous enregistrez.

## Votre nom

Ouvrez `Réglages -> Projets` et saisissez `Votre nom`. Chaque enregistrement note qui a modifié
quelle frame, quel masque, quel arrière-plan ou quel sprite, et le `.cROMc` publié vous nomme
comme auteur. Cela compte dès que quelqu'un d'autre travaille avec vous sur la colorisation.

## Ouvrir d'autres projets

`Fichier -> Ouvrir un projet...` ouvre un `.cdmd`, ou les fichiers d'un éditeur précédent : un
`.cROM` ou un `.cRZ`. Ceux-ci sont convertis à l'ouverture et enregistrés ensuite comme `.cdmd` ;
les anciens fichiers restent tels quels.

Manuel : "Créer un projet à partir d'un dump", "Enregistrer", "Ouvrir des projets".
