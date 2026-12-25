# Réglages

`Fichier -> Réglages...` (sur macOS `PPUC Colorizing DMD -> Réglages...` ; `Ctrl/Cmd+,`)
contient les réglages de l'éditeur, une page par thème. `OK` les enregistre et les applique,
`Annuler` les laisse tels qu'ils étaient. Ce sont ceux de l'éditeur, pas d'un projet : conservés
pour le prochain démarrage.

`Aide -> À propos de PPUC Colorizing DMD` (sur macOS dans le menu de l'application) montre la
version de l'éditeur, avec les versions de libserum et de Qt avec lesquelles il a été compilé, et
des liens vers le projet de l'éditeur, vers ppuc.org et vers le dépôt d'origine de libserum.
`Licences tierces` montre les
licences des logiciels d'autres auteurs que l'éditeur contient ou avec lesquels il est livré
(libserum, Qt, FFmpeg, SDL, les plugins VPX et les bibliothèques qu'ils chargent, entre autres),
avec l'endroit où obtenir leurs sources ; les paquets ont le même texte que
`THIRD-PARTY-NOTICES.md` à côté de `LICENSE`.
Le titre de la fenêtre nomme aussi la version (`afm_113b.cdmd — PPUC Colorizing DMD 3.99.21`), de
sorte qu'une capture d'écran de la fenêtre principale la montre ; les titres des dialogues ne
nomment que le dialogue. Indiquez la version quand vous signalez un problème.

- `Apparence` : `Thème` est `Suivre le système` (par défaut : clair ou sombre comme le système
  d'exploitation l'a réglé, aussi quand cela change pendant que l'éditeur tourne), `Clair` ou
  `Sombre`, quoi que le système utilise. Un thème imposé s'applique aussitôt. Là où la plateforme ne
  peut pas changer son propre style (le style classique de Windows 10, certains bureaux Linux, Qt
  avant 6.8), l'éditeur utilise le style Fusion de Qt dans les couleurs choisies ;
  `Suivre le système` rétablit le style de la plateforme. Sous Windows 11, l'éditeur utilise Fusion
  dans chaque thème ; lancez-le avec `-style windows11` pour le style de Windows 11. Dans chaque
  thème, un bouton actif (l'outil de dessin, `Voir le fond`, `SD`/`HD`,
  ...) est rempli de la couleur d'accentuation du système, de sorte que celui qui est actif se voit
  d'un coup d'œil.
  `Langue` est `Suivre le système` (par défaut : la première langue du système d'exploitation que
  l'éditeur possède, l'anglais sinon), `English`, `Deutsch` ou `Français`. Elle change les menus,
  les panneaux et les dialogues au prochain démarrage, en français aussi le manuel et le
  tutoriel ; en allemand, ceux-ci restent en anglais pour l'instant. Les traductions allemande et
  française sont des ébauches ; les corrections sont les bienvenues (voir
  `translations/README.md` dans les sources).
  Sous `Canevas` :
  - `Forme des pixels` dessine des pixels carrés ou des pixels ronds en points, sur le canevas, dans
    l'éditeur de sprites et dans les exports PNG ;
  - `Taille des pixels` règle la taille de remplissage des pixels par pas de 10% (`80%` tant que
    rien d'autre n'est réglé). Les valeurs inférieures à
    `100%` laissent un espacement noir entre les pixels, ce qui rend visible la grille du DMD ;
  - `Pixels éteints` règle la couleur dans laquelle les pixels éteints (nuance 0) des frames
    originales sont montrés, sur le
    canevas, dans les miniatures des frames, l'éditeur de sprites et le testeur de frames, pour les
    distinguer des
    nuances les plus basses. `Par défaut` rétablit le gris très foncé.
  Ce ne sont que des réglages d'affichage et d'export : aucune donnée de projet ni aucun fichier ne
  change avec eux.
  Sous `Liste des sprites` : `Zoomer les miniatures sur les pixels du sprite` (activé tant que rien
  d'autre n'est réglé) montre
  chaque sprite de la liste de la barre latérale gauche aussi grand qu'il tient, avec un pixel libre
  autour, de sorte que
  les chiffres et les petites taches peuvent être distingués ; désactivé, une miniature montre toute
  la zone du sprite.
  Sous `Zones dynamiques` (voir "Masques dynamiques") : `Bouton gauche avec Dynamique actif` est
  `Peint les zones dynamiques` (par défaut : `Dynamique` est un mode, et les couleurs se peignent
  quand il est désactivé) ou `Peint les couleurs (Dynamique affiche seulement les zones)`, la façon
  de l'éditeur Win32, où `Masque` peut être actif à côté de
  `Dynamique` qui ne fait qu'afficher les zones, des frames et de l'éditeur de sprites. Le bouton
  droit
  peint les zones avec l'un ou l'autre. `Afficher et peindre les zones aussi sur la frame originale`
  (activé tant que rien d'autre n'est réglé) ; désactivé, les zones sont affichées et peintes sur la
  frame colorisée uniquement.
  Sous `Aperçu des lumières de haut-parleur` : si deux haut-parleurs s'affichent à côté du canevas
  et dans le testeur de frames
  (aussi `Affichage -> Aperçu des lumières de haut-parleur`), leur `Forme`, leur nombre de `LED` et
  le canal que chacun montre, voir "Lumières de haut-parleur".
- `Sortie DMD` : les réglages de la sortie DMD, voir "Sortie DMD".
- `Plugins` : lesquels des plugins de l'éditeur se chargent, voir "Plugins". Un plugin chargé qui
  a des réglages a son propre onglet derrière les autres.
- `Raccourcis` : les touches des entrées de menu, voir "Raccourcis clavier".
- `Projets` : `Votre nom`, écrit par chaque enregistrement comme auteur de chaque frame, masque,
  arrière-plan, sprite et palette qui a changé, avec l'heure (voir "Enregistrer"). Vide tant qu'il
  n'est pas réglé ; un enregistrement n'écrit alors aucun nom.
- `Signature` : votre clé de signature et son certificat, avec lesquels l'éditeur signe le `.cROMc`
  qu'il exporte, et `Exporter...` et `Importer...` pour les emporter sur un autre ordinateur, voir
  "Signature".

Sans dialogue, l'éditeur conserve d'autres choses pour le prochain démarrage : la taille et la
position de sa fenêtre (maximisée ou non) et de celles du manuel, du testeur de frames, du
testeur PuP, du journal des plugins, de la
fenêtre Images et de l'import de dump, les largeurs des barres latérales, les sections ouvertes,
leur ordre, celles qui sont masquées, celles qui ont leur propre fenêtre et la fenêtre des sections
avec ses sections (voir "Sections"). Une fenêtre dont l'écran a disparu s'ouvre sur un écran
présent.
