; Zero Hour Friends Build installer.
;
; Replaces Game.dat and Generals.exe of an installed copy of Zero Hour with one
; community-built executable, keeps the originals as *.104, and can undo it.
; Ships no EA files and never touches license data.
;
; Build with build-installer.ps1, which supplies these defines:
;   EXE_SOURCE, EXE_SHA256 (upper case), CHECK_CODE, VERSION_NAME, FILE_VERSION,
;   SOURCE_TEXT, LICENSE_SOURCE, OUTFILE
;   TEST (optional): runs without admin and uses HKCU test keys only.
;
; Design and safety rules: DESIGN.md.

Unicode true
ManifestDPIAware true
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!define APP_NAME     "Zero Hour Friends Build"
!define SUBDIR       "ZHFriendsBuild"
!define UNINST_NAME  "ZHFriendsBuild"
!define GAME_KEY_REL "Electronic Arts\EA Games\Command and Conquer Generals Zero Hour"

!ifdef TEST
  !define ROOT       HKCU
  !define SOFT       "Software\ZHInstallerTest\Software"
  !define TEST_KEY   "Software\ZHInstallerTest"
  RequestExecutionLevel user
!else
  !define ROOT       HKLM
  !define SOFT       "SOFTWARE"
  RequestExecutionLevel admin
!endif
!define UNINST_KEY "${SOFT}\Microsoft\Windows\CurrentVersion\Uninstall\${UNINST_NAME}"

; Exit codes (see README.md)
!define EXIT_NOT_ZH       10
!define EXIT_LOCKED       11
!define EXIT_FAILED       12
!define EXIT_OTHER_FOLDER 13
!define EXIT_PAYLOAD      14
!define EXIT_PARTIAL      15
!define EXIT_ROLLBACK     16

Name "${APP_NAME}"
OutFile "${OUTFILE}"
InstallDir ""
AllowRootDirInstall false
BrandingText "Unofficial community build - ${VERSION_NAME}"

VIProductVersion "${FILE_VERSION}"
VIFileVersion    "${FILE_VERSION}"
VIAddVersionKey /LANG=1033 "ProductName"     "${APP_NAME} installer (unofficial)"
VIAddVersionKey /LANG=1033 "FileDescription" "${APP_NAME} setup"
VIAddVersionKey /LANG=1033 "CompanyName"     "Unofficial community build"
VIAddVersionKey /LANG=1033 "LegalCopyright"  "GPL-3.0-or-later. Not made or endorsed by Electronic Arts."
VIAddVersionKey /LANG=1033 "FileVersion"     "${FILE_VERSION}"
VIAddVersionKey /LANG=1033 "ProductVersion"  "${VERSION_NAME}"

Var GameDir
Var Failed

; ---------------------------------------------------------------- pages
!define MUI_ABORTWARNING

!define MUI_PAGE_HEADER_TEXT "Install ${APP_NAME}"
!define MUI_PAGE_HEADER_SUBTEXT "You need your own copy of Zero Hour."
!define MUI_DIRECTORYPAGE_TEXT_TOP "This is your Zero Hour folder. Run GenPatcher first. Close the game. Then click Install.$\r$\n$\r$\nIf the Install button is grey, click Browse and pick the Zero Hour folder."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Zero Hour folder"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Done"
!define MUI_FINISHPAGE_TEXT "Version: ${VERSION_NAME}$\r$\n$\r$\nCheck code: ${CHECK_CODE}$\r$\n$\r$\nAll friends must see the same check code.$\r$\n$\r$\nStart the game the same way as before.$\r$\n$\r$\nTo undo: Windows Settings, Apps, ${APP_NAME}, Uninstall."
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; ---------------------------------------------------------------- shared functions
; NSIS needs separate installer and uninstaller copies of every function.
!macro SharedFunctions un

