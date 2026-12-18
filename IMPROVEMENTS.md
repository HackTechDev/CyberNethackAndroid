# Améliorations à faire

## Avant de diffuser l'application

- [ ] **Corriger `PRIVACY.md`**
  - Remplacer « Amphitere » par « CyberNethackAndroid ».
  - Remplacer le contact, qui est encore celui de l'auteur du projet
    d'origine (gurrhack), par celui du mainteneur actuel.
  - Mentionner la sauvegarde Android : le manifeste l'autorise
    (`android:allowBackup="true"`), mais le document n'en parle pas.
- [ ] **Créer une clé de signature pour l'APK release**
  - `sys/android/app/build.gradle` signe la version release avec la clé de
    debug, à deux endroits : `signingConfigs.release` et la tâche
    `alignReleaseApk`.
  - Ne jamais mettre la clé ni ses mots de passe dans le dépôt, qui est
    public.
  - Conserver une copie de la clé : sans elle, Android refuse d'installer les
    mises à jour par-dessus une version existante.
- [ ] **Publier l'APK sur GitHub** (Releases), une fois la clé créée : les
  joueurs n'auront plus besoin de compiler le projet.

## Ambiance cyberpunk

- [ ] **Captures du README** : seule celle du jeu montre l'habillage néon.
- [ ] **Tuiles Cyberpunk** : les images sont toujours celles du monde médiéval
  (parchemin pour une puce, fiole pour un stim). Commencer par les objets de
  départ et les rôles.
- [ ] **Éditeur de personnage, suite** : la page « Apparence du héros »
  recolore déjà la tuile du héros. Restent la retouche au pixel, et
  l'ajout des tuiles modifiées (`files/tile_looks/`) à l'export des
  sauvegardes (`SaveTransfer`).
  - Palettes toutes prêtes (« Néon », « Chrome », « Furtif »,
    « Toxique ») : plusieurs remplacements et réglages en un geste.
  - Bouton « Hasard » qui tire des couleurs au hasard.
  - Annuler et rétablir le dernier changement.
  - Couleur libre : une roue ou un code `#RRGGBB`, en plus des 16 pastilles.
  - Aperçu sur une case de sol du jeu de tuiles, pour juger le contraste.
  - Pipette : toucher un pixel de la grande tuile pour choisir la couleur à
    remplacer.
  - Partager une apparence seule (petit fichier ou code à copier).
  - Une apparence par partie, liée au nom du personnage (lu dans le
    `.meta`) plutôt qu'à la tuile du rôle.
  - Choisir une autre tuile : l'animal de compagnie, ou le héros de l'autre
    sexe, sans jouer ce personnage.
  - Accessoires en calques sur la tuile (visière, implant lumineux, crête,
    cape), sans dessiner.
  - Halo néon de couleur réglable autour du héros sur la carte.
  - Recolorer aussi la tuile du monstre quand le héros est polymorphé.
  - Tuile animée : deux images en alternance (implant qui clignote) ; la
    carte devrait se redessiner régulièrement.
- [ ] **Sons de `sound/wav/`** : NetHack 5.0 fournit 62 sons (notes des
  instruments, planche qui craque, montée et descente de niveau), inutilisés
  sur Android. Une bibliothèque de sons pour Android (`sound_procs`) les
  jouerait par le lecteur de ForkFront : `sound_hero_playnotes`,
  `sound_soundeffect`, `sound_achievement`. À prévoir : citer les auteurs des
  sons en CC BY 4.0 dans les crédits, et les convertir en OGG à la
  compilation (environ 4,5 Mo en WAV).

## Confort de jeu

- [ ] **Vérifier en jouant** : la taille du texte des boutons après la création
  d'un personnage.
- [ ] **Vérifier le zoom de l'éditeur** : le geste à deux doigts n'a pas été
  essayé sur un téléphone.
- [ ] **Vibration sur la croix et les boutons**, avec un réglage, comme pour
  l'alerte de PV bas.
- [ ] **Historique des morts** : un écran avec les anciens personnages, leur
  score et la cause de leur mort, à partir du fichier `record`.
- [ ] **Confirmations de sécurité** : un réglage active `paranoid_confirmation`
  (prier, attaquer un pacifique, retirer un objet porté) par
  `NETHACKOPTIONS`, sans toucher à `defaults.nh`.
- [ ] **Rappel de la dernière prière** : le tour de la dernière prière, dans la
  barre d'état ou la page Équipement.
- [ ] **Arrêter la course quand un monstre apparaît**, avec une courte
  vibration.
- [ ] **Découvertes et noms donnés** : une page avec les objets identifiés et
  ceux qu'on a nommés (`\` et `#name`).

## À vérifier

- [ ] **Pages mémoire de 16 Ko** : `libnethack.so` est alignée sur 16 Ko, mais
  le jeu n'a été testé que sur un appareil à pages de 4 Ko.
- [ ] **Hearse** (partage de fichiers bones) : `config.xml` annonce encore
  `Gurr Android Nethack 3.6.0` comme client et `54` comme version de NetHack.
  Vérifier ces valeurs pour NetHack 5.0.0.
- [ ] **`SmokeTest`** : ce test (`./gradlew connectedAndroidTest`) n'a pas encore
  été lancé. Sauvegarder d'abord les parties : il peut désinstaller
  l'application à la fin.
- [ ] **Compilation automatique** à chaque push (GitHub Actions), pour repérer
  tout de suite une erreur.
- [ ] **Traduction sur Android** : jouer une partie complète en `fr@cyber` et
  relever les textes restés en anglais ou coupés.

## Traduction

- [ ] **Menus des options avancées et du mode débogage** : encore en partie en
  anglais.

## Mineur

- [ ] **README de ForkFront** : il parle encore de NetHack 3.6.7 et de l'ancien
  nom du projet. À corriger dans le dépôt du sous-module.
