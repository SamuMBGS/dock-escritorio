@echo off
net session >nul 2>&1
if errorlevel 1 (
  echo Cierra esta ventana, haz clic derecho en el archivo y elige "Ejecutar como administrador".
  pause
  exit /b 1
)
set "K=HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons"
set "D=%ProgramData%\CarpetasRojas"
rem Da permiso a tu usuario para cambiar SOLO el icono de carpeta (esta clave y ninguna otra)
reg add "%K%" /f /reg:64 >nul || goto mal
powershell -NoProfile -Command "$ErrorActionPreference='Stop'; $s=[Security.Principal.WindowsIdentity]::GetCurrent().User; $k=[Microsoft.Win32.RegistryKey]::OpenBaseKey('LocalMachine','Registry64').OpenSubKey('SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons','ReadWriteSubTree','ReadKey,ChangePermissions'); $a=$k.GetAccessControl('Access'); $a.AddAccessRule((New-Object Security.AccessControl.RegistryAccessRule($s,'QueryValues,SetValue','Allow'))); $k.SetAccessControl($a)"
if errorlevel 1 goto mal
echo Listo. Cierra el dock y vuelve a abrirlo.
pause
exit /b 0
:mal
echo No se ha podido dar el permiso. No se ha cambiado ningun icono.
pause
exit /b 1