; in: stack path. out: stack SHA-256 as upper-case hex, "" on error.
Function ${un}Sha256
  Exch $0
  Push $1
  Push $2
  Push $3
  Push $4
  Push $5
  Push $6
  Push $7
  Push $8
  StrCpy $8 ""
  System::Call 'advapi32::CryptAcquireContext(*p .r1, p 0, p 0, i 24, i 0xF0000000) i .r6'
  ${If} $6 <> 0
    System::Call 'advapi32::CryptCreateHash(p r1, i 0x800c, p 0, i 0, *p .r2) i .r6'
    ${If} $6 <> 0
      ClearErrors
      FileOpen $3 $0 r
      ${IfNot} ${Errors}
        System::Alloc 65536
        Pop $4
        ${Do}
          System::Call 'kernel32::ReadFile(p r3, p r4, i 65536, *i .r5, p 0) i .r6'
          ${If} $6 = 0
          ${OrIf} $5 = 0
            ${ExitDo}
          ${EndIf}
          System::Call 'advapi32::CryptHashData(p r2, p r4, i r5, i 0)'
        ${Loop}
        ; a failed read must not produce a hash of half a file
        ${If} $6 <> 0
          System::Call 'advapi32::CryptGetHashParam(p r2, i 2, p r4, *i 32, i 0) i .r6'
          ${If} $6 <> 0
            ${For} $5 0 31
              IntOp $6 $4 + $5
              System::Call '*$6(&i1 .r7)'
              IntOp $7 $7 & 0xFF
              IntFmt $7 "%02X" $7
              StrCpy $8 "$8$7"
            ${Next}
          ${EndIf}
        ${EndIf}
        System::Free $4
        FileClose $3
      ${EndIf}
      System::Call 'advapi32::CryptDestroyHash(p r2)'
    ${EndIf}
    System::Call 'advapi32::CryptReleaseContext(p r1, i 0)'
  ${EndIf}
  StrCpy $0 $8
  Pop $8
  Pop $7
  Pop $6
  Pop $5
  Pop $4
  Pop $3
  Pop $2
  Pop $1
  Exch $0
FunctionEnd

; in: stack file. out: stack "1" if it cannot be opened for writing (game running).
; A running program's file refuses write access, so this detects an open game.
Function ${un}IsLocked
  Exch $0
  Push $1
  Push $2
  Push $3
  StrCpy $3 "0"
  ${If} ${FileExists} "$0"
    System::Call 'kernel32::GetFileAttributes(t r0) i .r2'
    IntOp $1 $2 & 1
    ${If} $1 <> 0
      IntOp $1 $2 & 0xFFFFFFFE
      System::Call 'kernel32::SetFileAttributes(t r0, i r1)'
    ${EndIf}
    System::Call 'kernel32::CreateFile(t r0, i 0xC0000000, i 0, p 0, i 3, i 0x80, p 0) p .r1'
    ${If} $1 = -1
      StrCpy $3 "1"
      System::Call 'kernel32::SetFileAttributes(t r0, i r2)'
    ${Else}
      System::Call 'kernel32::CloseHandle(p r1)'
    ${EndIf}
  ${EndIf}
  StrCpy $0 $3
  Pop $3
  Pop $2
  Pop $1
  Exch $0
FunctionEnd

; Waits for the game to be closed. Exits with EXIT_LOCKED if the user gives up.
Function ${un}RequireClosed
  Push $0
  Push $1
  ${Do}
    Push "$GameDir\Game.dat"
    Call ${un}IsLocked
    Pop $0
    Push "$GameDir\Generals.exe"
    Call ${un}IsLocked
    Pop $1
    ${If} "$0$1" == "00"
      ${ExitDo}
    ${EndIf}
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "The game is still open.$\r$\n$\r$\nClose Zero Hour and its launcher. Then click Retry." /SD IDCANCEL IDRETRY +3
    SetErrorLevel ${EXIT_LOCKED}
    Abort "The game is open. Nothing was changed."
  ${Loop}
  Pop $1
  Pop $0
FunctionEnd

; Puts a game folder back in order after a run that was cut off (power loss).
Function ${un}Recover
  !insertmacro RecoverFile "Game.dat"
  !insertmacro RecoverFile "Generals.exe"
FunctionEnd

!macroend

!macro RecoverFile NAME
  ${If} ${FileExists} "$GameDir\${NAME}.zhold"
    ${If} ${FileExists} "$GameDir\${NAME}"
      Delete "$GameDir\${NAME}.zhold"
    ${Else}
      Rename "$GameDir\${NAME}.zhold" "$GameDir\${NAME}"
    ${EndIf}
  ${EndIf}
  Delete "$GameDir\${NAME}.zhnew"
  Delete "$GameDir\${NAME}.104.zhtmp"
