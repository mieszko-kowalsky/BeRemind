#!/bin/sh
set -e

APP_NAME="HaikuRemind"
PKG_NAME="haikuremind"
VERSION="1.4.2-1"
ARCH=$(uname -m)
BUILD_DIR="pkg_build"
OUTPUT_HPKG="${PKG_NAME}-${VERSION}-${ARCH}.hpkg"

echo "==> 1. Sprawdzanie plikow zasobow i ikony..."
if [ ! -f "penguin.hvif" ]; then
	echo "BLAD: Brak pliku penguin.hvif! Wyeksportuj ikone z Icon-O-Matic jako penguin.hvif."
	exit 1
fi

cat << 'RDEF' > HaikuRemind.rdef
resource app_signature "application/x-vnd.HaikuRemind";
resource app_flags B_SINGLE_LAUNCH;
resource app_version {
	major  = 1,
	middle = 4,
	minor  = 0,
	variety = B_APPV_FINAL,
	internal = 0,
	short_info = "HaikuRemind",
	long_info = "Natywny interfejs graficzny dla programu Remind w systemie Haiku OS"
};
resource(101, "BEOS:ICON") #'VICN' import "penguin.hvif";
RDEF

echo "==> 2. Kompilacja aplikacji ${APP_NAME}..."
rc -o HaikuRemind.rsrc HaikuRemind.rdef
make -j$(nproc)

BIN_PATH=$(ls objects.*/${APP_NAME} | head -n 1)
if [ ! -f "$BIN_PATH" ]; then
	echo "BLAD: Nie znaleziono skompilowanego pliku wykonywalnego!"
	exit 1
fi

xres -o "$BIN_PATH" HaikuRemind.rsrc
mimeset -f "$BIN_PATH"

echo "==> 3. Przygotowanie struktury pakietu .hpkg..."
rm -rf "$BUILD_DIR"
mkdir -p "${BUILD_DIR}/apps/${APP_NAME}"
mkdir -p "${BUILD_DIR}/data/deskbar/menu/Applications"
mkdir -p "${BUILD_DIR}/bin"
cp haikuremind-notify "${BUILD_DIR}/bin/haikuremind-notify"
chmod 755 "${BUILD_DIR}/bin/haikuremind-notify"
cp sort-rem "${BUILD_DIR}/bin/sort-rem"
chmod 755 "${BUILD_DIR}/bin/sort-rem"

cp "$BIN_PATH" "${BUILD_DIR}/apps/${APP_NAME}/${APP_NAME}"
chmod 755 "${BUILD_DIR}/apps/${APP_NAME}/${APP_NAME}"
xres -o "${BUILD_DIR}/apps/${APP_NAME}/${APP_NAME}" HaikuRemind.rsrc
mimeset -f "${BUILD_DIR}/apps/${APP_NAME}/${APP_NAME}"

ln -s "../../../../apps/${APP_NAME}/${APP_NAME}" "${BUILD_DIR}/data/deskbar/menu/Applications/${APP_NAME}"

cat << PKGINFO > "${BUILD_DIR}/.PackageInfo"
name			${PKG_NAME}
version			${VERSION}
architecture	${ARCH}
summary			"Natywny interfejs graficzny dla programu Remind w systemie Haiku OS"
description		"HaikuRemind to natywny klient C++/Haiku API dla programu Remind, oferujacy widok miesiaca, tygodnia i dnia, fazy ksiezyca, pelny edytor regul oraz powiadomienia systemowe."
packager		"Haiku User <user@haiku-os.org>"
vendor			"Haiku OS Community"
licenses {
	"MIT"
}
copyrights {
	"2026 Haiku OS Community"
}
provides {
	${PKG_NAME} = ${VERSION}
	app:${APP_NAME} = ${VERSION}
	cmd:haikuremind_notify = ${VERSION}
	cmd:sort_rem = ${VERSION}
}
requires {
	haiku
	cmd:remind
}
PKGINFO

echo "==> 4. Tworzenie paczki ${OUTPUT_HPKG}..."
rm -f "$OUTPUT_HPKG"
package create -C "$BUILD_DIR" "$OUTPUT_HPKG"
rm -rf "$BUILD_DIR"

echo "==> GOTOWE! Utworzono pakiet: ${OUTPUT_HPKG}"
echo "Aby zainstalowac w systemie, uruchom: pkgman install ./${OUTPUT_HPKG}"
