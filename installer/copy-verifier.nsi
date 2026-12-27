/*
 * Windows 11 installer for Copy Verifier.
 *
 * Installs the application in C:\Program Files\Copy Verifier, creates a
 * desktop shortcut and a Start Menu entry under PRODUCTIVITY.
 *
 * Build from the repository root:
 *   makensis -DAPP_VERSION=2.0.0 installer/copy-verifier.nsi
 *
 * Uses no NSIS plugins so it compiles cleanly on both Windows and Linux
 * (Fedora makensis). Supports silent install and uninstall via /S.
 */

!include "LogicLib.nsh"

; ---------------------------------------------------------------------------
; Application metadata
; ---------------------------------------------------------------------------

!ifndef APP_VERSION
  !define APP_VERSION "2.0.0"
!endif

; NSIS resolves relative paths against the script directory.
!define PROJECT_DIR ".."

!ifndef SOURCE_DIR
  !define SOURCE_DIR "${PROJECT_DIR}/dist/copy-verifier-${APP_VERSION}-win64"
!endif

!define APP_NAME        "Copy Verifier"
!define APP_EXE         "copy-verifier.exe"
!define APP_ICON        "copy-verifier.ico"
!define APP_PUBLISHER   "Juan Miguel Martin"
!define APP_CONTACT     "diocesis.hispaniarum7@gmail.com"
!define APP_REG_KEY     "Software\Microsoft\Windows\CurrentVersion\Uninstall\CopyVerifier"
!define APP_SHORTCUT    "Copy Verifier"
!define APP_MENU_FOLDER "PRODUCTIVITY"

; ---------------------------------------------------------------------------
; General configuration
; ---------------------------------------------------------------------------

Name "${APP_NAME}"
Caption "Install ${APP_NAME}"
BrandingText "${APP_PUBLISHER}"
OutFile "${PROJECT_DIR}/dist/copy-verifier-${APP_VERSION}-win64-setup.exe"
InstallDir "$PROGRAMFILES64\Copy Verifier"
InstallDirRegKey HKLM "${APP_REG_KEY}" "InstallLocation"

; Installing into Program Files requires administrator privileges.
RequestExecutionLevel admin

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64
SetDatablockOptimize on
CRCCheck on
XPStyle on

LoadLanguageFile "${NSISDIR}\Contrib\Language files\English.nlf"

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName"      "${APP_NAME}"
VIAddVersionKey /LANG=1033 "ProductVersion"   "${APP_VERSION}"
VIAddVersionKey /LANG=1033 "FileVersion"      "${APP_VERSION}"
VIAddVersionKey /LANG=1033 "CompanyName"      "${APP_PUBLISHER}"
VIAddVersionKey /LANG=1033 "FileDescription"  "${APP_NAME} Installer"
VIAddVersionKey /LANG=1033 "LegalCopyright"   "© ${APP_PUBLISHER}"

ComponentText "Select the components you want to install.$\r$\n$\r$\nThe application will be installed in Program Files and added to the Start Menu under «${APP_MENU_FOLDER}»."
DirText "Setup will install ${APP_NAME} in the following folder."
UninstallText "This will uninstall ${APP_NAME} from:$\r$\n$INSTDIR"
UninstallCaption "Uninstall ${APP_NAME}"

; ---------------------------------------------------------------------------
; Wizard pages
; ---------------------------------------------------------------------------

Page components
Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

; ---------------------------------------------------------------------------
; Initialization
; ---------------------------------------------------------------------------

Function .onInit
  SetRegView 64

  ReadRegStr $0 HKLM "${APP_REG_KEY}" "InstallLocation"
  ${If} $0 != ""
    StrCpy $INSTDIR $0
  ${EndIf}

  MessageBox MB_OK|MB_ICONINFORMATION "${APP_NAME} will be installed in Program Files with shortcuts on the desktop and Start Menu → ${APP_MENU_FOLDER}.$\r$\n$\r$\nIf the program is running, please close it before continuing." /SD IDOK
FunctionEnd

; ---------------------------------------------------------------------------
; Install
; ---------------------------------------------------------------------------

Section "Application" SEC_APP
  SectionIn RO

  SetOutPath "$INSTDIR"
  File /r /x "uninstall.exe" /x "README.txt" /x "LEEME.txt" "${SOURCE_DIR}/*.*"
  File /oname=README.txt "README-installed.txt"

  WriteUninstaller "$INSTDIR\uninstall.exe"

  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\${APP_MENU_FOLDER}"
  CreateShortCut "$SMPROGRAMS\${APP_MENU_FOLDER}\${APP_SHORTCUT}.lnk" \
                 "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_ICON}" 0
  SetShellVarContext current

  WriteRegStr HKLM "${APP_REG_KEY}" "DisplayName"          "${APP_NAME}"
  WriteRegStr HKLM "${APP_REG_KEY}" "DisplayVersion"       "${APP_VERSION}"
  WriteRegStr HKLM "${APP_REG_KEY}" "Publisher"            "${APP_PUBLISHER}"
  WriteRegStr HKLM "${APP_REG_KEY}" "Contact"              "${APP_CONTACT}"
  WriteRegStr HKLM "${APP_REG_KEY}" "DisplayIcon"          "$INSTDIR\${APP_EXE},0"
  WriteRegStr HKLM "${APP_REG_KEY}" "InstallLocation"      "$INSTDIR"
  WriteRegStr HKLM "${APP_REG_KEY}" "UninstallString"      '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKLM "${APP_REG_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKLM "${APP_REG_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${APP_REG_KEY}" "NoRepair" 1
SectionEnd

Section "Desktop shortcut" SEC_DESKTOP
  SetShellVarContext all
  CreateShortCut "$DESKTOP\${APP_SHORTCUT}.lnk" \
                 "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_ICON}" 0
  SetShellVarContext current
SectionEnd

; ---------------------------------------------------------------------------
; Uninstall
; ---------------------------------------------------------------------------

Function un.onInit
  SetRegView 64
  MessageBox MB_OK|MB_ICONINFORMATION "Please close ${APP_NAME} before uninstalling." /SD IDOK
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  Delete "$DESKTOP\${APP_SHORTCUT}.lnk"
  Delete "$SMPROGRAMS\${APP_MENU_FOLDER}\${APP_SHORTCUT}.lnk"
  RMDir "$SMPROGRAMS\${APP_MENU_FOLDER}"

  SetShellVarContext current
  DeleteRegKey HKLM "${APP_REG_KEY}"
  RMDir /r "$INSTDIR"
SectionEnd