!macroend

!insertmacro SharedFunctions ""
!insertmacro SharedFunctions "un."

; ---------------------------------------------------------------- installer only

; in: stack folder. out: stack "1" if it is a Zero Hour folder, else "0".
; INIZH.big exists only in Zero Hour, so the base Generals folder is rejected.
Function IsZeroHour
  Exch $0
  Push $1
  StrCpy $1 "0"
  ${If} $0 != ""
  ${AndIf} ${FileExists} "$0\INIZH.big"
    ${If} ${FileExists} "$0\Game.dat"
    ${OrIf} ${FileExists} "$0\Generals.exe"
    ${OrIf} ${FileExists} "$0\Game.dat.104"
    ${OrIf} ${FileExists} "$0\Generals.exe.104"
      StrCpy $1 "1"
    ${EndIf}
  ${EndIf}
  StrCpy $0 $1
  Pop $1
  Exch $0
FunctionEnd

; in: stack file. out: stack "1" if its version info names TheSuperHackers,
; i.e. it is already a community build and must never be saved as an original.
Function IsCommunityBuild
  Exch $0
  Push $1
  Push $2
  Push $3
  Push $4
  Push $5
  Push $6
  Push $7
  StrCpy $7 "0"
  System::Call 'version::GetFileVersionInfoSize(t r0, p 0) i .r1'
  ${If} $1 > 0
    System::Alloc $1
    Pop $2
    System::Call 'version::GetFileVersionInfo(t r0, i 0, i r1, p r2) i .r3'
    ${If} $3 <> 0
      System::Call 'version::VerQueryValue(p r2, t "\VarFileInfo\Translation", *p .r3, *i .r4) i .r5'
      ${If} $5 <> 0
      ${AndIf} $4 >= 4
        System::Call '*$3(&i2 .r5, &i2 .r6)'
        IntOp $5 $5 & 0xFFFF
        IntOp $6 $6 & 0xFFFF
        IntFmt $5 "%04x" $5
        IntFmt $6 "%04x" $6
        System::Call 'version::VerQueryValue(p r2, t "\StringFileInfo\$5$6\CompanyName", *p .r3, *i .r4) i .r5'
        ${If} $5 <> 0
          System::Call 'kernel32::lstrcpyn(t .r6, p r3, i 64)'
          ${If} $6 == "TheSuperHackers"
            StrCpy $7 "1"
          ${EndIf}
        ${EndIf}
      ${EndIf}
    ${EndIf}
    System::Free $2
  ${EndIf}
  StrCpy $0 $7
  Pop $7
  Pop $6
  Pop $5
  Pop $4
  Pop $3
  Pop $2
  Pop $1
  Exch $0
FunctionEnd

; Sets $INSTDIR to the candidate on the stack if it is Zero Hour and $INSTDIR is still empty.
Function TryFolder
  Exch $0
  Push $1
  ${If} $INSTDIR == ""
    Push $0
    Call IsZeroHour
    Pop $1
    ${If} $1 == "1"
      ; normalise "C:\x\" to "C:\x"
      StrCpy $1 $0 "" -1
      ${If} $1 == "\"
        StrCpy $0 $0 -1
      ${EndIf}
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
  Pop $1
  Pop $0
FunctionEnd

!macro TryPath PATH
  Push "${PATH}"
  Call TryFolder
!macroend

!macro TryReg KEY VALUE SUFFIX
  ClearErrors
  ReadRegStr $0 ${ROOT} "${KEY}" "${VALUE}"
  ${If} $0 != ""
    Push "$0${SUFFIX}"
    Call TryFolder
  ${EndIf}
!macroend

