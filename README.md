# Dock

Un dock para la parte de arriba de la pantalla de Windows: tus juegos con carátula, programas, carpetas, tu música (Spotify y otros reproductores) y el tiempo de tu pueblo, con el color que quieras.

## Instalarlo

1. Ve a **[Releases](../../releases/latest)** y descarga `Instalar-Dock.exe`.
2. Ábrelo. Si Windows dice «Windows protegió su PC», pulsa **Más información → Ejecutar de todas formas** (el instalador no está firmado).
3. Responde a las preguntas: color, carpetas, tu pueblo, diseño del tiempo, tamaño y si arranca con Windows.

No necesita permisos de administrador. Todo se puede cambiar después con clic derecho en el dock → **Apariencia**.

**Para actualizar**, descarga el instalador nuevo y ábrelo: no repite las preguntas y conserva tus ajustes.

**Para quitarlo**: Configuración → Aplicaciones → Dock → Desinstalar. Lo que guardaste en sus carpetas se queda.

## Qué necesita

- Windows 10 u 11 de 64 bits.
- Internet solo para el tiempo ([Open-Meteo](https://open-meteo.com), gratis y sin cuenta). Se le envían el nombre del pueblo que escribas y unas coordenadas aproximadas (2 decimales, ~1 km).
- El reproductor de música muestra y controla lo que suene en Spotify, Spotifast, VLC u otro reproductor que use los controles multimedia de Windows. Lo que suene en el navegador (YouTube...) no aparece.

## Para quien toque el código

`src/` es el programa (C++ y GDI+, sin dependencias), `instalador/dock.nsi` el instalador (NSIS 3) y `recursos/Iconos` los iconos.

Compilar en Linux:

```bash
sudo apt install g++-mingw-w64-x86-64 nsis
./compilar.sh 1.0.0
```

Para publicar una versión nueva, sube una etiqueta y GitHub compila y publica el instalador solo:

```bash
git tag v1.0.1
git push origin v1.0.1
```
