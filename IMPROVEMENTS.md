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

- [x] **Habillage néon** : fond sombre, boutons et barre d'état cyan et
  magenta, à la place du blanc et du gris.
- [ ] **Captures du README** : seule celle du jeu montre l'habillage néon.
- [ ] **Tuiles Cyberpunk** : les images sont toujours celles du monde médiéval
  (parchemin pour une puce, fiole pour un stim). Commencer par les objets de
  départ et les rôles.
- [ ] **Éditeur de personnage** : « Apparence du héros » dans le menu latéral
  montre la tuile du héros (rôle et sexe) dans le jeu de tuiles actif.
  D'abord recolorier (teinte, luminosité, saturation) et remplacer une
  couleur par une autre ; ensuite retoucher au pixel, réinitialiser, et
  inclure les tuiles modifiées dans l'export. Rien dans le moteur :
  `Tileset.getTile()` prendrait la tuile modifiée, enregistrée dans le
  stockage de l'application, avant celle de l'image. Limites : pas en mode
  texte, une retouche par jeu de tuiles, les autres personnages du même rôle
  changent aussi, et le héros polymorphé garde la tuile du monstre.
  Fait : la page, le remplacement de couleurs, les curseurs et
  « Réinitialiser » ; restent la retouche au pixel et l'export.
- [x] **Écran de fin de partie néon** : le résumé (« Farvel… », la cause, le
  score) occupe tout l'écran, sous le titre « Connexion perdue » en magenta
  (« Fin de partie » en français classique), avec un bouton Continuer.
- [x] **Icône et écran de démarrage** : le « @ » du héros en néon.
- [x] **Tableau des scores néon** : après la page de fin, les meilleures
  parties sur une page « Légendes du Réseau » (« Meilleurs scores » en
  français classique), la partie qui vient de finir en cyan. Avant, ces
  scores partaient sur la sortie standard et n'étaient jamais affichés.
- [x] **Effet d'écran cathodique** : lignes fines, halo cyan au centre et
  coins assombris sur tout l'écran de jeu. Il se met en marche dans les
  réglages, à « Effet d'écran cathodique ».
- [x] **Sons du thème** : quatre sons électroniques, créés pour le jeu (porte,
  ennemi vaincu, nouveau niveau, PV perdus). Ils se mettent en marche dans
  les réglages, à « Sons du thème ». Les sons `SOUND=` de `defaults.nh` ne
  marchent toujours pas : le moteur n'a pas de bibliothèque de sons ici.
- [ ] **Sons de `sound/wav/`** : NetHack 5.0 fournit 62 sons (notes des
  instruments, planche qui craque, montée et descente de niveau), inutilisés
  sur Android. Une bibliothèque de sons pour Android (`sound_procs`) les
  jouerait par le lecteur de ForkFront : `sound_hero_playnotes`,
  `sound_soundeffect`, `sound_achievement`. À prévoir : citer les auteurs des
  sons en CC BY 4.0 dans les crédits, et les convertir en OGG à la
  compilation (environ 4,5 Mo en WAV).

## Confort de jeu

- [x] **Bouton de menu visible** : le menu latéral ne s'ouvrait qu'en glissant
  depuis le bord droit. « Quitter sans sauvegarder » est aussi mis à part.
- [x] **Bouton de menu en mode paysage** : il se place à gauche quand un widget
  occupe le coin en haut à droite. « Retour » ferme aussi le menu latéral.
- [x] **Carte hors de l'écran après une rotation** : elle restait parfois
  dessinée à l'ancienne taille de l'écran.
- [x] **Taille du texte des boutons** : il était plus petit juste après la
  création d'un personnage, jusqu'au redémarrage du jeu.
- [x] **Barre d'état plus lisible** : jauge de PV colorée, et cadres de l'état
  et des messages ajustés au texte.
- [ ] **Vérifier en jouant** : la taille du texte des boutons après la création
  d'un personnage.
- [x] **Noms dans la liste des personnages** : une partie sauvegardée
  s'affichait `nekro-Cav-Hum-Mal-Law` au lieu de « nekro ».
- [x] **Choix de la langue dans les réglages** : français Cyberpunk, français
  classique ou anglais, pour le jeu et pour les boutons.
- [x] **Aide au premier lancement** : les gestes et le vocabulaire du thème
  (stim, puce, implant...), avant le démarrage du jeu. La page se rouvre depuis
  le menu latéral > **Premiers pas**.
