; Instalador del dock. Se compila con NSIS 3 (ver compilar.sh).
Unicode true
!include MUI2.nsh
!include nsDialogs.nsh
!include LogicLib.nsh
!include WinMessages.nsh
!include x64.nsh
!include FileFunc.nsh
!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!define UN "Software\Microsoft\Windows\CurrentVersion\Uninstall\DockEscritorio"
!define RUN "Software\Microsoft\Windows\CurrentVersion\Run"
Name "Dock"
OutFile "..\Instalar-Dock.exe"
InstallDir "$PROFILE\Dock"
RequestExecutionLevel user
SetCompressor /SOLID lzma
BrandingText "Dock ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=0 "ProductName" "Dock"
VIAddVersionKey /LANG=0 "FileDescription" "Instalador del dock"
VIAddVersionKey /LANG=0 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "LegalCopyright" ""

Var Existe          ; 1: ya hay un dock aqui, solo se actualiza
Var Color
Var VFF5A4D
Var V4D9BFF
Var VA06BFF
Var V35D07F
Var VE9B44C
Var VE8E8EE
Var VOtro
Var Carpetas
Var OtraTxt
Var Lugar
Var Tiempo
Var Cielo
Var Clima
Var Arranque
Var Musica
Var Nombres
Var Tamano
Var T0
Var T1
Var T2
Var T3
Var T4
Var T5
!macro VarsCarpeta N
  Var c${N}
  Var h${N}
!macroend
!insertmacro VarsCarpeta Juegos
!insertmacro VarsCarpeta Tiendas
!insertmacro VarsCarpeta Herramientas
!insertmacro VarsCarpeta Archivos
!insertmacro VarsCarpeta Descargas
!insertmacro VarsCarpeta Documentos
!insertmacro VarsCarpeta Imagenes
!insertmacro VarsCarpeta Videos
!insertmacro VarsCarpeta Trabajo
!insertmacro VarsCarpeta Estudios

!define MUI_ICON "..\src\app.ico"
!define MUI_UNICON "..\src\app.ico"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "cabecera.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP "lateral.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Vamos a poner tu dock"
!define MUI_WELCOMEPAGE_TEXT "Un dock para la parte de arriba de la pantalla, con tus juegos, programas, carpetas y el tiempo.$\r$\n$\r$\nTe haré unas preguntas rápidas: color, carpetas, ubicación y algún detalle. Todo se puede cambiar después con clic derecho en el dock.$\r$\n$\r$\nNo necesita permisos de administrador."
!insertmacro MUI_PAGE_WELCOME
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE MiraSiExiste
!define MUI_DIRECTORYPAGE_TEXT_TOP "Aquí se guardarán el dock y las cosas que metas en sus carpetas. Si ya tienes un dock en ese sitio, solo se actualizará y conservará tus ajustes."
!insertmacro MUI_PAGE_DIRECTORY
Page custom PagColor
Page custom PagCarpetas PagCarpetasFin
Page custom PagTiempo PagTiempoFin
Page custom PagDetalles PagDetallesFin
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Listo"
!define MUI_FINISHPAGE_TEXT "Arrastra tus juegos y programas a cada carpeta del dock.$\r$\n$\r$\nClic derecho en el dock y luego «Apariencia»: colores, tamaño y efectos."
!define MUI_FINISHPAGE_RUN "$INSTDIR\Dock.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Abrir el dock ahora"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "SpanishInternational"

Function .onInit
  StrCpy $Color "FF5A4D"
  StrCpy $Tiempo 1
  StrCpy $Cielo 1
  StrCpy $Clima 1
  StrCpy $Arranque 1
  StrCpy $Musica 1
  StrCpy $Nombres 1
  StrCpy $Tamano "Normal"
  StrCpy $cJuegos 1
  StrCpy $cTiendas 1
  StrCpy $cHerramientas 1
  StrCpy $cArchivos 1
  StrCpy $cDescargas 1
  ; Si ya hay un dock que arranca con Windows, se propone actualizar ese
  ReadRegStr $0 HKCU "${RUN}" "Dock"
  ${If} $0 != ""
    StrCpy $1 $0 1
    ${If} $1 == '"'
      StrCpy $0 $0 "" 1
      StrCpy $2 0
      ${Do}
        StrCpy $1 $0 1 $2
        ${If} $1 == '"'
        ${OrIf} $1 == ""
          ${ExitDo}
        ${EndIf}
        IntOp $2 $2 + 1
      ${Loop}
      StrCpy $0 $0 $2
      ${GetParent} $0 $1
      ${If} ${FileExists} "$1\dock.ini"
        StrCpy $INSTDIR $1
      ${EndIf}
    ${EndIf}
  ${Else}
    ReadRegStr $0 HKCU "${UN}" "InstallLocation"
    ${If} ${FileExists} "$0\dock.ini"
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
  Call MiraSiExiste
