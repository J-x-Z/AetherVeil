; SPDX-License-Identifier: MIT
; Compile with NSIS 3 Unicode. The default build lives in ../build.
Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "Sections.nsh"
!include "FileFunc.nsh"

!ifndef BUILD
  !define BUILD "..\build"
!endif
!define /file GLASS_ID "${BUILD}\glass.id"
!define MATERIAL "AetherVeil.Glass.${GLASS_ID}.dll"
!define PRODUCT "Aether Veil"
!define VER "0.7.0"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\AetherVeil"
!define APP "$INSTDIR\Aether Veil.exe"
!define MARK "..\shared\art\veil.ico"

Name "${PRODUCT}"
OutFile "${BUILD}\Aether-Veil-${VER}-Windows-x64-Setup.exe"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\Aether Veil"
SetCompressor /SOLID lzma
ManifestDPIAware true
BrandingText "Aether Veil  ${VER}"
VIProductVersion "0.7.0.0"
VIAddVersionKey /LANG=1033 "FileDescription" "Aether Veil Setup"
VIAddVersionKey /LANG=1033 "FileVersion" "${VER}"
VIAddVersionKey /LANG=1033 "ProductName" "${PRODUCT}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VER}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "J-x-Z · MIT"

!define MUI_ICON "${MARK}"
!define MUI_UNICON "${MARK}"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_SMALLDESC
!define MUI_COMPONENTSPAGE_TEXT_TOP "$(Options)"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "${APP}"
!define MUI_FINISHPAGE_RUN_PARAMETERS "--installed"
!define MUI_FINISHPAGE_NOAUTOCLOSE
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

LangString Options ${LANG_ENGLISH} "Install Aether Veil for your account. You can change both options later from the gallery or the tray menu."
LangString Options ${LANG_SIMPCHINESE} "为当前用户安装 Aether Veil。以下选项可随时从画廊齿轮菜单或托盘菜单更改。"
LangString Login ${LANG_ENGLISH} "Start at sign-in"
LangString Login ${LANG_SIMPCHINESE} "登录后自动启动"
LangString Glass ${LANG_ENGLISH} "Liquid glass taskbar (Windows 11)"
LangString Glass ${LANG_SIMPCHINESE} "液态玻璃任务栏（Windows 11）"
LangString CoreInfo ${LANG_ENGLISH} "Install the gallery and 22 live wallpapers in $INSTDIR and add a Start menu shortcut."
LangString CoreInfo ${LANG_SIMPCHINESE} "将画廊和 22 款动态壁纸安装到 $INSTDIR，并添加开始菜单快捷方式。"
LangString LoginInfo ${LANG_ENGLISH} "Restore the applied wallpaper after signing in. Replaces an old Aether Veil startup shortcut if present."
LangString LoginInfo ${LANG_SIMPCHINESE} "登录后恢复已应用的动态壁纸。若便携版留下了 Aether Veil 自启快捷方式，将迁移到安装版。"
LangString GlassInfo ${LANG_ENGLISH} "Use XAML Diagnostics to load Veil's background component in Explorer. Windows updates may affect compatibility. Quit Veil to restore the original taskbar."
LangString GlassInfo ${LANG_SIMPCHINESE} "通过 XAML 诊断接口在资源管理器中加载背景组件。系统更新可能影响兼容性，退出应用可还原任务栏。"
LangString GlassBusy ${LANG_ENGLISH} "The previous taskbar component is in use. Sign out and sign back in before retrying."
LangString GlassBusy ${LANG_SIMPCHINESE} "原任务栏组件仍被占用，请注销后重新登录再试。"
LangString Running ${LANG_ENGLISH} "Quit Aether Veil from its tray menu, then click Retry."
LangString Running ${LANG_SIMPCHINESE} "请先右键托盘里的 Aether Veil，选择「退出并恢复桌面」，再点「重试」。"
LangString Platform ${LANG_ENGLISH} "Aether Veil requires 64-bit Windows 10 or later."
LangString Platform ${LANG_SIMPCHINESE} "Aether Veil 需要 64 位 Windows 10 或更新版本。"
LangString Veto ${LANG_ENGLISH} "Windows has disabled this startup item. Enable Aether Veil under Settings > Apps > Startup."
LangString Veto ${LANG_SIMPCHINESE} "Windows 已禁用此启动项。请在「设置 → 应用 → 启动」中启用 Aether Veil。"
LangString Conflict ${LANG_ENGLISH} "Could not update the startup shortcut. Check the startup folder and the gallery's Start at sign-in option."
LangString Conflict ${LANG_SIMPCHINESE} "无法更新启动快捷方式，请检查启动文件夹和画廊中的「登录后自动启动」。"
LangString UnlinkError ${LANG_ENGLISH} "Could not remove the Aether Veil startup shortcut. Check the Startup folder before retrying."
LangString UnlinkError ${LANG_SIMPCHINESE} "未能移除 Aether Veil 自启快捷方式。请检查启动文件夹后重试。"

!macro CheckClosed
  SetShellVarContext current
  SetRegView 64
  check:
    FindWindow $0 "AetherVeil.Studio.050" "Aether Veil"
    ${If} $0 != 0
      MessageBox MB_RETRYCANCEL|MB_ICONINFORMATION "$(Running)" /SD IDCANCEL IDRETRY check
      Abort
    ${EndIf}
!macroend