- [x] **Quitter la modification de l'affichage** : les widgets ne réagissent pas
  tant qu'on les modifie, et rien ne l'indiquait. Une barre **Ajouter / Annuler /
  Enregistrer** est maintenant affichée, un widget ajouté sans être déplacé est
  bien enregistré, et un brouillon laissé en plan est repris.
- [x] **Export et import des sauvegardes** : dans **Réglages > Sauvegardes**, avec
  l'annulation du dernier import.
- [x] **Éditeur de carte** : dessiner un niveau et y jouer en essai, sans toucher
  aux autres parties (menu latéral > **Éditeur de carte**).
- [x] **Enregistrer et charger des cartes** : dans l'application, ou dans un
  fichier pour les partager. L'export des parties ne les contient pas.
- [x] **Partie perdue après « Sauvegarder »** : la compression, interdite par
  Android, effaçait la sauvegarde au deuxième démarrage.
- [x] **« Sauvegarder et quitter »** : la commande ne faisait rien, le jeu restait
  ouvert.
- [ ] **Vérifier le zoom de l'éditeur** : le geste à deux doigts n'a pas été
  essayé sur un téléphone.
- [x] **Alerte de PV bas** : un bord d'écran rouge sous 30 % de PV, et une
  vibration à chaque perte, avec un réglage pour couper les deux.
- [x] **Jauge de Pm** : une deuxième barre, fine et violette, sous la jauge de
  PV, avec un réglage pour la masquer.
- [x] **Page Équipement** : ce que porte le personnage, emplacement par
  emplacement, depuis le menu latéral. Toucher une case permet de mettre,
  d'ôter ou de changer un objet.
- [x] **Confirmer avant que Retour quitte la partie** : la touche Retour
  d'Android sauvegardait et quittait sans rien demander. Elle demande d'abord
  « Quitter la partie ? Elle sera sauvegardée. » ; « Sauvegarder et quitter »
  du menu latéral reste immédiat.
- [x] **Questions de fin de partie en fenêtre** : possessions, caractéristiques,
  conduite, résumé du donjon, avec les boutons Oui / Non / Annuler.
- [x] **Autres questions Oui / Non en fenêtre** : toutes les questions à
  quatre réponses au plus, même quand le jeu coupe l'option `force_invmenu`
  (après « Oui » à l'identification des possessions), et aussi « Facture
  détaillée ? » chez un marchand ou « Ramasser ? » avec un nombre (le nombre
  se donne alors par les menus).
- [x] **Croix directionnelle en portrait** : elle fait maintenant partie de la
  disposition de base, en bas à gauche, au-dessus des commandes. Une
  disposition déjà enregistrée ne change pas.
- [ ] **Vibration sur la croix et les boutons**, avec un réglage, comme pour
  l'alerte de PV bas.
- [x] **Signaler les modifications non enregistrées** : au démarrage, un
  message le dit quand la dernière modification de l'affichage n'a été ni
  enregistrée ni annulée, avec un bouton **Reprendre**.
- [x] **Partie d'essai de l'éditeur à part** : déjà le cas. Le nom « Maptest »
  est refusé aux vraies parties (quelle que soit la casse), et la partie
  d'essai n'apparaît pas dans la liste des personnages.
- [ ] **Historique des morts** : un écran avec les anciens personnages, leur
  score et la cause de leur mort, à partir du fichier `record`.
- [x] **Historique des messages** : toucher les messages, ou **Derniers
  messages** dans le menu, montre les 300 derniers, en couleur. Avant, le
  journal repartait de zéro à chaque tour, même avec `^P`.
- [x] **États du personnage en badges** : faim, charge et états (Confus,
  Aveugle…) au bout de la ligne des caractéristiques, en pastilles : rouge
  pour les mortels, orange pour les gênants, cyan pour les autres.
- [x] **Appui long sur la carte** : à deux cases ou plus du héros, il décrit la
  case (monstre, objet, terrain). À côté du héros, il fait toujours courir.
- [x] **Bouton « Répéter »** : la commande `^A` est dans la palette, et
  épinglée dans la disposition de base en portrait.
- [x] **Inventaire illustré** : la tuile de chaque objet y était déjà. Les
  catégories se replient d'un toucher sur leur titre (appui long dans les
  menus où ce toucher les sélectionne).
