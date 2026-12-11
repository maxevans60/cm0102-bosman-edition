; The Windows installer of CM 01/02: Bosman Edition (NSIS 3, made on the Mac with makensis).
; packaging/windows/windows.cmake runs it with these defines:
;   VERSION   the project version, for example 0.1.0
;   EXE       the 64-bit cm0102_recomp.exe
;   GAME_DIR  the folder of the clean files (cm0102.exe, Data, Pictures and the rest)
;   OUT_FILE  the setup exe to write
;   ICON      optional: the original's ball icon (tools/icon/make_icons.py), for the setup exe
;
; Update now (game updates U4, src/recomp_rt/win/update_now_win.c) runs this installer with "/S /UPDATE": a silent
; install that waits until the old program has quit (and changes nothing when it does not), installs into the folder
; of the last install and then starts the game as the logged-in user. It starts the game only when the user who
; approved the permission prompt is the player: the player's user folder holds the mark of Update now.
;
; Layout: $INSTDIR holds the program and the uninstaller, $INSTDIR\game the clean files. The program
; finds the game folder beside itself. Saves go to %APPDATA%\cm0102. An update keeps them. The
; uninstaller never deletes them and never asks.
;
; Two parts on the components page (issue 266): the program and game files, which cannot be unticked, and
; the season databases (the zips in game\Seasons, about 330 MB), ticked by default and so in a silent
; install too. An update with the season databases unticked keeps the zips of the earlier install. The
; game unpacks a zip on the first pick of its season, and Choose Season marks a season with no zip as not
; installed (SEASONS_MISSING, src/recomp_rt/win/seasons_db.h). Each install writes the choice to the app key
; ("SeasonDatabases", 1 or 0). A silent install (Update now) takes the stored choice, so a player who unticked
; the box does not get the zips back at each update. A silent install with no stored choice installs them.

!ifndef VERSION
  !error "Give VERSION with -DVERSION=..."
!endif
!ifndef EXE
  !error "Give EXE with -DEXE=..."
!endif
!ifndef GAME_DIR
  !error "Give GAME_DIR with -DGAME_DIR=..."
!endif
!ifndef OUT_FILE
  !error "Give OUT_FILE with -DOUT_FILE=..."
!endif
!if "${GAME_DIR}" == ""
  !error "Set CM0102_GAME_DIR to the folder of the clean files"
!endif

Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true

!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!include "Sections.nsh"
!include "FileFunc.nsh"

!define PRODUCT "CM 01/02: Bosman Edition"
!define FILE_NAME "CM 01-02 Bosman Edition"
!define PROGRAM "${FILE_NAME}.exe"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102BosmanEdition"
!define APP_KEY "Software\CM0102BosmanEdition"
; The folder that holds the season zips of an earlier install during an update with the box unticked.
!define KEPT_SEASONS "Seasons kept by setup"

Name "${PRODUCT}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\${FILE_NAME}"
RequestExecutionLevel admin
BrandingText "${PRODUCT} ${VERSION}"

VIProductVersion "${VERSION}.0"
VIFileVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "${PRODUCT}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileDescription" "${PRODUCT} ${VERSION} Setup"
VIAddVersionKey /LANG=1033 "Comments" "An unofficial port of Championship Manager 01/02"
VIAddVersionKey /LANG=1033 "LegalCopyright" "An unofficial fan project"

!ifdef ICON
  !define MUI_ICON "${ICON}"
  !define MUI_UNICON "${ICON}"
!endif
!define MUI_ABORTWARNING
; The game starts through explorer.exe, so that it runs as the logged-in user and not as the
; elevated installer.
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_FUNCTION StartGame
!define MUI_FINISHPAGE_RUN_TEXT "Start the game"

Var Update     ; 1 with /UPDATE (Update now of the game)

!define MUI_COMPONENTSPAGE_NODESC
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckFolder
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!define MUI_FINISHPAGE_TEXT "${PRODUCT} is removed.$\r$\n$\r$\nYour saved games and settings stay in:$\r$\n$APPDATA\cm0102$\r$\n$\r$\nThe uninstaller does not delete them. Delete that folder yourself to remove them."
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

