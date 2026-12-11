#!/bin/sh
# Issue 266: runs the Windows setup in a CrossOver bottle on the Mac and checks the install paths of the
# season databases box. Not a ctest case: it needs CrossOver and a bottle made for it.
#
# Usage: tests/packaging/installer_paths.sh <bottle> <work folder>
#   <bottle>       a CrossOver bottle for this test only, for example made with
#                  cxbottle --bottle cm0102-setup-test --create --template win10_64
#   <work folder>  an empty folder for the small game folders and the setup programs
#
# The game folders are small stand-ins: a few files and two season zips. The setup of 0.8.3 comes from
# git (tag v0.8.3). The unticked setup is made with -DSEASONS_UNTICKED, which starts the box unticked,
# so that a silent install (/S) takes that path.
#
# Paths checked:
#   1. new install, ticked: the zips and the season tables are there
#   2. new install, unticked: the season tables are there, no zip
#   3. update over 0.8.3, unticked: the zips of 0.8.3 stay, the rest of game is new, no kept folder is left
#   4. update over that, ticked: the new zips replace the old ones
#   5. uninstall: the install folder is gone
set -eu
BOTTLE="$1"
WORK="$2"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
CX=/Applications/CrossOver.app/Contents/SharedSupport/CrossOver/bin
DRIVE="$HOME/Library/Application Support/CrossOver/Bottles/$BOTTLE/drive_c"
[ -d "$DRIVE" ] || { echo "no bottle $BOTTLE" >&2; exit 1; }
FAILS=0
check() { if eval "$2"; then echo "ok    $1"; else echo "FAIL  $1"; FAILS=$((FAILS + 1)); fi; }

mkdir -p "$WORK/old/Data" "$WORK/old/Seasons" "$WORK/new/Data" "$WORK/new/Seasons"
echo old > "$WORK/old/cm0102.exe"; echo old > "$WORK/old/Data/only-in-old.dat"
echo old > "$WORK/old/Seasons/rules.tsv"
echo old-2002 > "$WORK/old/Seasons/Summer 2002.zip"; echo old-2003 > "$WORK/old/Seasons/Summer 2003.zip"
echo new > "$WORK/new/cm0102.exe"; echo new > "$WORK/new/Data/x.dat"
echo new > "$WORK/new/Seasons/rules.tsv"
echo new-2002 > "$WORK/new/Seasons/Summer 2002.zip"; echo new-2003 > "$WORK/new/Seasons/Summer 2003.zip"
echo program > "$WORK/program.exe"
git -C "$REPO" show v0.8.3:packaging/windows/installer.nsi > "$WORK/installer-0.8.3.nsi"

nsis() { # script game out [extra define]
    LC_ALL=en_US.UTF-8 makensis -V1 -INPUTCHARSET UTF8 -DVERSION=0.8.4 "-DEXE=$WORK/program.exe" "-DGAME_DIR=$2" \
        "-DOUT_FILE=$3" "-DLICENCES=$REPO/packaging/licences" ${4:+"$4"} "$1"
}
nsis "$WORK/installer-0.8.3.nsi" "$WORK/old" "$WORK/cm-old-setup.exe"
nsis "$REPO/packaging/windows/installer.nsi" "$WORK/new" "$WORK/cm-new-setup.exe"
nsis "$REPO/packaging/windows/installer.nsi" "$WORK/new" "$WORK/cm-new-unticked-setup.exe" -DSEASONS_UNTICKED

run() { # setup exe, install folder under C:\
    "$CX/wine" --bottle "$BOTTLE" --wait-children "$1" /S "/D=C:\\$2" >/dev/null 2>&1
}
uninstall() {
    "$CX/wine" --bottle "$BOTTLE" --wait-children "C:\\$1\\Uninstall.exe" /S "_?=C:\\$1" >/dev/null 2>&1
}
G() { echo "$DRIVE/$1/game"; }
has() { [ -f "$1" ] && [ "$(cat "$1")" = "$2" ]; }

# The test folders in the bottle. With _?= the uninstaller cannot delete itself, so Uninstall.exe stays.
clean() { for f in cm266a cm266b cm266c; do rm -rf "${DRIVE:?}/$f"; done; }
clean

run "$WORK/cm-new-setup.exe" cm266a
check "1 new install, ticked: zips and tables" \
    'has "$(G cm266a)/Seasons/Summer 2002.zip" new-2002 && has "$(G cm266a)/Seasons/Summer 2003.zip" new-2003 && has "$(G cm266a)/Seasons/rules.tsv" new'

run "$WORK/cm-new-unticked-setup.exe" cm266b
check "2 new install, unticked: tables, no zip" \
    'has "$(G cm266b)/Seasons/rules.tsv" new && has "$(G cm266b)/Data/x.dat" new && [ -z "$(ls "$(G cm266b)/Seasons" | grep zip)" ]'

run "$WORK/cm-old-setup.exe" cm266c
check "3a 0.8.3 install: old zips" 'has "$(G cm266c)/Seasons/Summer 2002.zip" old-2002'
run "$WORK/cm-new-unticked-setup.exe" cm266c
check "3 update over 0.8.3, unticked: old zips stay" \
    'has "$(G cm266c)/Seasons/Summer 2002.zip" old-2002 && has "$(G cm266c)/Seasons/Summer 2003.zip" old-2003'
check "3 update over 0.8.3, unticked: the rest of game is new" \
    'has "$(G cm266c)/cm0102.exe" new && has "$(G cm266c)/Seasons/rules.tsv" new && [ ! -e "$(G cm266c)/Data/only-in-old.dat" ]'
check "3 update over 0.8.3, unticked: no kept folder left" '[ ! -e "$DRIVE/cm266c/Seasons kept by setup" ]'
run "$WORK/cm-new-setup.exe" cm266c
check "4 update, ticked: new zips" \
    'has "$(G cm266c)/Seasons/Summer 2002.zip" new-2002 && has "$(G cm266c)/Seasons/Summer 2003.zip" new-2003'

for f in cm266a cm266b cm266c; do uninstall $f; done
check "5 uninstall: folders gone" '[ ! -e "$DRIVE/cm266a/game" ] && [ ! -e "$DRIVE/cm266b/game" ] && [ ! -e "$DRIVE/cm266c/game" ]'

clean
echo "$FAILS check(s) failed"
[ "$FAILS" -eq 0 ]
