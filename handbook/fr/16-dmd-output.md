# Sortie DMD

`Affichage -> Sortie vers le DMD`, ou le bouton `DMD` de la barre d'outils à côté de `Runtime`,
montre l'image du canevas
sur un vrai DMD comme aperçu en direct (les couleurs sur un DMD diffèrent de celles d'un écran
d'ordinateur). L'éditeur héberge des plugins VPX, comme VPX et PPUC, et l'image passe par le
plugin DMDUtil de VPX vers
libdmdutil. L'activer charge le plugin, ce qui amène libdmdutil à chercher les écrans connectés ;
la désactiver le décharge et les libère. Avant cela, et quand l'éditeur est fermé, les
écrans reçoivent une image noire : un écran garde la dernière image qu'il a reçue (un ZeDMD passe
en veille par-dessus), sinon la dernière frame y resterait.

- Ce qui est montré : la frame telle que l'éditeur la compose sur le plan que montre le canevas
  (avec l'arrière-plan quand la couche d'arrière-plan du canevas est active ; un trait apparaît
  quand il est terminé, les superpositions comme la sélection ou le masque ne sont pas envoyées),
  l'image de libserum tant que la vue Runtime
  est active (lecture et rotations de couleurs comprises), et tant que le testeur de frames est
  ouvert, la frame qu'il a transmise en dernier. L'image suit chaque modification, changement de
  frame et étape de lecture. libdmdutil
  l'adapte à l'écran, y compris une image en 256x64 réduite pour un écran en 128x32.
- Quel plan : `Image` sur la page `Sortie DMD` des Réglages, pour les projets avec un plan natif
  en 128x32 et un plan supplémentaire en 256x64 :
  - `Le plan affiché par le canevas` (par défaut) : le plan en cours d'édition, dans la vue Runtime
    les lignes qu'elle montre, dans le testeur de frames le plan du canevas ;
  - `Plan natif (128x32)` ;
  - `Plan supplémentaire (256x64)` : une frame sans données supplémentaires envoie son plan natif ;
    dans la vue Runtime et le testeur de frames, l'image à 64 lignes de libserum, que libserum met à
    l'échelle pour une telle
    frame, comme sur une machine avec un écran à 64 lignes.
  Le canevas continue de montrer son propre plan ; dans la vue Runtime, libserum rend les deux plans
  en une fois, de sorte que la lecture et les rotations de couleurs restent les mêmes à l'écran et
  sur l'afficheur. Un projet avec
  un seul plan envoie toujours celui-là.
- La page `Sortie DMD` des Réglages (voir "Réglages" ;
  `Affichage -> Réglages de la sortie DMD...`
  ouvre le dialogue sur cette page) dit où elle va :
  - les écrans connectés à cet ordinateur : ZeDMD (n'importe quel port série, ou celui indiqué ; ou
    en Wi-Fi à une adresse), avec sa luminosité (0 à 15, ou celle de l'écran) et
    `Sortie de débogage ZeDMD`
    (plus de messages de la connexion ZeDMD dans le journal des plugins), Pixelcade (n'importe quel
    port ou
    celui indiqué), PIN2DMD, PinDMD3 (n'importe quel port ou celui indiqué ; désactivé par défaut,
    car en chercher un
    envoie une commande à chaque port série qu'aucun autre écran n'a pris) et un serveur
    dmd-extensions
    (`dmdext server`, par l'URL de son WebSocket ; désactivé par défaut ;
    `Continuer à essayer de se connecter`
    réessaie quand la connexion échoue ou tombe). Un PinDMD3 et le flux ont 128x32 pixels,
    de sorte que libdmdutil réduit pour eux une image en 256x64 ;
  - ou `Utiliser DMDServer` : un `dmdserver` (le processus serveur de libdmdutil) à une adresse et
    un port, qui pilote les
    écrans lui-même.
  Les réglages sont conservés et deviennent les réglages du plugin DMDUtil ; les modifier redémarre
  une sortie en cours (le plugin les lit à son chargement).
- Après l'activation, libdmdutil cherche les écrans en arrière-plan. Le plugin le fait
  quand il reçoit sa première image ; sans projet ou sans frame à montrer, l'éditeur envoie une
  image noire, de sorte que les écrans sont trouvés (et restent noirs) malgré tout. Au bout de
  quelques secondes, la
  barre d'état nomme les écrans que libdmdutil a trouvés (un ZeDMD avec son firmware, son port et
  sa taille, un
  Pixelcade, un PinDMD3, un serveur dmd-extensions connecté), ou indique qu'il n'en a trouvé aucun ;
  un PIN2DMD
  n'est pas signalé quand il est trouvé. Quand le plugin
  ne se charge pas, la sortie se désactive de nouveau et la barre d'état dit pourquoi.
- `Aide -> Journal des plugins` montre tout ce que les plugins et l'hôte des plugins ont journalisé
  depuis le démarrage de l'éditeur
  (les 5000 dernières lignes), avec l'heure, le niveau et la source. libdmdutil signale un écran
  qu'il
  trouve ou ne parvient pas à ouvrir, mais pas un écran qu'il cherche en vain ; l'éditeur ajoute
  donc ses propres lignes
  (source `Editor`) : ce que la sortie cherche quand elle démarre (ZeDMD sur quel port ou en
  Wi-Fi, Pixelcade, PIN2DMD, PinDMD3, un serveur dmd-extensions, ou un dmdserver), quand aucun
  écran
  n'a été signalé au bout de 4 secondes, et
  quand elle s'arrête. `Afficher` le limite aux informations, aux avertissements ou aux erreurs ;
  `Tout copier` copie les
  lignes affichées, pour un rapport ; `Effacer` recommence à zéro. Quand un écran reste sombre,
  activez `Sortie de débogage ZeDMD` (pour un ZeDMD), désactivez puis réactivez la sortie, et
  regardez là.
- Sans la fenêtre de l'éditeur, depuis un terminal : `PPUC-Colorizing-DMD --check-dmd-output`
  démarre la
  sortie avec les réglages enregistrés, envoie une image de test animée pendant 8 secondes, et
  affiche les
  écrans trouvés et tout le journal des plugins. Fermez d'abord l'éditeur, afin qu'il ne garde pas
  le port de l'écran. Sur macOS, le programme est
  `PPUC Colorizing DMD.app/Contents/MacOS/PPUC Colorizing DMD` (entre guillemets dans un
  terminal) ; sous
  Windows, le texte n'apparaît que dans un fichier :
  `PPUC-Colorizing-DMD.exe --check-dmd-output > dmd.txt`.
- Les plugins se trouvent dans un dossier à part, un dossier par plugin comme VPX les livre :
  `plugins`
  à côté du programme (Windows, Linux) ou `PPUC Colorizing DMD.app/Contents/PlugIns/vpx` (macOS).
  La
  variable d'environnement `COLORIZINGDMD_VPX_PLUGIN_DIR` nomme un autre dossier. Les plugins que
  vous installez
  vont dans un dossier à part, voir "Plugins" (`COLORIZINGDMD_USER_PLUGIN_DIR` en nomme un autre).
  Sans le
  plugin DMDUtil à cet endroit, les deux entrées de menu sont désactivées. Les paquets publiés le
  livrent.