FunctionEnd

Function MiraSiExiste
  StrCpy $Existe 0
  ${If} ${FileExists} "$INSTDIR\dock.ini"
    StrCpy $Existe 1
  ${EndIf}
FunctionEnd

; ---- Color
!macro Muestrario RGB X
  ${NSD_CreateLabel} ${X}u 20u 26u 18u ""
  Pop $T0
  ${NSD_AddStyle} $T0 ${SS_NOTIFY}
  SetCtlColors $T0 "" ${RGB}
  ${NSD_OnClick} $T0 Elige${RGB}
!macroend
!macro FuncionColor RGB
  Function Elige${RGB}
    Pop $T5
    StrCpy $Color "${RGB}"
    Call PintaMuestra
  FunctionEnd
!macroend
Function PintaMuestra
  ShowWindow $VFF5A4D ${SW_HIDE}
  ShowWindow $V4D9BFF ${SW_HIDE}
  ShowWindow $VA06BFF ${SW_HIDE}
  ShowWindow $V35D07F ${SW_HIDE}
  ShowWindow $VE9B44C ${SW_HIDE}
  ShowWindow $VE8E8EE ${SW_HIDE}
  ShowWindow $VOtro ${SW_HIDE}
  ${If} $Color == "FF5A4D"
    ShowWindow $VFF5A4D ${SW_SHOW}
    Return
  ${EndIf}
  ${If} $Color == "4D9BFF"
    ShowWindow $V4D9BFF ${SW_SHOW}
    Return
  ${EndIf}
  ${If} $Color == "A06BFF"
    ShowWindow $VA06BFF ${SW_SHOW}
    Return
  ${EndIf}
  ${If} $Color == "35D07F"
    ShowWindow $V35D07F ${SW_SHOW}
    Return
  ${EndIf}
  ${If} $Color == "E9B44C"
    ShowWindow $VE9B44C ${SW_SHOW}
    Return
  ${EndIf}
  ${If} $Color == "E8E8EE"
    ShowWindow $VE8E8EE ${SW_SHOW}
    Return
  ${EndIf}
  ${NSD_SetText} $VOtro "Tu color: #$Color    (lo verás al abrir el dock)"
  ShowWindow $VOtro ${SW_SHOW}
FunctionEnd
!insertmacro FuncionColor FF5A4D
!insertmacro FuncionColor 4D9BFF
!insertmacro FuncionColor A06BFF
!insertmacro FuncionColor 35D07F
!insertmacro FuncionColor E9B44C
!insertmacro FuncionColor E8E8EE
Function OtroColor
  Pop $T5
  ; ventana de colores de Windows (usa los colores al reves: azul, verde, rojo)
  IntOp $0 "0x$Color" >> 16
  IntOp $0 $0 & 255
  IntOp $1 "0x$Color" & 0xFF00
  IntOp $2 "0x$Color" & 255
  IntOp $2 $2 << 16
  IntOp $0 $0 | $1
  IntOp $0 $0 | $2
  System::Alloc 64
  Pop $T1
  System::Call '*(i 36, p $HWNDPARENT, p 0, i r0, p $T1, i 3, p 0, p 0, p 0) p .r3'
  System::Call 'comdlg32::ChooseColorW(p r3) i .r4'
  ${If} $4 <> 0
    System::Call '*$3(i, p, p, i .r0)'
    IntOp $1 $0 & 255
    IntOp $1 $1 << 16
    IntOp $2 $0 & 0xFF00
    IntOp $0 $0 >> 16
    IntOp $0 $0 & 255
    IntOp $0 $0 | $1
    IntOp $0 $0 | $2
    IntFmt $Color "%06X" $0
    Call PintaMuestra
  ${EndIf}
  System::Free $3
  System::Free $T1