!macro RetireMaterial
  ReadRegStr $1 HKCU "${ARP}" "GlassBuild"
  ${If} $1 != ""
  ${AndIf} ${FileExists} "${APP}"
    StrCpy $0 1
    ClearErrors
    ExecWait '"${APP}" --retire-glass' $0
    ${If} ${Errors}
    ${OrIf} $0 != 0
      MessageBox MB_ICONEXCLAMATION|MB_OK "$(GlassBusy)" /SD IDOK
      Abort
    ${EndIf}
  ${EndIf}
!macroend

Section "!Aether Veil ${VER}" Core
  SectionIn RO
  SetOutPath "$INSTDIR"
  !insertmacro RetireMaterial
  File "${BUILD}\Aether Veil.exe"
  File "${BUILD}\${MATERIAL}"
  File /oname=LICENSE.txt "..\LICENSE"
  File /oname=AetherLang-LICENSE.txt "..\AetherLang-LICENSE"
  File /oname=AetherGlass-LICENSE.txt "..\glass\LICENSE"
  File /oname=AetherGlass-NOTICE.txt "..\glass\NOTICE"
  File /oname=AetherGlass-SOURCE.txt "..\glass\SOURCE.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Aether Veil.lnk" "${APP}" "" "${APP}" 0
  WriteRegStr HKCU "${ARP}" "DisplayName" "${PRODUCT}"
  WriteRegStr HKCU "${ARP}" "DisplayVersion" "${VER}"
  WriteRegStr HKCU "${ARP}" "GlassBuild" "${GLASS_ID}"
  WriteRegStr HKCU "${ARP}" "Publisher" "J-x-Z"
  WriteRegStr HKCU "${ARP}" "URLInfoAbout" "https://github.com/J-x-Z/AetherVeil"
  WriteRegStr HKCU "${ARP}" "DisplayIcon" '"${APP}",0'
  WriteRegStr HKCU "${ARP}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${ARP}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${ARP}" "NoModify" 1
  WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKCU "${ARP}" "EstimatedSize" "$0"
SectionEnd

Section "$(Login)" LoginSection
  CreateDirectory "$SMSTARTUP"
SectionEnd

Section /o "$(Glass)" GlassSection
SectionEnd

Section -Configure
  ${If} ${SectionIsSelected} ${GlassSection}
    WriteRegDWORD HKCU "Software\AetherVeil" "GlassTaskbar" 1
  ${Else}
    WriteRegDWORD HKCU "Software\AetherVeil" "GlassTaskbar" 0
  ${EndIf}
  StrCpy $1 "--setup-no-startup"
  ${If} ${SectionIsSelected} ${LoginSection}
    StrCpy $1 "--setup-startup"
  ${EndIf}
  StrCpy $0 1
  ClearErrors
  ExecWait '"${APP}" $1' $0
  ${If} ${Errors}
  ${OrIf} $0 == 1
    MessageBox MB_ICONEXCLAMATION|MB_OK "$(Conflict)" /SD IDOK
  ${ElseIf} $0 == 3
    MessageBox MB_ICONINFORMATION|MB_OK "$(Veto)" /SD IDOK
  ${EndIf}
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${Core} "$(CoreInfo)"
  !insertmacro MUI_DESCRIPTION_TEXT ${LoginSection} "$(LoginInfo)"
  !insertmacro MUI_DESCRIPTION_TEXT ${GlassSection} "$(GlassInfo)"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Function .onInit
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_ICONSTOP|MB_OK "$(Platform)" /SD IDOK
    Abort
  ${EndIf}
  !insertmacro CheckClosed
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\Aether Veil"
  ; Keep the existing user's preferences on repair or upgrade.
  ReadRegStr $0 HKCU "${ARP}" "DisplayVersion"
  ${If} $0 != ""
    ${IfNot} ${FileExists} "$SMSTARTUP\Aether Veil.lnk"
      !insertmacro UnselectSection ${LoginSection}
    ${EndIf}
    ReadRegDWORD $0 HKCU "Software\AetherVeil" "GlassTaskbar"
    ${If} $0 == 1
      !insertmacro SelectSection ${GlassSection}
    ${EndIf}
  ${EndIf}
  ${IfNot} ${AtLeastWin11}
    SectionSetFlags ${GlassSection} ${SF_RO}
  ${EndIf}
FunctionEnd

Function un.onInit
  !insertmacro CheckClosed
FunctionEnd

Section "Uninstall"
  IfFileExists "${APP}" 0 remove
  !insertmacro RetireMaterial
  StrCpy $0 1
  ClearErrors
  ExecWait '"${APP}" --remove-startup' $0
  ${If} ${Errors}
  ${OrIf} $0 != 0
    MessageBox MB_ICONEXCLAMATION|MB_OK "$(UnlinkError)" /SD IDOK
    Abort
  ${EndIf}
  remove:
  Delete "$SMPROGRAMS\Aether Veil.lnk"
  Delete "${APP}"
  Delete "$INSTDIR\${MATERIAL}"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\AetherLang-LICENSE.txt"
  Delete "$INSTDIR\AetherGlass-LICENSE.txt"
  Delete "$INSTDIR\AetherGlass-NOTICE.txt"
  Delete "$INSTDIR\AetherGlass-SOURCE.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${ARP}"
  DeleteRegValue HKCU "Software\AetherVeil" "GlassTaskbar"
  DeleteRegKey /ifempty HKCU "Software\AetherVeil"
SectionEnd