Function .onInit
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/UPDATE" $1
  ${IfNot} ${Errors}
  ${AndIf} ${Silent}
    StrCpy $Update 1
  ${EndIf}
  ${IfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "${PRODUCT} needs 64-bit Windows."
    Abort
  ${EndIf}
  SetRegView 64
  ; An upgrade goes to the folder of the earlier install, also when the player chose it. A folder
  ; given with /D= on the command line wins.
  ${If} $INSTDIR == "$PROGRAMFILES64\${FILE_NAME}"
    ReadRegStr $0 HKLM "${UNINSTALL_KEY}" "InstallLocation"
    ${If} $0 != ""
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
  ${If} ${Silent}
    Call TakeStoredSeasonChoice
  ${EndIf}
  ; Update now: nothing changes until the old program has quit. When it does not quit, stop here: the old version
  ; stays whole, and the game says at its next start that the update did not finish.
  ${If} $Update == 1
    Call WaitForGame
    ${If} $2 != 1
      SetErrorLevel 3
      Quit
    ${EndIf}
  ${EndIf}
FunctionEnd

Function StartGame
  Exec '"$WINDIR\explorer.exe" "$INSTDIR\${PROGRAM}"'
FunctionEnd

; Update now: the game quits once this installer runs. Wait up to 60 seconds until its program file can be
; written. $2 is 1 when it can (or there is none), else 0.
Function WaitForGame
  StrCpy $1 0
  StrCpy $2 0
  ${Do}
    ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
      StrCpy $2 1
      ${Break}
    ${EndIf}
    ClearErrors
    FileOpen $0 "$INSTDIR\${PROGRAM}" a
    ${IfNot} ${Errors}
      FileClose $0
      StrCpy $2 1
      ${Break}
    ${EndIf}
    IntOp $1 $1 + 1
    ${If} $1 >= 120
      ${Break}
    ${EndIf}
    Sleep 500
  ${Loop}
FunctionEnd

; After a silent install from Update now, the game starts again (spec Q663), but only for the player: when another
; user approved the permission prompt with an administrator account, the game would run as that user, with that
; user's saves. The player starts it then, and the game takes the mark from the player's folder.
Function .onInstSuccess
  ${If} $Update == 1
    SetShellVarContext current
    ${If} ${FileExists} "$APPDATA\cm0102\update\pending.txt"
      Call StartGame
    ${EndIf}
  ${EndIf}
FunctionEnd

; A folder with a "game" folder and no program of ours holds somebody else's files.
Function CheckFolder
  ${If} ${FileExists} "$INSTDIR\game"
  ${AndIfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
    MessageBox MB_OK|MB_ICONSTOP "This folder already holds a folder called $\"game$\". Choose another folder." /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "Program and game files" SEC_GAME
  SectionIn RO
  ; A silent install skips the folder page, so check here too.
  Call CheckFolder

  ; Only a folder of ours has a program in it. An update replaces the clean files as a whole, except
  ; the season zips when the season databases are unticked.
  ${If} ${FileExists} "$INSTDIR\${PROGRAM}"
    Call KeepSeasonZips
    RMDir /r "$INSTDIR\game"
  ${EndIf}
  SetOutPath "$INSTDIR"
  File "/oname=${PROGRAM}" "${EXE}"
  SetOutPath "$INSTDIR\game"
  File /r /x Seasons "${GAME_DIR}/*"
  ; The season tables (rules.tsv and the others) are part of every game, also without the zips.
  SetOutPath "$INSTDIR\game\Seasons"
  File /x *.zip "${GAME_DIR}/Seasons/*"
  ; The licences of the libraries in the program (packaging/licences).
  SetOutPath "$INSTDIR\licences"
  File "${LICENCES}\mbedtls-LICENSE.txt"
  SetOutPath "$INSTDIR"

  WriteUninstaller "$INSTDIR\Uninstall.exe"

  SetShellVarContext all
  CreateShortCut "$SMPROGRAMS\${FILE_NAME}.lnk" "$INSTDIR\${PROGRAM}" "" "$INSTDIR\${PROGRAM}" 0
  CreateShortCut "$DESKTOP\${FILE_NAME}.lnk" "$INSTDIR\${PROGRAM}" "" "$INSTDIR\${PROGRAM}" 0

  WriteRegStr HKLM "${APP_KEY}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "${PRODUCT}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "An unofficial fan project"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${PROGRAM}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

; SEASONS_UNTICKED (tests only, tests/packaging/installer_paths.sh): the box starts unticked, so that a
; silent install takes the unticked path.
!ifdef SEASONS_UNTICKED
Section /o "Season databases" SEC_SEASONS
!else
Section "Season databases" SEC_SEASONS
!endif
  SetOutPath "$INSTDIR\game\Seasons"
  File "${GAME_DIR}/Seasons/*.zip"
  SetOutPath "$INSTDIR"
SectionEnd

; Stores the season choice for the next silent install (TakeStoredSeasonChoice).
Section "-Store season choice"
  ${If} ${SectionIsSelected} ${SEC_SEASONS}
    WriteRegDWORD HKLM "${APP_KEY}" "SeasonDatabases" 1
  ${Else}
    WriteRegDWORD HKLM "${APP_KEY}" "SeasonDatabases" 0
  ${EndIf}
SectionEnd

; Puts back the season zips that KeepSeasonZips moved aside. A zip that the new install holds stays new, and
; its old copy goes. A zip that cannot be moved back stays in the kept folder, and the folder stays: the next
; setup puts it back (KeepSeasonZips reuses the folder). The folder goes only when it is empty.
Section "-Put back kept season zips"
  ${If} ${FileExists} "$INSTDIR\${KEPT_SEASONS}\*.*"
    CreateDirectory "$INSTDIR\game\Seasons"
    FindFirst $0 $1 "$INSTDIR\${KEPT_SEASONS}\*.zip"
    ${DoWhile} $1 != ""
      ${If} ${FileExists} "$INSTDIR\game\Seasons\$1"
        Delete "$INSTDIR\${KEPT_SEASONS}\$1"
      ${Else}
        Rename "$INSTDIR\${KEPT_SEASONS}\$1" "$INSTDIR\game\Seasons\$1"
      ${EndIf}
      FindNext $0 $1
    ${Loop}
    FindClose $0
    RMDir "$INSTDIR\${KEPT_SEASONS}"
  ${EndIf}
SectionEnd

; On an update with the season databases unticked, moves the season zips of the earlier install out of
; game\Seasons before game is removed. A move on one drive is quick and copies nothing.
; A kept folder from a setup that stopped part way holds zips of the earlier install: they stay and go back
; with the others. When a zip of game\Seasons is also in that folder, the copy in game\Seasons wins.
; When a move fails, every zip goes back to game\Seasons and the setup stops before it removes anything, so
; RMDir /r game never deletes a zip that was not moved.
Function KeepSeasonZips
  ${If} ${SectionIsSelected} ${SEC_SEASONS}
    Return
  ${EndIf}
  ${IfNot} ${FileExists} "$INSTDIR\game\Seasons\*.zip"
    Return
  ${EndIf}
  CreateDirectory "$INSTDIR\${KEPT_SEASONS}"
  StrCpy $2 1
  FindFirst $0 $1 "$INSTDIR\game\Seasons\*.zip"
  ${DoWhile} $1 != ""
    Delete "$INSTDIR\${KEPT_SEASONS}\$1"
    ClearErrors
    Rename "$INSTDIR\game\Seasons\$1" "$INSTDIR\${KEPT_SEASONS}\$1"
    ${If} ${Errors}
    ${OrIf} ${FileExists} "$INSTDIR\game\Seasons\$1"
    ${OrIfNot} ${FileExists} "$INSTDIR\${KEPT_SEASONS}\$1"
      StrCpy $2 0
      StrCpy $3 $1
      ${Break}
    ${EndIf}
    FindNext $0 $1
  ${Loop}
  FindClose $0
  ${If} $2 == 1
    Return
  ${EndIf}
  ; A move failed: put every kept zip back and stop. The earlier install stays whole.
  FindFirst $0 $1 "$INSTDIR\${KEPT_SEASONS}\*.zip"
  ${DoWhile} $1 != ""
    ${IfNot} ${FileExists} "$INSTDIR\game\Seasons\$1"
      Rename "$INSTDIR\${KEPT_SEASONS}\$1" "$INSTDIR\game\Seasons\$1"
    ${EndIf}
    FindNext $0 $1
  ${Loop}
  FindClose $0
  RMDir "$INSTDIR\${KEPT_SEASONS}"
  MessageBox MB_OK|MB_ICONSTOP "Setup could not keep the season databases of the earlier install ($3). Nothing is changed. Close any program that uses the game folder and run the setup again." /SD IDOK
  SetErrorLevel 2
  Abort
FunctionEnd

; A silent install takes the season choice of the last install (the app key). With no stored choice, or a
; stored 1, the box stays ticked.
Function TakeStoredSeasonChoice
  ClearErrors
  ReadRegDWORD $0 HKLM "${APP_KEY}" "SeasonDatabases"
  ${IfNot} ${Errors}
  ${AndIf} $0 == 0
    !insertmacro UnselectSection ${SEC_SEASONS}
  ${EndIf}
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  Delete "$SMPROGRAMS\${FILE_NAME}.lnk"
  Delete "$DESKTOP\${FILE_NAME}.lnk"

  Delete "$INSTDIR\${PROGRAM}"
  RMDir /r "$INSTDIR\game"
  RMDir /r "$INSTDIR\licences"
  RMDir /r "$INSTDIR\${KEPT_SEASONS}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  DeleteRegKey HKLM "${UNINSTALL_KEY}"
  DeleteRegKey HKLM "${APP_KEY}"

  ; The saves in $APPDATA\cm0102 stay. The last page says where they are.
  SetShellVarContext current

  ; The cm0102:// link of invite links (0.7.0). The game writes it for the user who plays (host/link.c). Remove it
  ; when it starts this copy of the game: a link of another copy stays.
  ReadRegStr $0 HKCU "Software\Classes\cm0102\shell\open\command" ""
  ${If} $0 == '"$INSTDIR\${PROGRAM}" "%1"'
    DeleteRegKey HKCU "Software\Classes\cm0102"
  ${EndIf}
SectionEnd
