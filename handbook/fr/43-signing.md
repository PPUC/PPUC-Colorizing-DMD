# Signature

L'éditeur signe le `.cROMc` qu'il exporte avec votre clé de signature. libserum vérifie la
signature quand il charge le fichier, sans aller en ligne :

- **Signé** : le fichier est celui que vous avez publié. Le journal de libserum vous nomme.
- **Non signé** : rien n'est affiché ; le journal de libserum indique que le fichier n'est pas
  signé, et le fichier met 30 secondes de plus à se charger sur une machine (pas dans l'éditeur).
- **Modifié** : quelqu'un a modifié le fichier après que vous l'avez signé. libserum le charge et
  le joue quand même, mais affiche l'**avis de signature** sur le DMD pendant les 10 premières
  secondes, puis pendant 5 secondes toutes les 5 à 10 minutes.

La signature ne protège rien : n'importe qui peut toujours modifier un `.cROMc`. Elle indique aux
joueurs si un fichier est toujours le vôtre.

## Votre clé de signature

`Réglages -> Signature` contient votre clé. Elle reste sur cet ordinateur, dans les réglages de
l'éditeur.

1. `Créer une clé de signature` crée la clé. La page affiche sa `Clé publique` ; `Copier` la copie.
2. `Demander un certificat` demande un certificat attestant que la clé est la vôtre. L'éditeur se
   connecte à GitHub s'il ne l'est pas encore (comme pour les projets d'équipe) et ouvre une
   demande dans [PPUC/colorization-signing](https://github.com/PPUC/colorization-signing) en tant
   que votre compte ; le certificat est délivré pour ce compte. La page donne le lien de la
   demande.
3. Un membre de confiance de PPUC l'approuve, en général dans la journée. `Chercher le certificat`
   récupère alors le certificat ; la page vérifie aussi d'elle-même quand vous la rouvrez. Une
   demande refusée indique pourquoi, et `Demander un certificat` peut être utilisé à nouveau.
4. La page indique `Les exports sont signés au nom de ...` avec votre nom dès que libserum accepte
   le certificat, ou pourquoi il ne peut pas être utilisé.

Un certificat obtenu autrement (auprès d'un membre de confiance, si GitHub ne peut pas être
utilisé) se saisit à la main dans `Certificat`.

Tant que le certificat n'est pas là, l'éditeur exporte des fichiers non signés, et la barre d'état
le signale après un export. `Créer une nouvelle clé...` remplace la clé ; il vous faut un nouveau
certificat pour elle, et une demande pour l'ancienne clé n'est plus attendue. Les fichiers
que vous avez signés avec l'ancienne clé restent signés.

## Votre clé sur un autre ordinateur

Pour signer en tant que même auteur sur un deuxième ordinateur (un ordinateur de bureau le jour et
un portable le soir), emportez-y la clé au lieu d'en créer une autre :

1. Sur l'ordinateur qui a la clé, `Réglages -> Signature -> Exporter...` demande deux fois une
   phrase secrète (au moins 8 caractères) et enregistre la clé et son certificat dans un fichier
   `.cdmdsigning`. La clé dans le fichier est chiffrée avec la phrase secrète ; personne ne peut
   récupérer une phrase oubliée.
2. Emportez le fichier sur l'autre ordinateur, par exemple sur une clé USB.
3. Là, `Réglages -> Signature -> Importer...` demande le fichier et la phrase secrète ; il remplace
   une clé que l'ordinateur avait (après avoir demandé). `OK` la conserve, comme pour tout réglage.
4. Supprimez le fichier, ou gardez-le en lieu sûr comme sauvegarde. Avec le fichier et la phrase
   secrète, n'importe qui signe en votre nom.

L'import refuse une phrase secrète erronée, un fichier modifié ou endommagé après l'export (il ne
peut pas les distinguer), et un fichier d'un éditeur plus récent. Les deux ordinateurs signent
ensuite avec la même clé ; une demande de certificat faite par l'un d'eux n'est pas reprise.

## Signer l'export d'un projet

Chaque projet est signé par défaut. `Fichier -> Paramètres du projet...` -> `Signer le .cROMc
exporté` le désactive pour un projet ; le fichier de projet garde ce choix, et un projet d'équipe
le partage. Après un export, la barre d'état indique si le fichier a été signé.

Un projet dont la licence est fixée pour un plugin (voir "Une licence fixée" dans
[Fichiers de projet](01-project-files.md)) est toujours signé : le choix est verrouillé, et
l'export s'arrête quand cet ordinateur n'a pas de clé de signature avec certificat. `Ouvrir les
réglages...` mène alors à `Réglages -> Signature`.

## L'avis de signature

L'avis de signature est une frame du projet que libserum affiche à la place des frames du jeu tant
que l'avis est affiché. Écrivez-y le message que vous voulez : qui a fait la colorisation, où se
trouve l'original.

- `Édition -> Modifier l'avis de signature` y mène, et le crée d'abord si le projet n'en a pas. Le
  premier export signé le crée aussi. Un nouvel avis est noir avec les mots
  `COLORIZATION MODIFIED` en blanc, en HD aussi.
- C'est la dernière frame de la liste des frames, légendée `Avis de signature`. Les frames que vous
  ajoutez ou déplacez après la dernière frame viennent avant lui, et il ne bouge pas.
- C'est une frame comme les autres : HD, rotations de couleurs, contenu dynamique, sprites, un
  arrière-plan ou une scène d'arrière-plan (la scène que démarre son déclencheur) s'affichent
  tous. libserum ne l'identifie jamais à partir d'une frame ROM, et ses déclencheurs PUP et
  monochromes ne sont pas exportés.
- Quand l'avis se termine, les frames du jeu s'affichent de nouveau comme si l'avis n'avait pas
  été là.
- Le supprimer est permis. libserum écrit alors `COLORIZATION MODIFIED` par-dessus les frames du
  jeu, ce qu'il fait aussi quand quelqu'un retire l'avis du fichier.

## Tester ce que voient les joueurs

`Fichier -> Exporter un .cROMc modifié pour tester...` exporte le projet comme d'habitude, signé
avec votre clé si vous en avez une, puis modifie un octet de la signature. libserum prend le
fichier pour un fichier modifié et affiche l'avis. Sans clé, le fichier reçoit un bloc de
signature qu'aucune clé n'a produit, avec le même résultat. Ne publiez pas un tel fichier.