FunctionEnd
Function PagColor
  ${If} $Existe = 1
    Abort
  ${EndIf}
  !insertmacro MUI_HEADER_TEXT "¿De qué color lo quieres?" "El dock, los iconos y los efectos usarán este color."
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateLabel} 0 2u 100% 12u "Pulsa un color, o elige cualquier otro:"
  Pop $0
  !insertmacro Muestrario FF5A4D 0
  !insertmacro Muestrario 4D9BFF 34
  !insertmacro Muestrario A06BFF 68
  !insertmacro Muestrario 35D07F 102
  !insertmacro Muestrario E9B44C 136
  !insertmacro Muestrario E8E8EE 170
  ${NSD_CreateButton} 208u 20u 66u 18u "Otro color..."
  Pop $0
  ${NSD_OnClick} $0 OtroColor
  ${NSD_CreateLabel} 0 58u 100% 12u "Así se verá:"
  Pop $0
  CreateFont $T3 "Segoe UI" 11 600
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $VFF5A4D
  ${NSD_AddStyle} $VFF5A4D ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $VFF5A4D ${WM_SETFONT} $T3 1
  SetCtlColors $VFF5A4D FF5A4D 161213
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $V4D9BFF
  ${NSD_AddStyle} $V4D9BFF ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $V4D9BFF ${WM_SETFONT} $T3 1
  SetCtlColors $V4D9BFF 4D9BFF 161213
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $VA06BFF
  ${NSD_AddStyle} $VA06BFF ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $VA06BFF ${WM_SETFONT} $T3 1
  SetCtlColors $VA06BFF A06BFF 161213
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $V35D07F
  ${NSD_AddStyle} $V35D07F ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $V35D07F ${WM_SETFONT} $T3 1
  SetCtlColors $V35D07F 35D07F 161213
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $VE9B44C
  ${NSD_AddStyle} $VE9B44C ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $VE9B44C ${WM_SETFONT} $T3 1
  SetCtlColors $VE9B44C E9B44C 161213
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $VE8E8EE
  ${NSD_AddStyle} $VE8E8EE ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $VE8E8EE ${WM_SETFONT} $T3 1
  SetCtlColors $VE8E8EE E8E8EE 161213
  ${NSD_CreateLabel} 0 72u 100% 34u "Juegos        Tiendas        Archivos        18°"
  Pop $VOtro
  ${NSD_AddStyle} $VOtro ${SS_CENTER}|${SS_CENTERIMAGE}
  SendMessage $VOtro ${WM_SETFONT} $T3 1
  SetCtlColors $VOtro FFFFFF 161213
  Call PintaMuestra
  nsDialogs::Show
FunctionEnd

; ---- Carpetas
!macro Casilla N TXT X Y
  ${NSD_CreateCheckbox} ${X}u ${Y}u 140u 12u "${TXT}"
  Pop $h${N}
  ${NSD_SetState} $h${N} $c${N}
!macroend
Function PagCarpetas
  ${If} $Existe = 1
    Abort
  ${EndIf}
  !insertmacro MUI_HEADER_TEXT "¿Qué carpetas quieres en el dock?" "Cada una es un icono. Luego puedes añadir, quitar o cambiar el nombre."
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateLabel} 0 0 140u 12u "Vacías, para tus cosas:"
  Pop $0
  ${NSD_CreateLabel} 150u 0 140u 12u "De Windows, con lo que ya tienes:"
  Pop $0
  !insertmacro Casilla Juegos "Juegos (con carátulas)" 0 14
  !insertmacro Casilla Tiendas "Tiendas" 0 28
  !insertmacro Casilla Herramientas "Herramientas" 0 42
  !insertmacro Casilla Archivos "Archivos" 0 56
  !insertmacro Casilla Trabajo "Trabajo" 0 70
  !insertmacro Casilla Estudios "Estudios" 0 84
  !insertmacro Casilla Descargas "Descargas" 150 14
  !insertmacro Casilla Documentos "Documentos" 150 28
  !insertmacro Casilla Imagenes "Imágenes" 150 42
  !insertmacro Casilla Videos "Vídeos" 150 56
  ${NSD_CreateLabel} 0 106u 60u 12u "Otra, si quieres:"
  Pop $0
  ${NSD_CreateText} 62u 104u 110u 13u "$OtraTxt"
  Pop $T4
  ${NSD_SetTextLimit} $T4 24
  nsDialogs::Show
FunctionEnd
!macro LeeCasilla N
  ${NSD_GetState} $h${N} $c${N}
