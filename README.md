# Dragon To Back – 3D Stereo Position & Depth
Dragon Audio – by Dante. VST3 x64 (más app portable), C++ y JUCE 8.

## Estado
El motor DSP está compilado y probado (g++, 44.1/48/88.2/96 kHz). **El plugin completo y la interfaz aún no se
han compilado con JUCE**: no hay .vst3 ni instalador generado.

## Compilar, instalar y probar (Windows 10/11)
1. Descarga JUCE: CMake lo baja solo (8.0.18). Si prefieres una copia local, descárgala de github.com/juce-framework/JUCE/releases.
2. Instala Visual Studio 2026 Community (visualstudio.microsoft.com).
3. En su instalador marca **Desarrollo para el escritorio con C++**.
4. Instala CMake 4.2 o superior (cmake.org, "Add CMake to PATH") y Git (git-scm.com).
5. Con copia local de JUCE añade `-DJUCE_DIR="<carpeta JUCE>"` al paso 6.
6. En la carpeta del proyecto: `cmake -B build -G "Visual Studio 18 2026" -A x64`
7. `cmake --build build --config Release` (o `scripts\compilar.bat`, que hace 6, 7 y la prueba).
8. El VST3 queda en `build\DragonToBack_artefacts\Release\VST3\Dragon To Back.vst3` (carpeta).
9. Instálalo copiando esa carpeta a `C:\Program Files\Common Files\VST3\`, o compila
   `Installer\DragonToBack.iss` con Inno Setup 6 (incluye desinstalador).
10. Abre FL Studio.
11. Options > Manage plugins > Find installed plugins.
12. En el Mixer, añade Dragon To Back en un slot de efectos.
13. Prueba: DEPTH al 80 %, mueve Posición 3D y alterna Frente/Atrás con auriculares o monitores.
14. Guardar presets: botón **Guardar** (quedan en `%APPDATA%\Dragon Audio\Dragon To Back\Presets`).

Para automatizar: mueve un control y usa Tools > Last tweaked > Create automation clip.
Portable: `Release\Standalone\Dragon To Back.exe`.

## Cómo funciona
- Posición 3D: 0 frente, 50 neutro, 100 fondo. DEPTH fija la intensidad (0 = sin efecto de distancia).
- Al alejar: menos presencia y agudos, hasta -4 dB de señal directa, hasta 8 ms de retardo, menos anchura,
  más reverberación y menos pre-delay.
- FRENTE, ATRÁS y Distancia (Cerca/Medio/Lejos) desplazan la posición.
- Con DEPTH en 0, esos controles no cambian el sonido.
- Width usa Mid/Side: no ensancha una fuente totalmente mono. "Mono seguro" limita el exceso de lateral.
- **No es binaural:** "atrás" significa más lejos o más profundo, no detrás de la cabeza.
- Presets de usuario: `%APPDATA%\Dragon Audio\Dragon To Back\Presets`.

## Licencia de JUCE
AGPLv3 o comercial; revisa juce.com/get-juce antes de vender o repartir el plugin.
