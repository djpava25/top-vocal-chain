# Plan: Top Trim
objetivo: TopTrim
producto: Top Trim

Top Trim es un plugin de utilidad de AnalogHM para poner al principio o al final de una pista: ajusta el nivel, el ancho estereo, la fase y pone los graves en mono. Es el primer plugin de prueba del AnalogHM Plugin Builder, asi que debe ser simple, limpio y muy estable.

Datos fijos (no los cambies):
- Clase del procesador: TopTrimProcessor (TopTrim/Source/TopTrimProcessor.h/.cpp).
- Clase de la interfaz: TopTrimEditor (TopTrim/Source/TopTrimEditor.h/.cpp).
- Nombre que devuelve getName(): "Top Trim".
- El archivo TopTrim/nemotron-plugin.cmake ya existe (lo escribio Claude) y compila esos 4 archivos.
- Parametros (id, nombre visible, rango, valor por defecto):
  - "gain"   "Ganancia"    -24 a +24 dB, paso 0.1, defecto 0
  - "width"  "Ancho"       0 a 200 %, paso 1, defecto 100 (0 = mono, 100 = original, 200 = el doble de lados)
  - "monolow" "Graves mono" 0 a 300 Hz, paso 1, defecto 0 (0 = apagado; si no, todo lo que esta debajo de esa frecuencia queda en mono)
  - "phaseL" "Fase L"      booleano, defecto apagado (invierte la polaridad del canal izquierdo)
  - "phaseR" "Fase R"      booleano, defecto apagado
  - "bypass" "Bypass"      booleano, defecto apagado (no uses el bypass del host, este es propio y suave)

## Paso 1: Procesador de audio
archivos: TopTrim/Source/TopTrimProcessor.h, TopTrim/Source/TopTrimProcessor.cpp

Escribe el procesador completo.
- Hereda de juce::AudioProcessor. Buses: una entrada y una salida, estereo por defecto; acepta mono-mono y estereo-estereo.
- Miembro publico: juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopTrim", createLayout() }; y static juce::AudioProcessorValueTreeState::ParameterLayout createLayout().
- Medidores publicos para la interfaz: std::atomic<float> inPeak { 0 }, outPeak { 0 }; (pico lineal del bloque, el mayor de los canales) y std::atomic<float> correlation { 1 }; (correlacion L/R de la salida entre -1 y 1, solo si es estereo; en mono deja 1).
- Orden en processBlock: fase L/R -> graves en mono -> ancho (mid/side) -> ganancia -> mezcla de bypass.
- Graves en mono: usa juce::dsp::LinkwitzRileyFilter<float> (un pasabajos y un pasaltos por canal, misma frecuencia). La parte baja de L y R se reemplaza por su promedio y se suma de nuevo con la alta. Si monolow es 0, salta este bloque. Actualiza la frecuencia solo cuando cambie.
- Ancho: mid = (L+R)/2, side = (L-R)/2 * ancho/100; L = mid+side, R = mid-side. Solo en estereo.
- Ganancia, ancho y bypass suavizados con juce::SmoothedValue (20 ms). El bypass hace un fundido de 20 ms entre la senal seca (copia de la entrada, en un buffer reservado en prepareToPlay) y la procesada.
- getStateInformation/setStateInformation con apvts.copyState()/replaceState() y XML.
- createEditor() devuelve new TopTrimEditor (*this); incluye "TopTrimEditor.h" solo en el .cpp.
- Al final del .cpp: juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopTrimProcessor(); }
- getTailLengthSeconds 0, sin MIDI, un solo programa.

## Paso 2: Interfaz
archivos: TopTrim/Source/TopTrimEditor.h, TopTrim/Source/TopTrimEditor.cpp
leer: TopTrim/Source/TopTrimProcessor.h

Escribe la interfaz. Tamano fijo 520 x 300.
- Fondo gris grafito oscuro (0xff1c1d21) con una franja superior de 44 px un poco mas clara, el texto "TOP TRIM" a la izquierda y "AnalogHM" a la derecha en dorado suave (0xffd8b36a).
- Tres perillas grandes (juce::Slider RotaryHorizontalVerticalDrag, con caja de texto debajo): Ganancia, Ancho, Graves mono. Cuando Graves mono esta en 0 la caja de texto muestra "Apagado".
- Tres botones tipo interruptor (juce::TextButton con setClickingTogglesState): "FASE L", "FASE R", "BYPASS". Encendidos en dorado.
- Conecta todo con juce::AudioProcessorValueTreeState::SliderAttachment y ButtonAttachment (declara los attachments despues de los controles).
- Un LookAndFeel propio sencillo (juce::LookAndFeel_V4) que dibuja las perillas como circulo oscuro con un arco dorado del valor y una linea indicadora. Pon setLookAndFeel(nullptr) en el destructor antes de destruir el LookAndFeel.
- A la derecha, dos barras verticales de nivel (entrada y salida) en dB de -60 a 0 que leen inPeak y outPeak, y debajo un indicador horizontal de correlacion de -1 a +1 (rojo si es menor que 0). Actualizalos con un juce::Timer a 30 Hz, con caida suave.
- Todos los textos en espanol.