!macroend
Function PagCarpetasFin
  !insertmacro LeeCasilla Juegos
  !insertmacro LeeCasilla Tiendas
  !insertmacro LeeCasilla Herramientas
  !insertmacro LeeCasilla Archivos
  !insertmacro LeeCasilla Trabajo
  !insertmacro LeeCasilla Estudios
  !insertmacro LeeCasilla Descargas
  !insertmacro LeeCasilla Documentos
  !insertmacro LeeCasilla Imagenes
  !insertmacro LeeCasilla Videos
  ${NSD_GetText} $T4 $OtraTxt
  Push $OtraTxt
  Call Recorta
  Pop $OtraTxt
  StrCpy $0 0
  ${Do}
    StrCpy $1 $OtraTxt 1 $0
    ${If} $1 == ""
      ${ExitDo}
    ${EndIf}
    ${If} $1 == "\"
    ${OrIf} $1 == "/"
    ${OrIf} $1 == ":"
    ${OrIf} $1 == "*"
    ${OrIf} $1 == "?"
    ${OrIf} $1 == '"'
    ${OrIf} $1 == "<"
    ${OrIf} $1 == ">"
    ${OrIf} $1 == "|"
    ${OrIf} $1 == ","
    ${OrIf} $1 == "="
    ${OrIf} $1 == "."
    ${OrIf} $1 == ";"
    ${OrIf} $1 == "["
      MessageBox MB_ICONINFORMATION "El nombre de la carpeta solo puede llevar letras, números y espacios."
      Abort
    ${EndIf}
    IntOp $0 $0 + 1
  ${Loop}
  ${If} $OtraTxt == "Iconos"
  ${OrIf} $OtraTxt == "Copia"
    MessageBox MB_ICONINFORMATION "Ese nombre lo usa el propio dock. Elige otro."
    Abort
  ${EndIf}
  Call HazLista
  ${If} $Carpetas == ""
    MessageBox MB_ICONINFORMATION "Elige al menos una carpeta."
    Abort
  ${EndIf}
FunctionEnd
Function Recorta            ; quita espacios al principio y al final
  Exch $R0
  Push $R1
  ${Do}
    StrCpy $R1 $R0 1
    ${If} $R1 != " "
      ${ExitDo}
    ${EndIf}
    StrCpy $R0 $R0 "" 1
  ${Loop}
  ${Do}
    StrCpy $R1 $R0 1 -1
    ${If} $R1 != " "
      ${ExitDo}
    ${EndIf}
    StrCpy $R0 $R0 -1
  ${Loop}
  Pop $R1
  Exch $R0
FunctionEnd
!macro Suma N TXT
  ${If} $c${N} = 1
    StrCpy $Carpetas "$Carpetas,${TXT}"
  ${EndIf}
!macroend
Function HazLista
  StrCpy $Carpetas ""
  !insertmacro Suma Juegos "Juegos"
  !insertmacro Suma Tiendas "Tiendas"
  !insertmacro Suma Herramientas "Herramientas"
  !insertmacro Suma Trabajo "Trabajo"
  !insertmacro Suma Estudios "Estudios"
  !insertmacro Suma Archivos "Archivos"
  !insertmacro Suma Documentos "Documentos"
  !insertmacro Suma Imagenes "Imágenes"
  !insertmacro Suma Videos "Vídeos"
  !insertmacro Suma Descargas "Descargas"
  ; la carpeta propia, si no repite ninguna
  ${If} $OtraTxt != ""
    StrLen $1 ",$OtraTxt,"
    StrCpy $0 0
    ${Do}
      StrCpy $2 "$Carpetas," $1 $0
      ${If} $2 == ",$OtraTxt,"
        ${ExitDo}
      ${EndIf}
      StrLen $3 $2
      ${If} $3 < $1
        StrCpy $Carpetas "$Carpetas,$OtraTxt"
        ${ExitDo}
      ${EndIf}
      IntOp $0 $0 + 1
    ${Loop}
  ${EndIf}
  StrCpy $Carpetas $Carpetas "" 1
FunctionEnd