Function FindGame
  ; 1. where we installed before
  !insertmacro TryReg "${UNINST_KEY}" "InstallLocation" ""
  ; 2. the key the game itself reads (32-bit view). Checked on the author's PC.
  !insertmacro TryReg "${SOFT}\${GAME_KEY_REL}" "InstallPath" ""

  ; Everything below is a fallback. $1 = Program Files, $2 = Program Files (x86).
  !ifdef TEST
    ReadRegStr $1 HKCU "${TEST_KEY}" "ProgramFiles64"
    ReadRegStr $2 HKCU "${TEST_KEY}" "ProgramFiles32"
  !else
    StrCpy $1 $PROGRAMFILES64
    StrCpy $2 $PROGRAMFILES32
  !endif
  ${If} $1 != ""
    ; EA App layout, checked on the author's PC
    !insertmacro TryPath "$1\EA Games\Command and Conquer Generals Zero Hour\Command and Conquer Generals Zero Hour"
    ; NOT VERIFIED: other EA App layout
    !insertmacro TryPath "$1\EA Games\Command and Conquer Generals Zero Hour"
  ${EndIf}
  ; NOT VERIFIED: Steam (app 2732960). No Steam copy was available for testing.
  !insertmacro TryReg "${SOFT}\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 2732960" "InstallLocation" ""
  ReadRegStr $3 ${ROOT} "${SOFT}\Valve\Steam" "InstallPath"
  ${If} $3 != ""
    !insertmacro TryPath "$3\steamapps\common\Command & Conquer Generals - Zero Hour"
    !insertmacro TryPath "$3\steamapps\common\Command and Conquer Generals Zero Hour"
  ${EndIf}
  ${If} $2 != ""
    !insertmacro TryPath "$2\Steam\steamapps\common\Command & Conquer Generals - Zero Hour"
    !insertmacro TryPath "$2\Steam\steamapps\common\Command and Conquer Generals Zero Hour"
  ${EndIf}
FunctionEnd

Function .onInit
  SetRegView 32
  System::Call 'kernel32::CreateMutex(p 0, i 0, t "ZHFriendsBuildSetup") p .r1 ?e'
  Pop $0
  ${If} $0 = 183
    MessageBox MB_OK|MB_ICONEXCLAMATION "The installer is already open." /SD IDOK
    Abort
  ${EndIf}
  ${If} $INSTDIR == ""   ; not given with /D=
    Call FindGame
  ${EndIf}
FunctionEnd

Function .onVerifyInstDir
  Push $0
  Push $INSTDIR
  Call IsZeroHour
  Pop $0
  ${If} $0 != "1"
    Pop $0
    Abort
  ${EndIf}
  Pop $0
FunctionEnd

; Decides what to remember about one original file and makes the backup.
; Sets ${STATE}: backup-made  we created NAME.104
;                backup-found NAME.104 was there already
;                absent       the file did not exist
;                none         already a community build, nothing to back up
; Sets ${MADE} to "1" if this run created the .104 (so rollback can remove it).
!macro Backup NAME STATE MADE
  StrCpy ${MADE} "0"
  ReadINIStr $1 "$GameDir\${SUBDIR}\state.ini" "${NAME}" "Original"
  ReadINIStr $2 "$GameDir\${SUBDIR}\state.ini" "${NAME}" "InstalledSha256"
  StrCpy $3 ""
  ${If} ${FileExists} "$GameDir\${NAME}"
    Push "$GameDir\${NAME}"
    Call Sha256
    Pop $3
    ${If} $3 == ""
      Goto fail
    ${EndIf}
  ${EndIf}
  StrCpy $4 "0"   ; "1" = the current file is ours or another community build
  ${If} $3 != ""
    ${If} $3 == "${EXE_SHA256}"
    ${OrIf} $3 == $2
      StrCpy $4 "1"
    ${Else}
      Push "$GameDir\${NAME}"
      Call IsCommunityBuild
      Pop $4
    ${EndIf}
  ${EndIf}

  ${If} ${FileExists} "$GameDir\${NAME}.104"
    ${If} $1 == "backup-made"
      StrCpy ${STATE} "backup-made"
    ${Else}
      StrCpy ${STATE} "backup-found"
    ${EndIf}
    ; The existing backup is never overwritten. A different, unknown file in
    ; place (e.g. restored by GenPatcher) would be lost, so keep a copy of it.
    ${If} $3 != ""
    ${AndIf} $4 == "0"
      Push "$GameDir\${NAME}.104"
      Call Sha256
      Pop $5
      ${If} $3 != $5
        StrCpy $5 $3 8
        ${IfNot} ${FileExists} "$GameDir\${NAME}.zh-saved-$5"
          ClearErrors
          CopyFiles /SILENT "$GameDir\${NAME}" "$GameDir\${NAME}.zh-saved-$5"
          IfErrors fail
          DetailPrint "Kept a copy: ${NAME}.zh-saved-$5"
        ${EndIf}
      ${EndIf}
    ${EndIf}
  ${ElseIf} $3 == ""
    StrCpy ${STATE} "absent"
  ${ElseIf} $4 == "1"
    ${If} $1 == "absent"
      StrCpy ${STATE} "absent"
    ${Else}
      StrCpy ${STATE} "none"
    ${EndIf}
  ${Else}
    ; copy under a temporary name first, so a .104 is always complete
    ClearErrors
    CopyFiles /SILENT "$GameDir\${NAME}" "$GameDir\${NAME}.104.zhtmp"
    IfErrors fail
    Push "$GameDir\${NAME}.104.zhtmp"
    Call Sha256
    Pop $5
    ${If} $5 != $3
      Goto fail
    ${EndIf}
    ClearErrors
    Rename "$GameDir\${NAME}.104.zhtmp" "$GameDir\${NAME}.104"
    IfErrors fail
    StrCpy ${MADE} "1"
    StrCpy ${STATE} "backup-made"
  ${EndIf}
