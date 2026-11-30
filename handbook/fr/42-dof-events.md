# Événements DOF

Une colorisation peut piloter du matériel de la cabine par DOF, le DirectOutput Framework : un
moteur shaker, un ventilateur, un stroboscope, des contacteurs ou des LED. Une frame liste des
événements DOF ; quand la frame s'affiche, libserum les transmet au programme qui exécute la
colorisation (`Serum_GetDofEvents()`, libserum 2.99.8 et plus récent), qui passe chacun à libdof.
Ce que fait un événement se configure dans la configuration propre de DOF, comme pour n'importe
quelle table ; le projet indique seulement quels événements une frame envoie.

## Le champ Événements DOF

Le champ `Événements DOF` de la section `Frame` de l'Inspecteur liste les événements de la frame
courante, séparés par des espaces (ou des virgules). Un événement s'écrit comme DOF nomme les
éléments de la table :

- une lettre pour le type d'élément : `S` solénoïde, `L` lampe, `W` switch, `G` chaîne de GI, `M`
  mech, `N` get mech, `E` table EM, `D` LED, `C` score, `B` chiffre de score (une autre lettre
  majuscule est prise telle quelle, pour les types que libdof pourrait ajouter) ;
- le numéro de l'élément ;
- `=` et la valeur, par exemple `S5=255` ;
- éventuellement `;` et une valeur d'extinction, par exemple `L12=1;0`.

Une lettre minuscule est prise comme majuscule. Une partie qui n'est pas un événement est signalée
sous le champ, et rien ne change tant qu'elle n'est pas corrigée. Une modification remplace les
événements de toutes les frames sélectionnées ; la modification de chaque frame peut être annulée
(voir "Annuler et rétablir").

## Quand les événements sont envoyés

- Une frame envoie ses événements quand elle s'affiche, dans l'ordre où ils sont écrits, y compris
  une frame d'une scène à son étape.
- Une frame qui reste à l'écran n'envoie plus rien, même quand libserum l'identifie à nouveau
  parce que son masque de comparaison cache ce qui a changé.
- Une valeur d'extinction part avec la frame suivante qui s'affiche : `L12=1;0` sur une frame
  envoie `L12=0` quand une autre frame suit, sauf si cette frame définit elle-même `L12`. Les
  valeurs d'extinction partent en premier, puis les événements propres de la frame.
- libserum ne donne aucune signification aux valeurs : une impulsion d'un solénoïde s'écrit
  `S5=255;0`, ou `S5=255` sur une frame et `S5=0` sur une frame ultérieure.

## Les tester

Le testeur de frames (voir "Testeur de frames") affiche les derniers événements envoyés par
libserum dans la ligne sous les images, sous la forme `DOF S5=255 L12=0`. `Édition -> Copier les
réglages de frame` copie les événements d'une frame vers d'autres frames avec `Événements DOF`
(voir "Copier et coller").
