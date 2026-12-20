#!/bin/sh
# Issue 266: runs the Windows setup in a CrossOver bottle on the Mac and checks the install paths of the
# season databases box. Not a ctest case: it needs CrossOver and a bottle made for it.
#
# Usage: tests/packaging/installer_paths.sh <bottle> <work folder> <cm0102_recomp.exe>
#   <bottle>       a CrossOver bottle for this test only, for example made with
#                  cxbottle --bottle cm0102-setup-test --create --template win10_64
#   <work folder>  an empty folder for the small game folders and the setup programs
#   <program>      the Windows build of the program: the setup runs it to keep the player's files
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
#   5. uninstall: the files of the setup are gone
#   6. the stored choice: an unticked install writes SeasonDatabases 0 to the app key, and a later silent
#      install of the normal (ticked) setup takes it: no zip comes back, the old zips stay
#   7. a kept folder of 0.8.3 to 0.8.11 left by a setup that stopped part way: a zip that game\Seasons lacks goes back
#   8. a move that fails (a file in the way): the setup stops and changes nothing
#   9. update over 0.8.11 with files of the player's in game (tactics, training, a save, a database, a changed
#      shipped file), then uninstall and a new install: none of them is deleted or written over. A note names the
#      kept folder
#  10. a setup that stopped part way through the merge (files both in game and in "game being updated"): the next
#      setup has every file in game
#
# The app key is one for the whole bottle, so the script deletes the stored choice where a path needs a
# first install (a silent install with no stored choice installs the zips).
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
cp "$3" "$WORK/program.exe"
git -C "$REPO" show v0.8.11:packaging/windows/installer.nsi > "$WORK/installer-0.8.11.nsi"
git -C "$REPO" show v0.8.3:packaging/windows/installer.nsi > "$WORK/installer-0.8.3.nsi"

nsis() { # script game out [extra define]
    LC_ALL=en_US.UTF-8 makensis -V1 -INPUTCHARSET UTF8 -DVERSION=0.8.4 "-DEXE=$WORK/program.exe" "-DGAME_DIR=$2" \
        "-DOUT_FILE=$3" "-DLICENCES=$REPO/packaging/licences" ${4:+"$4"} "$1"
}
nsis "$WORK/installer-0.8.3.nsi" "$WORK/old" "$WORK/cm-old-setup.exe"
nsis "$WORK/installer-0.8.11.nsi" "$WORK/old" "$WORK/cm-0811-setup.exe"
nsis "$REPO/packaging/windows/installer.nsi" "$WORK/new" "$WORK/cm-new-setup.exe"
nsis "$REPO/packaging/windows/installer.nsi" "$WORK/new" "$WORK/cm-new-unticked-setup.exe" -DSEASONS_UNTICKED

run() { # setup exe, install folder under C:\
    "$CX/wine" --bottle "$BOTTLE" --wait-children "$1" /S "/D=C:\\$2" >/dev/null 2>&1
}
REG='HKLM\Software\CM0102BosmanEdition'
forget_choice() { "$CX/wine" --bottle "$BOTTLE" reg delete "$REG" /v SeasonDatabases /f >/dev/null 2>&1 || true; }
stored_choice() { "$CX/wine" --bottle "$BOTTLE" reg query "$REG" /v SeasonDatabases 2>/dev/null | tr -d '\r' |
                  awk '/SeasonDatabases/ {print $NF}'; }
uninstall() {
    "$CX/wine" --bottle "$BOTTLE" --wait-children "C:\\$1\\Uninstall.exe" /S "_?=C:\\$1" >/dev/null 2>&1
}
G() { echo "$DRIVE/$1/game"; }
has() { [ -f "$1" ] && [ "$(cat "$1")" = "$2" ]; }

# The test folders in the bottle. With _?= the uninstaller cannot delete itself, so Uninstall.exe stays.
clean() { for f in cm266a cm266b cm266c cm266d cm266e cm266f cm266g cm266h; do rm -rf "${DRIVE:?}/$f"; done; }
clean
forget_choice

