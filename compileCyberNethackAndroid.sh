#!/usr/bin/env bash
#
# Compile l'APK debug de CyberNethackAndroid (NetHack 5.0.0 pour Android).
# Voir DEVEL/android-port-build.md pour le détail des étapes.

set -euo pipefail

readonly NDK_VERSION="21.4.7075529"
readonly PLATFORM="android-34"
readonly BUILD_TOOLS="35.0.0"

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly ROOT
readonly ANDROID_DIR="$ROOT/sys/android"
readonly HINTS="sys/unix/hints/android.500"
readonly LOCAL_PROPS="$ANDROID_DIR/local.properties"
readonly APK="$ANDROID_DIR/app/build/outputs/apk/debug/app-debug.apk"

info() { printf '\n==> %s\n' "$*"; }
die() { printf '\nErreur : %s\n' "$*" >&2; exit 1; }

usage() {
    cat <<EOF
Usage : $(basename "$0") [options]

Compile l'APK debug. Au premier lancement, récupère aussi le sous-module
ForkFront et Lua, et génère les Makefiles.

Options :
  --install-sdk  installe les composants manquants du SDK Android
                 (plusieurs Go ; les licences sont à accepter à la main)
  --clean        nettoie avant de compiler
  -h, --help     affiche cette aide
EOF
}

# Lit une clé de sys/android/local.properties (vide si absente).
read_prop() {
    [ -f "$LOCAL_PROPS" ] || return 0
    sed -n "s/^[[:space:]]*$1[[:space:]]*=[[:space:]]*//p" "$LOCAL_PROPS" \
        | tail -n 1 | tr -d '\r'
}

is_jdk17() {
    [ -x "$1/bin/javac" ] \
        && "$1/bin/javac" -version 2>&1 | grep -q '^javac 17\b'
}

INSTALL_SDK=0
CLEAN=0
while [ $# -gt 0 ]; do
    case "$1" in
        --install-sdk) INSTALL_SDK=1 ;;
        --clean) CLEAN=1 ;;
        -h|--help) usage; exit 0 ;;
        *) usage >&2; die "option inconnue : $1" ;;
    esac
    shift
done

cd "$ROOT"

info "Vérification de l'environnement"

for tool in git gcc make curl msgfmt msgcat; do
    command -v "$tool" >/dev/null || die "outil manquant : $tool (msgfmt et msgcat : paquet gettext)"
done

# JDK 17 : JAVA_HOME s'il convient, sinon recherche dans /usr/lib/jvm.
if ! is_jdk17 "${JAVA_HOME:-}"; then
    JAVA_HOME=""
    for dir in /usr/lib/jvm/*17*; do
        if is_jdk17 "$dir"; then JAVA_HOME="$dir"; break; fi
    done
    [ -n "$JAVA_HOME" ] || die "JDK 17 introuvable (paquet openjdk-17-jdk)"
fi
export JAVA_HOME

# local.properties est prioritaire, comme dans Gradle.
SDK="$(read_prop sdk.dir)"
SDK="${SDK:-${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}}"
[ -d "$SDK" ] || die "SDK Android introuvable : $SDK (définir ANDROID_HOME)"
export ANDROID_HOME="$SDK"
unset ANDROID_SDK_ROOT

NDK="$(read_prop ndk.dir)"
NDK="${NDK:-${ANDROID_NDK_ROOT:-$SDK/ndk/$NDK_VERSION}}"
export ANDROID_NDK_ROOT="$NDK"
readonly NDK_CLANG="toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android21-clang"

missing=()
find_missing() {
    missing=()
    [ -f "$SDK/platforms/$PLATFORM/android.jar" ] \
        || missing+=("platforms;$PLATFORM")
    [ -x "$SDK/build-tools/$BUILD_TOOLS/zipalign" ] \
        || missing+=("build-tools;$BUILD_TOOLS")
    if [ ! -x "$NDK/$NDK_CLANG" ]; then
        # sdkmanager ne peut installer le NDK qu'à son emplacement standard.
        [ "$NDK" = "$SDK/ndk/$NDK_VERSION" ] \
            || die "NDK invalide : $NDK (version attendue : $NDK_VERSION)"
        missing+=("ndk;$NDK_VERSION")
    fi
}

find_missing
if [ ${#missing[@]} -gt 0 ]; then
    if [ "$INSTALL_SDK" -eq 0 ]; then
        printf '  manquant : %s\n' "${missing[@]}" >&2
        die "composants du SDK manquants ; relancer avec --install-sdk"
    fi
    SDKMANAGER="$SDK/cmdline-tools/latest/bin/sdkmanager"
    [ -x "$SDKMANAGER" ] || SDKMANAGER="$(command -v sdkmanager || true)"
    [ -n "$SDKMANAGER" ] || die "sdkmanager introuvable (cmdline-tools)"
    info "Installation de : ${missing[*]}"
    "$SDKMANAGER" --sdk_root="$SDK" "${missing[@]}"
    find_missing
    [ ${#missing[@]} -eq 0 ] || die "installation incomplète : ${missing[*]}"
fi

echo "  JDK : $JAVA_HOME"
echo "  SDK : $SDK"
echo "  NDK : $NDK"

# Un sous-module déjà présent n'est pas touché, pour préserver les
# modifications locales. HTTPS évite d'avoir besoin d'une clé SSH.
if [ ! -f sys/android/forkfront/lib/build.gradle ]; then
    info "Récupération du sous-module ForkFront"
    git -c url."https://github.com/".insteadOf="git@github.com:" \
        submodule update --init sys/android/forkfront
fi

# Régénère les Makefiles s'ils manquent, s'ils viennent d'un autre portage
# ou si le fichier hints a changé.
if [ ! -f Makefile ] || [ ! -f src/Makefile ] \
    || [ "$HINTS" -nt src/Makefile ] \
    || ! grep -q 'android-all' Makefile; then
    info "Génération des Makefiles"
    rm -f Makefile src/Makefile dat/Makefile util/Makefile doc/Makefile
    sh sys/unix/setup.sh "$HINTS"
fi

# fetch-lua réussit toujours : il faut contrôler le résultat.
LUA_VERSION="$(sed -n 's/^LUA_VERSION *= *//p' sys/unix/Makefile.top)"
readonly LUA_HEADER="lib/lua-$LUA_VERSION/src/lua.h"
if [ ! -f "$LUA_HEADER" ]; then
    info "Téléchargement de Lua $LUA_VERSION"
    make fetch-lua
    [ -f "$LUA_HEADER" ] || die "échec du téléchargement de Lua"
fi

cd "$ANDROID_DIR"

if [ "$CLEAN" -eq 1 ]; then
    info "Nettoyage"
    ./gradlew clean
fi

info "Compilation de l'APK debug"
./gradlew assembleDebug

[ -f "$APK" ] || die "APK introuvable après la compilation : $APK"

info "APK généré"
ls -lh "$APK"
echo "Installation : adb install -r \"$APK\""
