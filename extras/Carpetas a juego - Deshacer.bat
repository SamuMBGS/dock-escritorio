@echo off
net session >nul 2>&1
if errorlevel 1 (
  echo Cierra esta ventana, haz clic derecho en el archivo y elige "Ejecutar como administrador".
  pause
  exit /b 1
)
set "K=HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons"
set "D=%ProgramData%\CarpetasRojas"
powershell -NoProfile -Command "$ErrorActionPreference='Stop'; $s=[Security.Principal.WindowsIdentity]::GetCurrent().User; $k=[Microsoft.Win32.RegistryKey]::OpenBaseKey('LocalMachine','Registry64').OpenSubKey('SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons','ReadWriteSubTree','ReadKey,ChangePermissions'); $a=$k.GetAccessControl('Access'); $a.PurgeAccessRules($s); $k.SetAccessControl($a)"
if errorlevel 1 echo Aviso: no se ha podido quitar el permiso.
reg delete "%K%" /v 3 /f /reg:64 >nul 2>&1
reg delete "%K%" /v 4 /f /reg:64 >nul 2>&1
if exist "%D%\copia.reg" reg import "%D%\copia.reg" /reg:64 >nul 2>&1
echo Listo. Reinicia el PC y el Explorador volvera a las carpetas de antes.
pause