- [x] **Supprimer une partie** : dans le choix du personnage, un appui long
  (ou le bouton Y de la manette) demande confirmation, puis efface la
  sauvegarde du personnage et sa partie en cours. Les scores et les journaux
  de fin de partie restent ; une copie de secours permet de revenir en
  arrière.
- [x] **Fouiller plusieurs fois** : un appui long sur « Fouiller » ou
  « Attendre » propose 5, 10 ou 20 fois. Le pont envoie le compte comme s'il
  était tapé (avec `n` devant si `number_pad` est actif).
- [x] **Bouton « Tirer »** : il apparaît parmi les actions du moment quand un
  monstre hostile est en vue, en ligne droite, à 2 à 8 cases. Il lance ce qui
  est dans le carquois ; s'il est vide, le jeu demande quoi tirer.
- [x] **Actions sur un objet de l'inventaire** : déjà dans le jeu. Toucher un
  objet de l'inventaire ouvre « Que faire de … ? » avec les actions qui ont
  du sens pour lui (lancer, manier, nommer, lâcher…).
- [x] **Objets au sol en liste** : en arrivant sur un tas de deux objets ou
  plus, une ligne le signale, puis le menu « Prendre » s'ouvre pour cocher
  ceux à ramasser (`check_here()` dans `src/pickup.c`, bloc `ANDROID`).
- [ ] **Confirmations de sécurité** : un réglage active `paranoid_confirmation`
  (prier, attaquer un pacifique, retirer un objet porté) par
  `NETHACKOPTIONS`, sans toucher à `defaults.nh`.
- [ ] **Rappel de la dernière prière** : le tour de la dernière prière, dans la
  barre d'état ou la page Équipement.
- [ ] **Arrêter la course quand un monstre apparaît**, avec une courte
  vibration.
- [x] **Vue du donjon** : **Vue du donjon** dans le menu latéral ouvre
  `#overview` (niveaux visités, autels, boutiques, fontaines).
- [ ] **Découvertes et noms donnés** : une page avec les objets identifiés et
  ceux qu'on a nommés (`\` et `#name`).
- [x] **Ramassage automatique dans les réglages** : « Comme dans le jeu »,
  « Désactivé » ou « Activé », avec des cases par type d'objet. Le choix passe
  par `NETHACK_PICKUP` et s'applique une fois la partie reprise, car une
  sauvegarde garde son propre choix (`NETHACKOPTIONS` ne servirait qu'aux
  nouvelles parties).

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

## Fiabilité

- [x] **Sauvegarde de secours** : à chaque lancement, une copie des parties si
  elles ont changé, et la copie d'avant. **Réglages > Sauvegardes >
  Restaurer une copie de secours** en remet une, comme un import (les parties
  remplacées sont mises de côté).
- [x] **Rapport de plantage lisible** : au lancement, les lignes ajoutées au
  `paniclog` depuis la dernière fois s'affichent, avec un bouton **Copier**.
  Les erreurs de chargement d'une carte de l'éditeur y apparaissent aussi.

## Traduction

- [x] **Traduire ForkFront** : boutons de commande, dialogues, menu latéral,
  barre d'état (`St:`, `Blind`...).
- [x] **Traduire le reste de ForkFront** : réglages et configuration de la
  manette.
- [x] **Phrases complètes restées en anglais** dans `po/fr.po`, et « random »
  dans les menus de création du personnage.
- [x] **Finir `po/fr.po`** : masculins singuliers manquants, phrases que le
  moteur assemble par morceaux (`"%s %s."` + « boils away »), questions de
  `safe_qbuf()` (ramasser, forcer une serrure...). Les entrées encore vides
  sont voulues : noms propres, accords inutiles, ou phrases que le code
  remplace en français par une autre.
- [x] **Menus restés en anglais** : coffres, choix d'un objet, découvertes
  (avec le nom des objets), compétences, commandes sur une case. Les titres
  des menus s'affichent aussi.
- [ ] **Menus des options avancées et du mode débogage** : encore en partie en
  anglais.

## Mineur

- [x] **Commentaire inexact dans `win/android/winandroid.c`** : il indique que
  `SaveNetHackState` est appelée depuis `onPause()`, alors que c'est depuis
  `onSaveInstanceState()`.
- [ ] **README de ForkFront** : il parle encore de NetHack 3.6.7 et de l'ancien
  nom du projet. À corriger dans le dépôt du sous-module.