run "$WORK/cm-new-setup.exe" cm266a
check "1 new install, ticked: zips and tables" \
    'has "$(G cm266a)/Seasons/Summer 2002.zip" new-2002 && has "$(G cm266a)/Seasons/Summer 2003.zip" new-2003 && has "$(G cm266a)/Seasons/rules.tsv" new'

check "1 new install, ticked: stored choice 1" '[ "$(stored_choice)" = 0x1 ]'

run "$WORK/cm-new-unticked-setup.exe" cm266b
check "2 new install, unticked: stored choice 0" '[ "$(stored_choice)" = 0x0 ]'
check "2 new install, unticked: tables, no zip" \
    'has "$(G cm266b)/Seasons/rules.tsv" new && has "$(G cm266b)/Data/x.dat" new && [ -z "$(ls "$(G cm266b)/Seasons" | grep zip)" ]'

run "$WORK/cm-old-setup.exe" cm266c
check "3a 0.8.3 install: old zips" 'has "$(G cm266c)/Seasons/Summer 2002.zip" old-2002'
run "$WORK/cm-new-unticked-setup.exe" cm266c
check "3 update over 0.8.3, unticked: old zips stay" \
    'has "$(G cm266c)/Seasons/Summer 2002.zip" old-2002 && has "$(G cm266c)/Seasons/Summer 2003.zip" old-2003'
check "3 update over 0.8.3, unticked: the rest of game is new, a file the new setup lacks stays" \
    'has "$(G cm266c)/cm0102.exe" new && has "$(G cm266c)/Seasons/rules.tsv" new && has "$(G cm266c)/Data/only-in-old.dat" old'
check "3 update over 0.8.3, unticked: no kept folder left" '[ ! -e "$DRIVE/cm266c/Seasons kept by setup" ]'
forget_choice    # path 4 stands for a player who ticks the box again
run "$WORK/cm-new-setup.exe" cm266c
check "4 update, ticked: new zips" \
    'has "$(G cm266c)/Seasons/Summer 2002.zip" new-2002 && has "$(G cm266c)/Seasons/Summer 2003.zip" new-2003'


# 6. The stored choice. Fresh unticked install, then the normal setup silently (as Update now runs it).
run "$WORK/cm-new-unticked-setup.exe" cm266d
run "$WORK/cm-new-setup.exe" cm266d
check "6a silent update, stored unticked, fresh: still no zip" \
    'has "$(G cm266d)/Data/x.dat" new && [ -z "$(ls "$(G cm266d)/Seasons" | grep zip)" ] && [ "$(stored_choice)" = 0x0 ]'
run "$WORK/cm-old-setup.exe" cm266d
check "6b 0.8.3 over it: old zips" 'has "$(G cm266d)/Seasons/Summer 2002.zip" old-2002'
run "$WORK/cm-new-unticked-setup.exe" cm266d
run "$WORK/cm-new-setup.exe" cm266d
check "6c silent update, stored unticked: the old zips stay, no new zip" \
    'has "$(G cm266d)/Seasons/Summer 2002.zip" old-2002 && has "$(G cm266d)/Seasons/Summer 2003.zip" old-2003 && has "$(G cm266d)/cm0102.exe" new'
check "6c silent update, stored unticked: choice stays 0, no kept folder" \
    '[ "$(stored_choice)" = 0x0 ] && [ ! -e "$DRIVE/cm266d/Seasons kept by setup" ]'

# 7. A kept folder of an earlier setup that stopped part way.
run "$WORK/cm-old-setup.exe" cm266e
K="$DRIVE/cm266e/Seasons kept by setup"
mkdir -p "$K"
echo stale-2002 > "$K/Summer 2002.zip"; echo stale-1999 > "$K/Summer 1999.zip"
run "$WORK/cm-new-unticked-setup.exe" cm266e
check "7 stale kept folder: game\\Seasons copies win, the stale-only zip goes back" \
    'has "$(G cm266e)/Seasons/Summer 2002.zip" old-2002 && has "$(G cm266e)/Seasons/Summer 1999.zip" stale-1999 && has "$(G cm266e)/cm0102.exe" new'

