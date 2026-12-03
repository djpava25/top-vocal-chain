# Top Vox Bot (AnalogHM) — channel strip vocal

Proyecto de Dj Pava Hm Music, corregido. Es un channel strip vocal de 4 módulos (C++17 + JUCE 8).

## Módulos

1. **DINÁMICA**: compuerta, compresor de dos etapas con 7 modos, COLOR (0–200 %) y de-esser con FOCO (2.5–11 kHz).
2. **TONO**: HPF (20–500 Hz) y LPF (2–20 kHz), 7 modos de color, GRAVES, MEDIOS, AGUDOS y AIRE.
3. **ESPACIO**: 14 modos de reverb con TIEMPO en segundos reales, delay sincronizado al BPM (1/16 a 1/1, ping-pong o mono), ducking separado para reverb y delay, y TONO del espacio.
4. **EFECTOS**: 11 modos (ensanchador, chorus, phaser, amplificador, teléfono, unísono, cinta, modulación extrema, analógico +, válvula +, cinta +) y REALCE.

Además: ruteo "Espacio al final" y "Tono al final", SOLO y ON por módulo, ENTRADA/SALIDA y APAGADO.

## Qué se corrigió

- **Nombre**: "Wall-E" es una marca de Disney/Pixar. Ahora se llama **Top Vox Bot**, de la marca AnalogHM, para poder venderlo sin problemas.
- **Presets**: al cambiar de preset quedaban valores del anterior (por ejemplo, el LPF a 4.5 kHz del teléfono). Ahora cada preset empieza limpio y se guarda con el proyecto.
- **Volumen de las saturaciones**: COLOR, los modos de tono y los efectos de saturación subían el volumen hasta +3 / +10 dB. Ahora suenan al mismo volumen y solo cambia el color.
- **Reverb**: sonaba demasiado fuerte y el TIEMPO no eran segundos. Ahora el TIEMPO es el tiempo real de caída y el nivel está controlado.
- **Chorus, ensanchador y modulación**: leían el retardo en muestras enteras y salían chasquidos. Ahora leen con interpolación, sin ruido.
- **Phaser**: en realidad era un flanger. Ahora es un phaser de verdad de 4 etapas.
- **Compuerta**: abría y cerraba en cada cruce por cero ("tartamudeaba"). Ahora sigue la envolvente.
- **De-esser**: usaba los tiempos del compresor. Ahora tiene tiempos propios.
- **Delay**: el ping-pong solo recibía el canal izquierdo, y el 1/1 a BPM bajo no cabía en memoria. Ahora recibe la voz completa, cabe en memoria y el tiempo se desliza sin clics.
- **APAGADO**: dejaba la ganancia de ENTRADA y hacía clic. Ahora pasa la señal original con un fundido corto y el programa lo usa como su bypass.
- **ENTRADA / SALIDA**: cambian sin ruido de escalones.
- **Seguro de salida**: no toca nada por debajo de +6 dBFS y nunca deja pasar más de +12 dBFS.
- **Compilación**:
  - parámetros con versión (lo pide AU);
  - runtime estático en Windows, para que no dependa de las DLL de Visual C++ (evita cierres en FL Studio);
  - no intenta copiar el plugin a la carpeta del sistema al compilar;
  - AU solo en Mac.
- **Ventana**: textos en español, la lista de presets sigue al programa y solo se redibujan los medidores (antes se redibujaba toda la ventana 30 veces por segundo).

## Cómo compilar

Requisitos: CMake 3.22+, Git y Visual Studio 2022 o 2026 (Windows) / Xcode (Mac).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

El plugin queda en `build/TopVoxBot_artefacts/Release/VST3/Top Vox Bot.vst3`.