; ---- El tiempo
Function PagTiempo
  ${If} $Existe = 1
    Abort
  ${EndIf}
  !insertmacro MUI_HEADER_TEXT "¿Dónde estás?" "Para enseñarte el tiempo de tu zona."
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateCheckbox} 0 0 100% 12u "Mostrar el tiempo en el dock"
  Pop $T0
  ${NSD_SetState} $T0 $Tiempo
  ${NSD_OnClick} $T0 CambiaTiempo
  ${NSD_CreateLabel} 0 22u 72u 12u "Tu pueblo o ciudad:"
  Pop $0
  ${NSD_CreateText} 74u 20u 150u 13u "$Lugar"
  Pop $T1
  ${NSD_SetTextLimit} $T1 60
  ${NSD_CreateRadioButton} 0 44u 100% 12u "Cielo vivo: se ve el cielo de verdad, con sol, nubes, lluvia o estrellas"
  Pop $T2
  ${NSD_CreateCheckbox} 12u 58u 100% 12u "Con movimiento (al jugar a pantalla completa se para solo)"
  Pop $T4
  ${NSD_SetState} $T4 $Clima
  ${NSD_CreateRadioButton} 0 74u 100% 12u "Discreto: solo el símbolo y los grados"
  Pop $T3
  ${If} $Cielo = 1
    ${NSD_Check} $T2
  ${Else}
    ${NSD_Check} $T3
  ${EndIf}
  ${NSD_CreateLabel} 0 100u 100% 30u "Tu ubicación no sale de tu PC, salvo para pedir el tiempo a Open-Meteo: le llegan el nombre que escribas y unas coordenadas aproximadas."
  Pop $0
  Call AjustaTiempo
  nsDialogs::Show
FunctionEnd
Function CambiaTiempo
  Pop $T5
  Call AjustaTiempo
FunctionEnd
Function AjustaTiempo
  ${NSD_GetState} $T0 $0
  EnableWindow $T1 $0
  EnableWindow $T2 $0
  EnableWindow $T3 $0
  EnableWindow $T4 $0
FunctionEnd
Function PagTiempoFin
  ${NSD_GetState} $T0 $Tiempo
  ${NSD_GetText} $T1 $Lugar
  ${NSD_GetState} $T2 $Cielo
  ${NSD_GetState} $T4 $Clima
  Push $Lugar
  Call Recorta
  Pop $Lugar
  ${If} $Tiempo = 1
  ${AndIf} $Lugar == ""
    MessageBox MB_ICONINFORMATION "Escribe tu pueblo o ciudad, o quita la marca de «Mostrar el tiempo»."
    Abort
  ${EndIf}
FunctionEnd

; ---- Detalles
Function PagDetalles
  ${If} $Existe = 1
    Abort
  ${EndIf}
  !insertmacro MUI_HEADER_TEXT "Los últimos detalles" "Y ya está."
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateLabel} 0 2u 50u 12u "Tamaño:"
  Pop $0
  ${NSD_CreateDropList} 52u 0 90u 60u ""
  Pop $T0
  ${NSD_CB_AddString} $T0 "Pequeño"
  ${NSD_CB_AddString} $T0 "Normal"
  ${NSD_CB_AddString} $T0 "Grande"
  ${NSD_CB_SelectString} $T0 $Tamano
  ${NSD_CreateCheckbox} 0 24u 100% 12u "Poner el nombre debajo de cada icono"
  Pop $T1
  ${NSD_SetState} $T1 $Nombres
  ${NSD_CreateCheckbox} 0 40u 100% 12u "Abrir el dock al encender el PC"
  Pop $T2
  ${NSD_SetState} $T2 $Arranque
  ${NSD_CreateCheckbox} 0 56u 100% 12u "Mostrar el reproductor de música (Spotify, Spotifast, VLC y otros reproductores)"
  Pop $T3
  ${NSD_SetState} $T3 $Musica
  nsDialogs::Show
FunctionEnd
Function PagDetallesFin
  ${NSD_GetText} $T0 $Tamano
  ${NSD_GetState} $T1 $Nombres
  ${NSD_GetState} $T2 $Arranque
  ${NSD_GetState} $T3 $Musica
FunctionEnd

; ---- Instalar
!macro CierraDock
  StrCpy $R9 0
  ${Do}
    FindWindow $0 "LanzadorBarra"
    FindWindow $1 "LanzadorDock"
    ${If} $0 P= 0
    ${AndIf} $1 P= 0
      ${ExitDo}
    ${EndIf}
    ${If} $0 P<> 0
      SendMessage $0 ${WM_CLOSE} 0 0 /TIMEOUT=2000
    ${EndIf}
    ${If} $1 P<> 0
      SendMessage $1 ${WM_CLOSE} 0 0 /TIMEOUT=2000
    ${EndIf}
    Sleep 250
    IntOp $R9 $R9 + 1
    ${If} $R9 > 20
      ${ExitDo}
    ${EndIf}
  ${Loop}
  ${If} $R9 > 0
    Sleep 700
  ${EndIf}