!macroend

!macro Stage NAME
  ClearErrors
  CopyFiles /SILENT "$PLUGINSDIR\payload.exe" "$GameDir\${NAME}.zhnew"
  IfErrors fail
  Push "$GameDir\${NAME}.zhnew"
  Call Sha256
  Pop $0
  ${If} $0 != "${EXE_SHA256}"
    Goto fail
  ${EndIf}
!macroend

; SWAPPED: "1" once the new file is in place; HAD: "1" if an old file was moved aside.
!macro Swap NAME SWAPPED HAD
  ${If} ${FileExists} "$GameDir\${NAME}"
    ClearErrors
    Rename "$GameDir\${NAME}" "$GameDir\${NAME}.zhold"
    IfErrors fail
    StrCpy ${HAD} "1"
  ${EndIf}
  ClearErrors
  Rename "$GameDir\${NAME}.zhnew" "$GameDir\${NAME}"
  IfErrors fail
  StrCpy ${SWAPPED} "1"
!macroend

!macro Rollback NAME SWAPPED HAD MADE
  ${If} ${SWAPPED} == "1"
    ClearErrors
    Delete "$GameDir\${NAME}"
    IfErrors 0 +2
      StrCpy $Failed "1"
  ${EndIf}
  ${If} ${HAD} == "1"
    ClearErrors
    Rename "$GameDir\${NAME}.zhold" "$GameDir\${NAME}"
    IfErrors 0 +2
      StrCpy $Failed "1"
  ${EndIf}
  Delete "$GameDir\${NAME}.zhnew"
  Delete "$GameDir\${NAME}.104.zhtmp"
  ${If} ${MADE} == "1"
  ${AndIf} $Failed != "1"
    Delete "$GameDir\${NAME}.104"
  ${EndIf}
!macroend

; Test builds can force a failure at a named step: setup.exe /S /FAILAT=swap2
!macro FailPoint STEP
  !ifdef TEST
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/FAILAT=" $1
    ${If} $1 == "${STEP}"
      DetailPrint "Test failure at ${STEP}"
      Goto fail
    ${EndIf}
  !endif
!macroend

