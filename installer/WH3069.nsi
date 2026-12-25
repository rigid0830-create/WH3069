; WH3069 V1.1 NSIS installer script (alternative to the self-contained
; WH3069-v1.1-Setup.exe built from installer.cpp; NSIS was not available
; in the Linux build VM, so the shipped Setup.exe is the custom one).
; Build on Windows/Linux with NSIS: makensis WH3069.nsi
; Expects WH3069.vst3.dll next to this script.
Unicode True
Name "WH3069 V1.1"
OutFile "..\WH3069-v1.1-Setup-NSIS.exe"
InstallDir "$PROGRAMFILES64\Common Files\VST3\WH3069.vst3"
RequestExecutionLevel admin
Page directory
Page instfiles
Section "WH3069 VST3" SecMain
  SetOutPath "$INSTDIR\Contents\x86_64-win"
  File /oname=WH3069.vst3 "WH3069.vst3.dll"
  WriteUninstaller "$INSTDIR\uninstall.exe"
  WriteRegStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\WH3069" "DisplayName" "WH3069 V1.1"
  WriteRegStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\WH3069" "DisplayVersion" "1.1"
  WriteRegStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\WH3069" "Publisher" "White House Audio"
  WriteRegStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\WH3069" "UninstallString" "$INSTDIR\uninstall.exe"
SectionEnd
Section "Uninstall"
  Delete "$INSTDIR\Contents\x86_64-win\WH3069.vst3"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR\Contents\x86_64-win"
  RMDir "$INSTDIR\Contents"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\WH3069"
SectionEnd