!macroend
!macro Enlaza N TXT MARCA
  ${If} $c${N} = 1
    WriteINIStr "$INSTDIR\dock.ini" "destinos" "${TXT}" "${MARCA}"
  ${EndIf}
!macroend

Section
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "El dock necesita Windows de 64 bits."
    Abort
  ${EndIf}
  ${If} ${Silent}
  ${AndIf} $Carpetas == ""
    Call HazLista
  ${EndIf}
  !insertmacro CierraDock
  SetOutPath "$INSTDIR"
  ${If} ${FileExists} "$INSTDIR\Dock.exe"
    CreateDirectory "$INSTDIR\Copia"
    CopyFiles /SILENT "$INSTDIR\Dock.exe" "$INSTDIR\Copia\Dock anterior.exe"
  ${EndIf}
  File "..\build\Dock.exe"
  File "..\LEEME.txt"
  File "..\extras\Carpetas a juego - Activar.bat"
  File "..\extras\Carpetas a juego - Deshacer.bat"
  SetOutPath "$INSTDIR\Iconos"
  SetOverwrite off            ; si alguien ha cambiado un icono, se respeta
  File /r "..\recursos\Iconos\*.ico"
  SetOverwrite on
  SetOutPath "$INSTDIR"

  ${If} $Existe = 0
    ; dock.ini en UTF-16, para que valgan las tildes
    FileOpen $0 "$INSTDIR\dock.ini" w
    FileWriteUTF16LE /BOM $0 "[dock]$\r$\n"
    FileClose $0
    StrCpy $1 100
    ${If} $Tamano == "Pequeño"
      StrCpy $1 85
    ${ElseIf} $Tamano == "Grande"
      StrCpy $1 125
    ${EndIf}
    WriteINIStr "$INSTDIR\dock.ini" "dock" "carpetas" "$Carpetas"
    WriteINIStr "$INSTDIR\dock.ini" "dock" "centro" "0"
    WriteINIStr "$INSTDIR\dock.ini" "dock" "panel" "1"
    WriteINIStr "$INSTDIR\dock.ini" "dock" "tamano" "$1"
    WriteINIStr "$INSTDIR\dock.ini" "dock" "papelera_windows" "1"
    WriteINIStr "$INSTDIR\dock.ini" "dock" "caratulas" "Juegos"
    WriteINIStr "$INSTDIR\dock.ini" "dock" "migrado" "1"
    !insertmacro Enlaza Descargas "Descargas" "*descargas"
    !insertmacro Enlaza Documentos "Documentos" "*documentos"
    !insertmacro Enlaza Imagenes "Imágenes" "*imagenes"
    !insertmacro Enlaza Videos "Vídeos" "*videos"
    WriteINIStr "$INSTDIR\dock.ini" "iconos" "Documentos" "archivos.ico"
    WriteINIStr "$INSTDIR\dock.ini" "iconos" "Imágenes" "galeria\imagenes.ico"
    WriteINIStr "$INSTDIR\dock.ini" "iconos" "Vídeos" "galeria\video.ico"
    WriteINIStr "$INSTDIR\dock.ini" "iconos" "Trabajo" "galeria\trabajo.ico"
    WriteINIStr "$INSTDIR\dock.ini" "iconos" "Estudios" "galeria\estudios.ico"
    IntOp $0 "0x$Color" + 0
    WriteINIStr "$INSTDIR\dock.ini" "apariencia" "colores" "$0"
    WriteINIStr "$INSTDIR\dock.ini" "apariencia" "fondo" "$0"
    WriteINIStr "$INSTDIR\dock.ini" "apariencia" "color_efectos" "dock"
    WriteINIStr "$INSTDIR\dock.ini" "apariencia" "valores" "100,100,100,23,21,$1,100,52"
    ; nombres, musica, barritas, brillo, disco, vinilo, fondo, windows, tiempo, cielo, clima
    WriteINIStr "$INSTDIR\dock.ini" "apariencia" "efectos" "$Nombres,$Musica,0,1,0,1,0,0,$Tiempo,$Cielo,$Clima"
    ${If} $Lugar != ""
      WriteINIStr "$INSTDIR\dock.ini" "tiempo" "buscar" "$Lugar"
    ${EndIf}
    ${If} $Arranque = 1
      WriteRegStr HKCU "${RUN}" "Dock" '"$INSTDIR\Dock.exe" --dock'
    ${EndIf}
  ${EndIf}

  WriteUninstaller "$INSTDIR\Desinstalar.exe"
  CreateShortCut "$SMPROGRAMS\Dock.lnk" "$INSTDIR\Dock.exe"
  WriteRegStr HKCU "${UN}" "DisplayName" "Dock"
  WriteRegStr HKCU "${UN}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UN}" "DisplayIcon" "$INSTDIR\Dock.exe"
  WriteRegStr HKCU "${UN}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UN}" "UninstallString" '"$INSTDIR\Desinstalar.exe"'
  WriteRegDWORD HKCU "${UN}" "NoModify" 1
  WriteRegDWORD HKCU "${UN}" "NoRepair" 1
