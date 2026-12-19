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
- [ ] **Sons de `sound/wav/`** : NetHack 5.0 fournit 62 sons (notes des
  instruments, planche qui craque, montée et descente de niveau), inutilisés
  sur Android. Une bibliothèque de sons pour Android (`sound_procs`) les
  jouerait par le lecteur de ForkFront : `sound_hero_playnotes`,
  `sound_soundeffect`, `sound_achievement`. À prévoir : citer les auteurs des
  sons en CC BY 4.0 dans les crédits, et les convertir en OGG à la
  compilation (environ 4,5 Mo en WAV).
- [ ] **Transition « glitch »** : un bref brouillage numérique de l'écran au
  changement de niveau ou à la téléportation.
- [ ] **Musique d'ambiance** : des boucles synthwave discrètes, différentes en
  surface, dans les mines et aux enfers, avec un réglage du volume. Il faut
  des musiques sous licence libre.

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

- [ ] **Courir d'un geste** : un balayage sur la carte fait courir le héros
  dans cette direction (comme Maj + direction), jusqu'à la première chose
  intéressante.
- [ ] **Page « Exploits et conduite »** : les succès (`#achievements`) et la
  conduite (`#conduct`) sur une page illustrée, ce qui est obtenu et ce qui
  reste.
- [ ] **Inventaire triable et filtrable** : par catégorie, par état connu
  (béni, maudit), objets portés, et recherche par nom.
- [ ] **Carnet de notes par personnage** : « autel chaotique au niveau 4 »,
  sauvegardé et exporté avec la partie.
- [ ] **Mini-carte** : une vignette du niveau dans un coin quand la carte est
  zoomée ; la toucher recentre la vue.
- [ ] **Hauteur du héros selon l'orientation** : une valeur pour le portrait
  et une pour le paysage, où les boutons sont sur les côtés et 35 % place le
  héros trop haut.
- [ ] **Bouton « Recentrer »** : après avoir fait glisser la carte, un petit
  bouton ramène la vue sur le héros, sans attendre le prochain pas.
- [ ] **Repères en bord d'écran** : quand la carte est zoomée, une petite
  flèche au bord indique un escalier découvert ou un monstre visible hors du
  cadre.
- [ ] **Bouton d'action selon la case** : un seul bouton qui devient
  « Descendre » sur un escalier, « Ramasser » sur un objet, « Ouvrir » devant
  une porte fermée, « Boire » sur une fontaine.
- [ ] **Fiche d'objet au toucher** : un appui long sur un objet de
  l'inventaire montre sa description, son poids, son état et les actions
  possibles (porter, lancer, lire…).
- [ ] **Lancer le tutoriel** : une entrée « Apprendre à jouer » dans le choix
  du personnage ouvre le niveau tutoriel de NetHack 5.
- [ ] **Résumé dans le choix du personnage** : étage, PV et tours sous chaque
  partie, comme dans la fenêtre de sauvegarde, écrits dans le fichier `.meta`
  à la sauvegarde.
- [ ] **Date de dernière partie** : « joué il y a 2 jours » dans le choix du
  personnage, les parties triées de la plus récente à la plus ancienne.
- [ ] **Mode une main** : le pavé de direction et les boutons regroupés du côté
  choisi (gauche ou droite), à portée du pouce.
- [ ] **Dispositions enregistrées** : plusieurs dispositions de boutons sous un
  nom (« Exploration », « Combat », « Manette »), choisies depuis le menu
  latéral.

## Accessibilité

- [ ] **Couleurs pour daltoniens** : une palette réglable pour la jauge de PV,
  les badges et les couleurs du texte, selon les trois formes courantes de
  daltonisme.
- [ ] **Taille et police des messages** : la taille du texte des messages
  réglable, et en option une police plus lisible.

## Android

- [ ] **Widget d'écran d'accueil** : le personnage en cours (portrait modifié,
  niveau, PV, tours) ; le toucher reprend la partie.
- [ ] **Tablettes et écrans pliables** : en mode large, l'inventaire ou les
  messages restent ouverts à côté de la carte.
- [ ] **Export automatique** : une copie des sauvegardes dans un dossier choisi
  (Drive, carte SD) à chaque sortie du jeu, en plus des copies de secours.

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

## Corrections faites

- [x] **Entrée « Sauvegarder » du menu latéral** : retirée. La commande de
  sauvegarde de NetHack quitte toujours le jeu, donc elle faisait la même
  chose que « Sauvegarder et quitter », sans sa confirmation.
- [x] **Fin de « Sauvegarder et quitter »** : le jeu se fermait aussitôt, sans
  message, car la fenêtre de messages de l'interface n'attend jamais. Une
  petite fenêtre résume maintenant la partie (nom et titre, niveau, PV,
  expérience, or, tours) et dit « Votre partie est sauvegardée. À
  bientôt... » ; le jeu se ferme sur « OK ».
- [x] **Curseurs des réglages** : les ouvrir faisait planter l'application
  (« Opacité du bord de la carte ») et leur texte d'aide s'affichait sous la
  forme « @2131755628 ».
- [x] **Héros trop près du pavé de direction** : la carte le gardait au milieu
  de l'écran. Le réglage « Hauteur du héros à l'écran » le place de 20 % à
  50 % de la hauteur, à 35 % par défaut.
