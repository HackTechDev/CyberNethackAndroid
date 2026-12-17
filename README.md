# CyberNethackAndroid

[English version](README.en.md) : le README d'origine du projet.

**NetHack 5.0.0 sur Android, en français et dans un monde cyberpunk.**

CyberNethackAndroid est un fork d'[Amphitere](https://github.com/fancypantalons/Amphitere),
de fancypantalons, un portage Android moderne de [NetHack](https://www.nethack.org/)
pensé pour l'écran tactile et la manette. Cette version ajoute une traduction
française, un thème cyberpunk et plusieurs corrections.

Le projet est en cours de développement. **Il demande Android 13 ou plus récent**
et un appareil `arm64-v8a`.

## Captures d'écran

| Le jeu | L'inventaire | Le choix du personnage |
|:---:|:---:|:---:|
| <img src="doc/captures/jeu.png" width="240" alt="La carte du jeu, la barre d'état et les boutons de commande en français"> | <img src="doc/captures/inventaire.png" width="240" alt="L'inventaire, avec des puces, des logiciels, des stims et des implants"> | <img src="doc/captures/personnage.png" width="240" alt="Le choix du personnage : sam, Netrunneuse humaine neutre"> |

| Les réglages | La configuration de la manette |
|:---:|:---:|
| <img src="doc/captures/reglages.png" width="240" alt="L'écran des réglages en français"> | <img src="doc/captures/manette.png" width="240" alt="La liste des boutons de la manette et de leurs commandes"> |

## Ce qui a été modifié

### Traduction française

- **Le jeu** : messages, menus, noms des objets et des monstres, aide et autres
  fichiers de données, avec les accents et les accords. Environ 15 200 textes sur
  17 100 sont traduits ; les autres s'affichent en anglais.
- **L'interface** : boutons de commande, barre d'état, dialogues, menu latéral,
  réglages et configuration de la manette.

### Thème cyberpunk

Seuls les textes et les couleurs changent : les règles du jeu et le format des sauvegardes
restent ceux de NetHack 5.0.0.

| NetHack | CyberNethackAndroid |
|---|---|
| potion | stim |
| parchemin | puce |
| grimoire | logiciel |
| baguette | implant |
| anneau | module |
| magicien | Netrunner |

L'application a aussi un habillage néon, cyan et magenta sur fond sombre, avec une icône
et un écran de démarrage assortis : le « @ » du héros. Le thème clair reste disponible dans
**Réglages > Thème**.

Les images de la carte sont encore celles du monde médiéval. Le thème est décrit
dans [CYBERPUNK.md](CYBERPUNK.md).

### Corrections

- **États du personnage** : les 30 états de NetHack 5.0 sont reconnus. Avant, un
  personnage aveugle était affiché « Slime ».
- **Or** : la barre d'état affiche `$:0` au lieu de `$::0`.
- **Réglages** : le lissage des tuiles et l'affichage de secours ne sont plus liés.
- **Confirmations** : la protection contre les appuis accidentels marche aussi avec
  les questions traduites (« Vraiment... ? »).
- **Pages mémoire de 16 Ko** : la bibliothèque native est alignée pour les appareils
  Android qui les utilisent. Cela n'a pas encore été testé sur un tel appareil.
- **Compilation** : elle fonctionne depuis une copie neuve du dépôt.

### Projet

- L'application s'appelle CyberNethackAndroid et a son propre identifiant,
  `dev.hacktech.cybernethackandroid`. Elle s'installe donc à côté d'Amphitere, sans
  partager ses sauvegardes.
- Le script `compileCyberNethackAndroid.sh` compile l'application en une commande.
- L'interface vient d'un [fork de ForkFront](https://github.com/HackTechDev/ForkFront-Android-NG),
  relié au projet comme sous-module Git.

Ce qui reste à faire est noté dans [IMPROVEMENTS.md](IMPROVEMENTS.md).

## Changer de langue

Dans **Réglages > Langue**, choisissez le français Cyberpunk, le français classique ou
l'anglais. Le choix vaut pour le jeu et pour les boutons, et s'applique au prochain
démarrage du jeu.

Avec « Par défaut », le jeu suit l'option `language` de `defaults.nh` (`fr@cyber`, `fr` ou
`en`), et les boutons suivent la langue du téléphone. Sans cette option, le jeu est en
français Cyberpunk.

## Garder ses parties

Désinstaller l'application peut effacer vos parties. Dans **Réglages > Sauvegardes**,
**Exporter les parties** les copie dans un fichier zip, et **Importer des parties** les
reprend, sur ce téléphone ou sur un autre. Les parties remplacées sont mises de côté :
**Annuler le dernier import** permet de les retrouver.

## Dessiner ses cartes

Dans le menu latéral, **Éditeur de carte** permet de dessiner un niveau : salles, portes,
escaliers, pièges, monstres et objets. Un doigt dessine, deux doigts déplacent la carte et
zooment. **Essayer** redémarre le jeu sur cette carte avec un personnage d'essai,
« Maptest », en mode débogage. La partie en cours est sauvegardée avant, et se retrouve au
lancement suivant.

Les boutons en haut de l'éditeur ouvrent et enregistrent les cartes dans l'application.
Dans son menu, **Enregistrer dans un fichier** et **Charger depuis un fichier** servent à
les copier ou à les partager.

## Les branches

| Branche | Contenu |
|---|---|
| `cyberpunk-fr` | version française avec le thème cyberpunk |
| `CyberNetHack-5.0.0-android` | version anglaise, avec les mêmes corrections |

## Compiler l'application

Il faut un JDK 17, `gcc`, `make`, `curl`, les outils gettext (`msgfmt`, `msgcat`), le SDK
Android 34 et le NDK `21.4.7075529`.

```bash
git clone -b cyberpunk-fr https://github.com/HackTechDev/CyberNethackAndroid.git
cd CyberNethackAndroid
./compileCyberNethackAndroid.sh
```

L'option `--install-sdk` installe les composants manquants du SDK (plusieurs Go).

Pour installer l'application sur un appareil branché en USB :

```bash
adb install -r sys/android/app/build/outputs/apk/debug/app-debug.apk
```

Les détails et le dépannage sont dans le [guide de compilation](DEVEL/android-port-build.md),
et le fonctionnement du portage dans le [document d'architecture](DEVEL/port-architecture.md),
tous deux en anglais.

## Origines et remerciements

- [NetHack](https://www.nethack.org/), de la NetHack DevTeam et de ses contributeurs
  depuis 1987. Son README est dans [README.Nethack](README.Nethack).
- [NetHack-Android](https://github.com/gurrhack/NetHack-Android) et
  [ForkFront-Android](https://github.com/gurrhack/ForkFront-Android), de gurrhack, à
  l'origine du portage Android.
- [Amphitere](https://github.com/fancypantalons/Amphitere) et sa version de ForkFront, de
  fancypantalons, dont ce projet est le fork. Des vidéos de l'interface sont dans le
  [README d'origine](README.en.md).

NetHack est distribué sous la [licence générale publique de NetHack](dat/license).

## Contribuer

Les règles sont dans [CONTRIBUTING.md](CONTRIBUTING.md), en anglais.
