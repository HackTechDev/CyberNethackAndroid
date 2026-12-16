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

## À vérifier

- [ ] **Pages mémoire de 16 Ko** : `libnethack.so` est alignée sur 16 Ko, mais
  le jeu n'a été testé que sur un appareil à pages de 4 Ko.
- [ ] **Hearse** (partage de fichiers bones) : `config.xml` annonce encore
  `Gurr Android Nethack 3.6.0` comme client et `54` comme version de NetHack.
  Vérifier ces valeurs pour NetHack 5.0.0.

- [ ] **Traduction sur Android** : jouer une partie complète en `fr@cyber` et
  relever les textes restés en anglais ou coupés.

## Traduction

- [x] **Traduire ForkFront** : boutons de commande, dialogues, menu latéral,
  barre d'état (`St:`, `Blind`...).
- [ ] **Traduire le reste de ForkFront** : réglages et configuration de la
  manette.
- [ ] **Tuiles Cyberpunk** : les images sont toujours celles du monde médiéval.

## Mineur

- [x] **Commentaire inexact dans `win/android/winandroid.c`** : il indique que
  `SaveNetHackState` est appelée depuis `onPause()`, alors que c'est depuis
  `onSaveInstanceState()`.
- [ ] **README de ForkFront** : il parle encore de NetHack 3.6.7 et de l'ancien
  nom du projet. À corriger dans le dépôt du sous-module.