Section "Install"
  SetRegView 32
  StrCpy $GameDir $INSTDIR
  StrCpy $Failed "0"

  Push $GameDir
  Call IsZeroHour
  Pop $0
  ${If} $0 != "1"
    MessageBox MB_OK|MB_ICONSTOP "This is not a Zero Hour folder:$\r$\n$GameDir$\r$\n$\r$\nNothing was changed." /SD IDOK
    SetErrorLevel ${EXIT_NOT_ZH}
    Abort "Not a Zero Hour folder. Nothing was changed."
  ${EndIf}
  !ifdef TEST
    ; a test build must never write to a real program folder
    StrLen $0 "$PROGRAMFILES64\"
    StrCpy $1 "$GameDir\" $0
    StrLen $0 "$PROGRAMFILES32\"
    StrCpy $2 "$GameDir\" $0
    ${If} $1 == "$PROGRAMFILES64\"
    ${OrIf} $2 == "$PROGRAMFILES32\"
      SetErrorLevel ${EXIT_NOT_ZH}
      Abort "Test build refuses real program folders."
    ${EndIf}
  !endif

  ; There is one Windows Apps entry, so only one game folder at a time.
  ReadRegStr $0 ${ROOT} "${UNINST_KEY}" "InstallLocation"
  ${If} $0 != ""
  ${AndIf} $0 != $GameDir
  ${AndIf} ${FileExists} "$0\${SUBDIR}\state.ini"
    MessageBox MB_OK|MB_ICONSTOP "Already installed in another folder:$\r$\n$0$\r$\n$\r$\nUninstall it first." /SD IDOK
    SetErrorLevel ${EXIT_OTHER_FOLDER}
    Abort "Already installed in another folder."
  ${EndIf}

  Call RequireClosed

  InitPluginsDir
  File "/oname=$PLUGINSDIR\payload.exe" "${EXE_SOURCE}"
  Push "$PLUGINSDIR\payload.exe"
  Call Sha256
  Pop $0
  ${If} $0 != "${EXE_SHA256}"
    MessageBox MB_OK|MB_ICONSTOP "The installer is damaged. Download it again.$\r$\nNothing was changed." /SD IDOK
    SetErrorLevel ${EXIT_PAYLOAD}
    Abort "Installer damaged."
  ${EndIf}

  Call Recover

  ; $R0/$R1 state, $R2/$R3 backup made, $R4/$R5 swapped, $R6/$R7 old file moved
  StrCpy $R4 "0"
  StrCpy $R5 "0"
  StrCpy $R6 "0"
  StrCpy $R7 "0"
  StrCpy $R2 "0"
  StrCpy $R3 "0"
  StrCpy $R8 "0"  ; "1" = our folder existed before this run

  ${If} ${FileExists} "$GameDir\${SUBDIR}\state.ini"
    StrCpy $R8 "1"
  ${EndIf}

  DetailPrint "Copying new files..."
  !insertmacro Stage "Game.dat"
  !insertmacro Stage "Generals.exe"
  !insertmacro FailPoint "staged"

  DetailPrint "Backing up the original files..."
  !insertmacro Backup "Game.dat" $R0 $R2
  !insertmacro Backup "Generals.exe" $R1 $R3
  !insertmacro FailPoint "backup"

  DetailPrint "Installing..."
  !insertmacro Swap "Game.dat" $R4 $R6
  !insertmacro FailPoint "swap2"
  !insertmacro Swap "Generals.exe" $R5 $R7
  !insertmacro FailPoint "swapped"

  ; our own files, then the Windows Apps entry
  ClearErrors
  CreateDirectory "$GameDir\${SUBDIR}"
  SetOutPath "$GameDir\${SUBDIR}"
  SetOverwrite on
  File "/oname=LICENSE.txt" "${LICENSE_SOURCE}"
  FileOpen $0 "$GameDir\${SUBDIR}\version.txt" w
  FileWrite $0 "${APP_NAME} (unofficial)$\r$\nVersion: ${VERSION_NAME}$\r$\nCheck code: ${CHECK_CODE}$\r$\nSHA-256: ${EXE_SHA256}$\r$\nLicense: GPL-3.0-or-later, see LICENSE.txt$\r$\nSource code: ${SOURCE_TEXT}$\r$\n"
  FileClose $0
  WriteUninstaller "$GameDir\${SUBDIR}\uninstall.exe"
  IfErrors fail
  SetOutPath $PLUGINSDIR   ; do not keep a handle on the game folder

  WriteINIStr "$GameDir\${SUBDIR}\state.ini" "Game.dat" "Original" $R0
  WriteINIStr "$GameDir\${SUBDIR}\state.ini" "Game.dat" "InstalledSha256" "${EXE_SHA256}"
  WriteINIStr "$GameDir\${SUBDIR}\state.ini" "Generals.exe" "Original" $R1
  WriteINIStr "$GameDir\${SUBDIR}\state.ini" "Generals.exe" "InstalledSha256" "${EXE_SHA256}"
  IfErrors fail

  WriteRegStr   ${ROOT} "${UNINST_KEY}" "DisplayName"          "${APP_NAME}"
  WriteRegStr   ${ROOT} "${UNINST_KEY}" "DisplayVersion"       "${VERSION_NAME}"
  WriteRegStr   ${ROOT} "${UNINST_KEY}" "Publisher"            "Unofficial community build"
  WriteRegStr   ${ROOT} "${UNINST_KEY}" "InstallLocation"      "$GameDir"
  WriteRegStr   ${ROOT} "${UNINST_KEY}" "UninstallString"      '"$GameDir\${SUBDIR}\uninstall.exe"'
  WriteRegStr   ${ROOT} "${UNINST_KEY}" "QuietUninstallString" '"$GameDir\${SUBDIR}\uninstall.exe" /S'
  WriteRegDWORD ${ROOT} "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD ${ROOT} "${UNINST_KEY}" "NoRepair" 1
  IfErrors fail

  Delete "$GameDir\Game.dat.zhold"
  Delete "$GameDir\Generals.exe.zhold"
  DetailPrint "Done. Check code: ${CHECK_CODE}"
  SetErrorLevel 0
  Goto done

  fail:
    SetOutPath $PLUGINSDIR
    DetailPrint "Something went wrong. Putting the old files back..."
    !insertmacro Rollback "Generals.exe" $R5 $R7 $R3
    !insertmacro Rollback "Game.dat" $R4 $R6 $R2
    ${If} $R8 != "1"
      Delete "$GameDir\${SUBDIR}\uninstall.exe"
      Delete "$GameDir\${SUBDIR}\LICENSE.txt"
      Delete "$GameDir\${SUBDIR}\version.txt"
      Delete "$GameDir\${SUBDIR}\state.ini"
      RMDir "$GameDir\${SUBDIR}"
      DeleteRegKey ${ROOT} "${UNINST_KEY}"
    ${EndIf}
    ${If} $Failed == "1"
      MessageBox MB_OK|MB_ICONSTOP "The install failed and could not be fully undone.$\r$\nYour old files are next to the game, ending in .zhold or .104.$\r$\nRun this installer again." /SD IDOK
      SetErrorLevel ${EXIT_ROLLBACK}
    ${Else}
      MessageBox MB_OK|MB_ICONSTOP "The install failed. Your game was not changed." /SD IDOK
      SetErrorLevel ${EXIT_FAILED}
    ${EndIf}
    Abort "Install failed."
  done:
