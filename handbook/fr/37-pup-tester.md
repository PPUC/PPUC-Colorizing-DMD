# Testeur PuP

`Affichage -> Testeur PuP...` joue le pack PuP du projet comme le fait une machine : avec le
plugin PUP de VPX (le Pin Up Player), qui est livré avec l'éditeur comme plugin intégré (voir
"Plugins"). L'éditeur est le jeu et sa colorisation : quand une frame avec un déclencheur PUP est
affichée, le déclencheur est envoyé à PUP sous la forme `D<id>`, et PUP affiche les médias du pack
sur ses écrans topper, backglass et DMD, que la fenêtre dessine l'un au-dessus de l'autre.

- `Dossier PUP` est le dossier PinUP System, celui qui contient `pupvideos`. L'éditeur le conserve
  pour la prochaine fois. `Parcourir...` le choisit.
- `Jeu` est le nom du dossier du pack dans `pupvideos`. Un projet le fournit : son nom de pack
  PuP, ou son nom de ROM s'il ne nomme pas de pack. Il peut être modifié à la main, par exemple
  pour essayer un autre pack.
- La ligne en dessous indique si `<PUP folder>/pupvideos/<game>` existe. Sans lui, PUP démarre
  mais n'affiche rien.
- `Démarrer` charge le pack, `Arrêter` l'arrête. Ouvrir un autre projet ou fermer la fenêtre
  l'arrête aussi.
- `Suivre l'éditeur` (activé par défaut) envoie le déclencheur PUP de chaque frame que l'éditeur
  affiche : en choisissant une frame dans le bandeau, en parcourant les frames pas à pas comme
  pendant la lecture. Les frames sans déclencheur PUP n'envoient rien.
- `Déclencheur` et `Envoyer le déclencheur` envoient n'importe quel ID de déclencheur à la main.
- La liste en bas montre les déclencheurs envoyés, avec l'heure, le dernier en premier.

PUP joue un pack comme PinUP Player 1.5, ou comme PinUP Player 2.0 quand le pack contient un
`usePuPDriver.ini`. L'éditeur décode les vidéos du pack pour PUP ; une vidéo qui ne s'ouvre pas
apparaît comme un message de `Media` dans le journal des plugins.

Les messages propres de PUP (le pack qu'il charge, les fichiers manquants) se trouvent dans
`Aide -> Journal des plugins`.

Pas encore disponible : le son de PUP, et les déclencheurs de la frame que la vue Runtime ou le
testeur de frames identifie (le testeur envoie le déclencheur de la frame que l'éditeur affiche).
