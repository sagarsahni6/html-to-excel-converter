; ╔══════════════════════════════════════════════════════════════════════╗
; ║  NSIS Installer Script — html2xlsx                                  ║
; ╚══════════════════════════════════════════════════════════════════════╝

!include "MUI2.nsh"

; ── Application metadata ──────────────────────────────────────────────
Name "HTML to Excel Converter"
OutFile "html2xlsx-setup.exe"
InstallDir "$PROGRAMFILES64\html2xlsx"
InstallDirRegKey HKLM "Software\Calclabz\html2xlsx" "InstallDir"
RequestExecutionLevel admin

; ── UI Settings ───────────────────────────────────────────────────────
!define MUI_ABORTWARNING
!define MUI_ICON "..\..\resources\icons\app.ico"

; ── Pages ─────────────────────────────────────────────────────────────
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

; ── Install Section ───────────────────────────────────────────────────
Section "Install"
    SetOutPath $INSTDIR

    ; Main executable and Qt DLLs (deployed by windeployqt)
    File /r "..\..\build\deploy\*.*"

    ; Create uninstaller
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; Start Menu shortcut
    CreateDirectory "$SMPROGRAMS\html2xlsx"
    CreateShortcut "$SMPROGRAMS\html2xlsx\HTML to Excel Converter.lnk" \
                   "$INSTDIR\html2xlsx.exe"
    CreateShortcut "$SMPROGRAMS\html2xlsx\Uninstall.lnk" \
                   "$INSTDIR\uninstall.exe"

    ; Desktop shortcut
    CreateShortcut "$DESKTOP\HTML to Excel Converter.lnk" \
                   "$INSTDIR\html2xlsx.exe"

    ; Registry entries
    WriteRegStr HKLM "Software\Calclabz\html2xlsx" "InstallDir" $INSTDIR
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\html2xlsx" \
                     "DisplayName" "HTML to Excel Converter"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\html2xlsx" \
                     "UninstallString" "$INSTDIR\uninstall.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\html2xlsx" \
                     "Publisher" "Calclabz.com"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\html2xlsx" \
                     "DisplayVersion" "1.0.0"
SectionEnd

; ── Uninstall Section ─────────────────────────────────────────────────
Section "Uninstall"
    ; Remove files
    RMDir /r "$INSTDIR"

    ; Remove shortcuts
    Delete "$SMPROGRAMS\html2xlsx\*.lnk"
    RMDir "$SMPROGRAMS\html2xlsx"
    Delete "$DESKTOP\HTML to Excel Converter.lnk"

    ; Remove registry
    DeleteRegKey HKLM "Software\Calclabz\html2xlsx"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\html2xlsx"
SectionEnd