# 8. A move that fails: a file with the name of the folder that game moves to.
run "$WORK/cm-old-setup.exe" cm266f
echo block > "$DRIVE/cm266f/game being updated"
run "$WORK/cm-new-setup.exe" cm266f || true
check "8 failed move: the setup changed nothing" \
    'has "$(G cm266f)/cm0102.exe" old && has "$(G cm266f)/Data/only-in-old.dat" old && has "$(G cm266f)/Seasons/Summer 2002.zip" old-2002'
rm -f "$DRIVE/cm266f/game being updated"

# 9. The player's files over an update from 0.8.11.
run "$WORK/cm-0811-setup.exe" cm266g
P="$(G cm266g)"
mkdir -p "$P/tactics" "$P/training" "$P/Databases/Mine" "$P/Data"
mine() { echo mine > "$P/tactics/My 442.tct"; echo mine > "$P/training/hard.tsh"; echo mine > "$P/career.sav"
         echo mine > "$P/Databases/Mine/staff.dat"; echo patched > "$P/Data/x-old.dat"; echo patched > "$P/cm0102.exe"; }
mine
kept() { has "$P/tactics/My 442.tct" mine && has "$P/training/hard.tsh" mine && has "$P/career.sav" mine &&
         has "$P/Databases/Mine/staff.dat" mine && has "$P/Data/x-old.dat" patched; }
run "$WORK/cm-new-setup.exe" cm266g
K="$DRIVE/cm266g/files kept from before 0.8.4"
check "9a update over 0.8.11: the player's files are in game" 'kept'
check "9a update over 0.8.11: the game is new, the changed file is in the kept folder" \
    'has "$P/cm0102.exe" new && has "$K/cm0102.exe" patched && [ ! -e "$DRIVE/cm266g/game being updated" ]'
run "$WORK/cm-new-setup.exe" cm266g
check "9b a second install: the player's files stay" 'kept && has "$K/cm0102.exe" patched'
check "9b the note names the kept folder" 'grep -q "files kept from before 0.8.4" "$DRIVE/cm266g/Files kept by setup.txt"'
uninstall cm266g
check "9c uninstall: the files of the setup are gone, the player's stay" \
    'kept && [ ! -e "$P/cm0102.exe" ] && [ ! -e "$P/Seasons/rules.tsv" ] && has "$K/cm0102.exe" patched'
run "$WORK/cm-new-setup.exe" cm266g
check "9d a new install into that folder: the player's files stay" 'kept && has "$P/cm0102.exe" new'

# 10. The state of a merge that stopped: one file of the player's is back in game, one is not.
run "$WORK/cm-new-setup.exe" cm266h
mkdir -p "$(G cm266h)/tactics" "$DRIVE/cm266h/game being updated/tactics" "$DRIVE/cm266h/game being updated/Databases/Mine"
echo mine > "$(G cm266h)/tactics/moved.tct"
echo mine > "$DRIVE/cm266h/game being updated/tactics/left.tct"
echo mine > "$DRIVE/cm266h/game being updated/Databases/Mine/staff.dat"
run "$WORK/cm-new-setup.exe" cm266h
P="$(G cm266h)"
check "10 after a stopped merge: every file is in game, none aside" \
    'has "$P/tactics/moved.tct" mine && has "$P/tactics/left.tct" mine && has "$P/Databases/Mine/staff.dat" mine && has "$P/cm0102.exe" new && [ ! -e "$DRIVE/cm266h/game being updated" ] && [ ! -e "$DRIVE/cm266h/files kept from before 0.8.4" ]'

for f in cm266a cm266b cm266c cm266d cm266e cm266f; do uninstall $f; done
check "5 uninstall: the files of the setup are gone" \
    '( for f in cm266a cm266b cm266c cm266d cm266e cm266f; do [ ! -e "$DRIVE/$f/game/cm0102.exe" ] || exit 1; done )'

clean
echo "$FAILS check(s) failed"
[ "$FAILS" -eq 0 ]