SectionEnd

; ---- Desinstalar: nunca borra lo que hayas guardado en las carpetas
Function un.onInit
  SetRegView 64
  ReadRegStr $0 HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons" "3"
  SetRegView lastused
  StrCpy $1 0
  ${Do}
    StrCpy $2 $0 13 $1
    ${If} $2 == "CarpetasRojas"
      MessageBox MB_ICONINFORMATION|MB_OKCANCEL "Tienes las carpetas de Windows con el color del dock.$\r$\n$\r$\nPara recuperar las de siempre, cancela y ejecuta antes «Carpetas a juego - Deshacer.bat» como administrador.$\r$\n$\r$\n¿Desinstalar de todas formas?" /SD IDOK IDOK sigue
      Abort
      sigue:
      ${ExitDo}
    ${EndIf}
    ${If} $2 == ""
      ${ExitDo}
    ${EndIf}
    IntOp $1 $1 + 1
  ${Loop}
FunctionEnd
Section "Uninstall"
  !insertmacro CierraDock
  ; carpetas propias del dock: solo se quitan si estan vacias
  ReadINIStr $0 "$INSTDIR\dock.ini" "dock" "carpetas"
  ${Do}
    ${If} $0 == ""
      ${ExitDo}
    ${EndIf}
    StrCpy $1 0
    ${Do}
      StrCpy $2 $0 1 $1
      ${If} $2 == ","
      ${OrIf} $2 == ""
        ${ExitDo}
      ${EndIf}
      IntOp $1 $1 + 1
    ${Loop}
    StrCpy $3 $0 $1
    IntOp $1 $1 + 1
    StrCpy $0 $0 "" $1
    ${If} $3 != ""
      RMDir "$INSTDIR\$3"
    ${EndIf}
  ${Loop}
  ReadRegStr $0 HKCU "${RUN}" "Dock"
  ${If} $0 == '"$INSTDIR\Dock.exe" --dock'
    DeleteRegValue HKCU "${RUN}" "Dock"
  ${EndIf}
  DeleteRegKey HKCU "${UN}"
  Delete "$SMPROGRAMS\Dock.lnk"
  Delete "$INSTDIR\Dock.exe"
  Delete "$INSTDIR\LEEME.txt"
  Delete "$INSTDIR\Carpetas a juego - Activar.bat"
  Delete "$INSTDIR\Carpetas a juego - Deshacer.bat"
  Delete "$INSTDIR\dock.ini"
  Delete "$INSTDIR\Copia\Dock anterior.exe"
  RMDir "$INSTDIR\Copia"
  !include "iconos.nsh"
  Delete "$INSTDIR\Iconos\tiempo.json"
  Delete "$INSTDIR\Iconos\novedades.ini"
  Delete "$INSTDIR\Iconos\memoria\*.bin"
  RMDir "$INSTDIR\Iconos\memoria"
  RMDir "$INSTDIR\Iconos\galeria"
  RMDir "$INSTDIR\Iconos\Portadas"
  RMDir "$INSTDIR\Iconos"
  Delete "$INSTDIR\Desinstalar.exe"
  RMDir "$INSTDIR"
  ${If} ${FileExists} "$INSTDIR\*.*"
    MessageBox MB_ICONINFORMATION "El dock ya no está. He dejado tus archivos en:$\r$\n$INSTDIR" /SD IDOK
  ${EndIf}
SectionEnd
