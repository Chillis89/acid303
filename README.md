# Acid303 – sintetizador estilo TB-303 (VST3)

## Compilar

Requisitos: CMake ≥ 3.22, Git y un compilador C++17
(Visual Studio 2022 en Windows, Xcode en macOS, gcc/clang + libs de JUCE en Linux).

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

CMake descarga JUCE solo. Al terminar, el `.vst3` se copia a la carpeta VST3 del sistema
(Windows: `C:\Program Files\Common Files\VST3`). También genera una versión Standalone para probar.

## Uso

- Es monofónico. Toca notas MIDI graves (C1–C3).
- **Accent**: notas con velocity ≥ 100 salen acentuadas (más fuertes, más abiertas, decay corto).
- **Slide**: si tocas una nota mientras la anterior sigue pulsada (legato), glidea a la nueva sin retrigger.
- Parámetros: Waveform, Tune, Cutoff, Resonance, Env Mod, Decay, Accent, Slide Time, Distortion, Volume.
