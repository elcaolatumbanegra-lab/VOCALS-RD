# VOCALS RD — VST3 de 64 bits · Flakito Gil Prod

Procesador vocal en tiempo real (C++17 + JUCE 8). Cadena de audio:

`Entrada → Afinar + Armonía → Compresión → Calor → Aire → Doblar → Eco → Espacio → Salida (mix global / bypass / encendido)`

Todos los controles de la interfaz están conectados a parámetros del `AudioProcessorValueTreeState`
(automatizables desde el DAW) y estos alimentan el motor DSP. Hay 61 parámetros.

## 1. Compilar en Windows

Requisitos: Windows 10/11 x64, **Visual Studio 2022** (carga de trabajo "Desarrollo para el escritorio con C++"),
**CMake ≥ 3.22** y **Git** (CMake descarga JUCE 8.0.6 automáticamente la primera vez).

```bat
cd VOCALS_RD
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target VOCALS_RD_VST3
```

Resultado: `build\VOCALS_RD_artefacts\Release\VST3\VOCALS RD.vst3`
(También se genera una versión Standalone para probar sin DAW: `--target VOCALS_RD_Standalone`.)

**Sin Visual Studio:** sube la carpeta a un repositorio de GitHub; `.github/workflows/build.yml` compila el VST3
en Windows y lo deja como artefacto descargable.

## 2. Instalar

Copia la carpeta completa `VOCALS RD.vst3` a `C:\Program Files\Common Files\VST3\`.

- **FL Studio:** Options → Manage plugins → *Find plugins* (o "Verify plugins") y añade el plugin desde el selector de efectos.
- **Cubase:** Studio → VST Plug-in Manager → *Update*. Insértalo como efecto de insert en la pista de voz.

## 3. Módulos y parámetros

| Módulo | Controles | Procesamiento |
|---|---|---|
| Entrada | Ganancia, medidor L/R, indicador de clipping (clic para borrarlo) | Ganancia suavizada, picos reales |
| Afinar | Key, Escala (Major/Minor/Chromatic), Retune Speed, Correction, Humanize, activación | Detección YIN + cambio de tono; cuantiza a la escala |
| Armonía | Intervalo (Tercera/Quinta/Octava), Voces (1–4), Mezcla, Pan estéreo, activación | Voces desplazadas en tono, **diatónicas** (siguen la tonalidad/escala) |
| Compresión | Threshold, Ratio, Attack, Release, Knee, Makeup, Mix, medidor de GR | Compresor feed-forward, detector de picos enlazado, rodilla suave |
| Calor | Drive, Saturation, Tone, Warmth, Mix | Saturación tanh asimétrica + compensación de nivel + bloqueo de DC |
| Aire | Brillo, Presencia, Frecuencia, Intensidad, Mix | Shelf alto + campana + excitador armónico suave |
| Doblar | Voces (1–4), Detune, Delay, Estéreo, Width, Mix | Líneas de retardo moduladas (detune real), panorama y ancho M/S |
| Eco | Time, Sync BPM + División, Feedback, Filtro LP/HP, Stereo, Mix | Delay estéreo ping-pong con filtros en el lazo; usa el BPM del DAW |
| Espacio | Tipo (Room/Hall/Plate), Size, Pre-Delay, Decay, Damping, Width, Mix | Reverb (Freeverb de JUCE) con pre-delay y mapeos por tipo |
| Global | Modo (Vocal/Rap/Speech), Pre-Delay, Damping, Mix Global, BYPASS, Encendido, analizadores | Ver notas abajo |

Notas de comportamiento:
- **Pre-Delay y Damping de la barra inferior son los mismos parámetros** que los de Espacio (un solo control, dos lugares).
- **Modo:** Vocal (detecta 70–1000 Hz), Rap (65–600 Hz, afinación 1.8× más lenta), Speech (60–400 Hz, 2.5× más lenta y Humanize mínimo 50 %).
- **BYPASS** deja pasar la señal original compensada en latencia. **Encendido** apagado = silencio (y no gasta CPU).
- **Mix Global** mezcla la señal original (retrasada por la latencia) con la procesada.
- Los botones de navegación superiores **resaltan** la tarjeta correspondiente; todos los módulos están siempre visibles.
- El analizador superior muestra la **salida**; el inferior, la **entrada**.
- La ventana es redimensionable (proporción fija 1860:940), los controles se escalan sin deformarse; el tamaño se guarda en el proyecto.

## 4. Presets

Selector, anterior/siguiente, **Guardar** (pide un nombre) y **Cargar** (selector de archivos).
Los de usuario se guardan en `%APPDATA%\Flakito Gil Prod\VOCALS RD\Presets\*.vrdpreset` (XML legible) y aparecen en la lista.
Los presets no cambian Bypass, Encendido ni las ganancias de entrada/salida.
12 de fábrica: Dembow Dominicano, Reggaetón Moderno, Bachata Vocal, Rap Profesional, Trap Vocal, Voz Brillante,
Voz Cálida, Voz Natural, Vocal Estéreo, Voz Potente, Vocal Suave, Vocal Presente. Cada uno modifica ~50 parámetros reales.
El estado completo del plugin (parámetros, nombre de preset, tamaño de ventana) se guarda con el proyecto del DAW.

## 5. Estructura

```
CMakeLists.txt
Source/
  Parameters.h          IDs, rangos y layout de los 61 parámetros
  PluginProcessor.*     cadena de audio, latencia, estado, medidores
  PluginEditor.*        interfaz, presets, redimensionado
  PresetManager.*       presets de fábrica y de usuario
  UI/Components.h       perillas, tarjetas, medidores, analizador, look & feel
  DSP/PitchEngine.h     detector YIN, cambiador de tono, afinador y armonías
  DSP/Modules.h         compresor, calor, aire, doblar, eco, espacio
  DSP/Biquad.h          filtros y retardos sin reservas de memoria
  DSP/ScaleUtils.h      escalas y grados
