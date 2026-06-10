# ETHERNAL — Granular Synthesizer VST3

Puerto C++ del Ethernal granular synth. Corre en FL Studio, Ableton, Bitwig, Reaper, y cualquier DAW que soporte VST3 / AU.

---

## Requisitos

| Herramienta | Versión mínima |
|-------------|----------------|
| CMake       | 3.15           |
| Git         | cualquiera     |
| C++ compiler| C++17          |
| **Windows** | Visual Studio 2019+ (con "Desktop C++") |
| **Mac**     | Xcode 13+ (con Command Line Tools) |
| **Linux**   | GCC 9+ o Clang 10+, + libasound2-dev, libgtk-3-dev, libwebkit2gtk-4.0-dev |

---

## Build — Windows (VST3)

```bat
git clone https://github.com/tu-usuario/ethernal-vst.git
cd ethernal-vst
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

El `.vst3` queda en:
```
build\Ethernal_artefacts\Release\VST3\Ethernal.vst3
```

Copiarlo a:
```
C:\Program Files\Common Files\VST3\
```

---

## Build — macOS (VST3 + AU)

```bash
git clone https://github.com/tu-usuario/ethernal-vst.git
cd ethernal-vst
cmake -B build -G Xcode
cmake --build build --config Release
```

O desde Xcode: `open build/Ethernal.xcodeproj`

El `.vst3` queda en:
```
build/Ethernal_artefacts/Release/VST3/Ethernal.vst3
```

Copiarlo a:
```
~/Library/Audio/Plug-Ins/VST3/
```

---

## Build — Linux (VST3)

```bash
sudo apt install libasound2-dev libgtk-3-dev libwebkit2gtk-4.0-dev libcurl4-openssl-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -- -j$(nproc)
```

---

## Cómo usar en FL Studio

1. Copiar `Ethernal.vst3` a la carpeta VST3 del sistema (ver arriba).
2. En FL Studio: **Options → Manage plugins → Scan**.
3. Buscar "Ethernal" en el browser y arrastrar a una pista.
4. En el plugin: **arrastrar un archivo de audio** (WAV / AIFF / FLAC / OGG) directo a la ventana, o usar el botón **LOAD FILE**.
5. Ajustar los parámetros:

---

## Parámetros

### GRAIN ENGINE
| Knob | Rango | Descripción |
|------|-------|-------------|
| GRAIN | 100–3000 ms | Duración de cada grano |
| DENSITY | 1–30 | Cuántos granos por segundo |
| SPREAD | 0–1 | Dispersión aleatoria dentro de la región |
| TONE | 0–1 | Filtro lowpass por grano (oscuro → brillante) |
| VOLUME | 0–1 | Ganancia de salida |

### FX + STEREO
| Knob | Rango | Descripción |
|------|-------|-------------|
| REVERB | 0–0.95 | Mezcla de reverb algorítmico |
| DELAY | 0.01–2 s | Tiempo de delay estilo tape |
| FEEDBK | 0–0.9 | Retroalimentación del delay |
| WIDTH | 0–1 | Amplitud del campo estéreo |
| STEREO MODE | botón | Cicla entre CLOUD / TIDES / FLUX |

### REGION (waveform)
- **Handles verdes**: arrastrar para definir el loop region
- **Drag dentro de la región**: mover toda la región
- **Click fuera**: re-centrar la región en ese punto

---

## Modos estéreo

- **CLOUD** — pan aleatorio por grano, similar a reverb espacial
- **TIDES** — barrido sinusoidal lento (≈ 0.05 Hz)
- **FLUX** — random walk, movimiento orgánico impredecible

---

## Arquitectura técnica

- **Motor**: C++17 + JUCE 7
- **Grain pool**: 64 granos simultáneos, Hanning window
- **Thread safety**: double-buffer lock-free para el audio source
- **Filtro por grano**: one-pole lowpass (`fc = 60 × 250^tone Hz`)
- **Pan igual-potencia**: `L = sqrt(0.5×(1-pan))`, `R = sqrt(0.5×(1+pan))`
- **Reverb**: `juce::dsp::Reverb` (Schroeder/Moorer algorítmico)
- **Delay**: circular buffer estéreo con LP en el feedback
- **Estado**: parámetros + ruta del archivo guardados con el proyecto DAW