SectionEnd

; ---------------------------------------------------------------- uninstaller

Function un.onInit
  SetRegView 32
  ; the uninstaller lives in <game>\${SUBDIR}
  ${un.GetParent} $INSTDIR $GameDir
FunctionEnd

; Decides what to do with one file. Sets ${PLAN}: restore | delete | keep
!macro UnPlan NAME PLAN
  StrCpy ${PLAN} "keep"
  ReadINIStr $1 "$INSTDIR\state.ini" "${NAME}" "Original"
  ReadINIStr $2 "$INSTDIR\state.ini" "${NAME}" "InstalledSha256"
  StrCpy $3 ""
  ${If} ${FileExists} "$GameDir\${NAME}"
    Push "$GameDir\${NAME}"
    Call un.Sha256
    Pop $3
  ${EndIf}
  ${If} $1 == "absent"
    ${If} $3 == ""
    ${OrIf} $3 == $2
      StrCpy ${PLAN} "delete"
    ${EndIf}
  ${ElseIf} ${FileExists} "$GameDir\${NAME}.104"
    Push "$GameDir\${NAME}.104"
    Call un.Sha256
    Pop $4
    ; only replace our own file; anything newer (game repair, patcher) stays
    ${If} $3 == ""
    ${OrIf} $3 == $2
    ${OrIf} $3 == $4
      StrCpy ${PLAN} "restore"
    ${EndIf}
  ${EndIf}
  ${If} ${PLAN} == "keep"
    StrCpy $Failed "1"
    DetailPrint "Not restored: ${NAME} (changed since install, or no backup)"
  ${EndIf}