tests/pitch_test.cpp       prueba numérica del motor de afinación (sin JUCE)
tests/processor_test.cpp   prueba de integración del procesador completo
.github/workflows/build.yml  compilación automática en Windows
```

## 6. Calidad de audio y tiempo real

- Sin reservas de memoria, bloqueos ni E/S en `processBlock`; los parámetros se leen de atómicos.
- Ganancias, mezclas y activación de módulos suavizadas (sin chasquidos). Protección anti-denormales.
- Bloques de cualquier tamaño (1 a miles de muestras); mono y estéreo.
- **Latencia fija:** ≈15 ms + 2 muestras (664 a 44,1 kHz; 722 a 48 kHz), informada al DAW para compensación automática. No cambia al activar/desactivar módulos.
- Salida con limitador suave de seguridad por encima de −0,9 FS.

## 7. Limitaciones (reales)

1. **Afinación/armonías en el dominio del tiempo.** Es un algoritmo real y propio (sin bibliotecas), pero no es Melodyne/Auto-Tune:
   no conserva formantes, por lo que correcciones grandes (más de ~4 semitonos) o armonías lejanas pueden sonar a "ardilla/monstruo".
   Funciona mejor con voz sola, monofónica y limpia. Con voces polifónicas, ruido fuerte o mucha reverb en la entrada, la detección falla.
2. **Procesa la voz como mono** en Afinar/Armonía (suma L+R); el resto de la cadena sí es estéreo.
3. **Calor sin sobremuestreo:** con Drive muy alto (>18 dB) puede haber algo de aliasing.
4. **Espacio** usa Freeverb: correcto y ligero, pero menos denso que reverbs comerciales. Room/Hall/Plate difieren en tiempo y brillo, no en algoritmo.
5. Un retune muy rápido (0 ms) produce el efecto "robot" intencionado; Retune Speed bajo + Humanize 0 = máximo efecto.
6. Mejora posible: integrar una librería de pitch-shifting con preservación de formantes (p. ej. *Signalsmith Stretch*, MIT, o *Rubber Band*, GPL/comercial).
   Solo hay que sustituir `PitchShifter`, el resto del motor se mantiene. Revisa siempre la licencia.

## 8. Licencias

- **JUCE 8** se distribuye bajo AGPLv3 *o* licencia comercial. Si vas a **vender o distribuir sin publicar el código**,
  necesitas una licencia comercial de JUCE (revisa las condiciones vigentes en juce.com antes de publicar).
- **VST® es marca registrada de Steinberg Media Technologies GmbH.** Para usar el logotipo/etiquetas VST3 revisa su acuerdo de licencia.
- El código propio de este proyecto no incluye bibliotecas de terceros distintas de JUCE.

## 9. Qué se ha verificado y qué no

Verificado automáticamente (en Linux x64, compilador GCC 13, con JUCE 8.0.6):
- Compila el VST3 sin errores ni avisos en el código propio y se enlaza el binario.
- `pitch_test`: detección y afinación con error < 3 cents; armonías (octava, tercera y quinta diatónicas) con error < 3 cents;
  sin efecto peine; paso transparente con el afinador desactivado (44,1 y 48 kHz).
- `processor_test`: los 12 presets procesan voz sintética a 44,1/48/96 kHz sin NaN/Inf ni picos > 1; guardado/recuperación del estado;
  presets de usuario; Encendido/Bypass; bloques de 1 a 5000 muestras.

**No verificado todavía (requiere tu equipo):** la compilación con MSVC en Windows, la carga en FL Studio/Cubase,
la apariencia exacta de la interfaz en pantalla, el consumo de CPU medido y la escucha subjetiva de calidad.
Haz esas pruebas con `VOCALS_RD_Standalone` y con tu DAW antes de publicar.