!macroend

!macro UnStage NAME PLAN
  ${If} ${PLAN} == "restore"
    ClearErrors
    CopyFiles /SILENT "$GameDir\${NAME}.104" "$GameDir\${NAME}.zhnew"
    IfErrors fail
    Push "$GameDir\${NAME}.104"
    Call un.Sha256
    Pop $0
    Push "$GameDir\${NAME}.zhnew"
    Call un.Sha256
    Pop $1
    ${If} $0 == ""
    ${OrIf} $0 != $1
      Goto fail
    ${EndIf}
  ${EndIf}
!macroend

!macro UnSwap NAME PLAN SWAPPED HAD
  ${If} ${PLAN} != "keep"
    ${If} ${FileExists} "$GameDir\${NAME}"
      ClearErrors
      Rename "$GameDir\${NAME}" "$GameDir\${NAME}.zhold"
      IfErrors fail
      StrCpy ${HAD} "1"
    ${EndIf}
    ${If} ${PLAN} == "restore"
      ClearErrors
      Rename "$GameDir\${NAME}.zhnew" "$GameDir\${NAME}"
      IfErrors fail
      StrCpy ${SWAPPED} "1"
    ${EndIf}
  ${EndIf}
!macroend

!macro UnCleanup NAME PLAN
  Delete "$GameDir\${NAME}.zhold"
  ; remove a backup only if we made it and it has been restored
  ReadINIStr $1 "$INSTDIR\state.ini" "${NAME}" "Original"
  ${If} ${PLAN} == "restore"
  ${AndIf} $1 == "backup-made"
    Delete "$GameDir\${NAME}.104"
  ${EndIf}
!macroend

Section "Uninstall"
  SetRegView 32
  StrCpy $Failed "0"
  ${IfNot} ${FileExists} "$INSTDIR\state.ini"
    MessageBox MB_OK|MB_ICONSTOP "Install information is missing. Nothing was changed." /SD IDOK
    SetErrorLevel ${EXIT_FAILED}
    Abort
  ${EndIf}
  Call un.RequireClosed
  Call un.Recover

  StrCpy $R4 "0"
  StrCpy $R5 "0"
  StrCpy $R6 "0"
  StrCpy $R7 "0"
  !insertmacro UnPlan "Game.dat" $R0
  !insertmacro UnPlan "Generals.exe" $R1
  StrCpy $R9 $Failed   ; "1" = at least one file is left as it is
  StrCpy $Failed "0"

  !insertmacro UnStage "Game.dat" $R0
  !insertmacro UnStage "Generals.exe" $R1
  !insertmacro UnSwap "Game.dat" $R0 $R4 $R6
  !insertmacro FailPoint "unswap2"
  !insertmacro UnSwap "Generals.exe" $R1 $R5 $R7

  !insertmacro UnCleanup "Game.dat" $R0
  !insertmacro UnCleanup "Generals.exe" $R1
  Delete "$INSTDIR\state.ini"
  Delete "$INSTDIR\version.txt"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey ${ROOT} "${UNINST_KEY}"

  ${If} $R9 == "1"
    MessageBox MB_OK|MB_ICONEXCLAMATION "Removed, but not every old file could be put back.$\r$\nAny .104 backup files were kept.$\r$\nIf the game does not start, run GenPatcher or repair the game." /SD IDOK
    SetErrorLevel ${EXIT_PARTIAL}
  ${Else}
    SetErrorLevel 0
  ${EndIf}
  Goto done

  fail:
    !insertmacro Rollback "Generals.exe" $R5 $R7 "0"
    !insertmacro Rollback "Game.dat" $R4 $R6 "0"
    ${If} $Failed == "1"
      SetErrorLevel ${EXIT_ROLLBACK}
    ${Else}
      SetErrorLevel ${EXIT_FAILED}
    ${EndIf}
    MessageBox MB_OK|MB_ICONSTOP "Uninstall failed. Nothing was removed. Please try again." /SD IDOK
    Abort "Uninstall failed."
  done:
SectionEnd
