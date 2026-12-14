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

## Paso 3: Arreglos del procesador (revision de Claude)
archivos: TopTrim/Source/TopTrimProcessor.h, TopTrim/Source/TopTrimProcessor.cpp

Claude reviso tu codigo del paso 1. Compila, pero tiene estos errores. Corrige SOLO esto y deja el resto igual:
1. Graves en mono roto: nunca llamas a setType(), asi que los cuatro filtros son pasabajos y la salida pierde los agudos. En prepareToPlay pon lowpassL/lowpassR con juce::dsp::LinkwitzRileyFilterType::lowpass y highpassL/highpassR con ::highpass. Llama tambien a reset() de los cuatro en prepareToPlay y cuando monolow pasa de 0 a encendido. Limita la frecuencia con juce::jlimit (20.0f, (float) (sampleRate * 0.45), monoLow); guarda sampleRate en un miembro.
2. Bypass lento: bypassSmooth.getNextValue() se llama una sola vez por bloque, asi que el fundido tarda segundos. Haz la mezcla de bypass dentro del bucle de muestras, con un getNextValue() por muestra (L y R usan el mismo valor).
3. Nada de reservar memoria en processBlock: cambia dryBuffer.makeCopyOf (buffer) por un copyFrom canal por canal, y en prepareToPlay reserva dryBuffer con el numero de canales de salida (minimo 2). Si el bloque que llega es mas grande que el buffer reservado, salta el fundido de bypass en ese bloque (sin reservar).
4. Lee los parametros con punteros std::atomic<float>* guardados en el constructor (apvts.getRawParameterValue), no buscando el texto del id en cada bloque.
5. Ganancia: agrega juce::AudioParameterFloatAttributes().withLabel ("dB"); ancho con withLabel ("%"); graves mono con withLabel ("Hz"). Los id y rangos no cambian.
6. Correlacion: acumula en double, no en float.

## Paso 4: Arreglos de la interfaz (revision de Claude)
archivos: TopTrim/Source/TopTrimEditor.h, TopTrim/Source/TopTrimEditor.cpp
leer: TopTrim/Source/TopTrimProcessor.h

Claude reviso tu interfaz del paso 2 con una foto. Compila, pero tiene estos errores. Corrige SOLO esto y deja el estilo igual:
1. La linea indicadora de la perilla apunta a otro lado. En JUCE el angulo 0 esta arriba (las 12) y crece en sentido del reloj, asi que el punto es x = centro.x + radio * std::sin (angulo), y = centro.y - radio * std::cos (angulo). La linea debe terminar donde termina el arco dorado.
2. Las perillas no tienen nombre. Agrega un juce::Label encima de cada perilla con "Ganancia", "Ancho" y "Graves mono" (gris claro 0xff9a9ca3, 13 px, centrado).
3. Textos de las cajas: Ganancia con una decimal y " dB" (ej. "2.5 dB"), Ancho como entero con " %", Graves mono como entero con " Hz" y solo "Apagado" cuando vale 0 (sin el numero). Usa textFromValueFunction y valueFromTextFunction, puestos DESPUES de crear los attachments, y luego llama updateText(). Quita el onValueChange y el cambio de sufijo en timerCallback.
4. Medidores de entrada y salida: la barra de color debe crecer desde abajo de un riel oscuro que ocupe todo el alto del medidor, con la etiqueta abajo. Muestra el riel aunque no haya senal. Usa 0xff101114 para el riel.
5. Hay un hueco vacio abajo. Reparte el alto: perillas con su etiqueta arriba, botones abajo pegados al borde inferior (12 px de margen), medidores ocupando todo el alto a la derecha (entrada y salida lado a lado arriba, correlacion abajo).
6. Quita los constructores de juce::Font que JUCE 8 marca como obsoletos: usa juce::Font (juce::FontOptions (tamano, estilo)) y juce::FontOptions().withName (juce::Font::getDefaultMonospacedFontName()) donde haga falta.

## Paso 5: Arreglar la compilacion y los medidores (revision de Claude)
archivos: TopTrim/Source/TopTrimEditor.h, TopTrim/Source/TopTrimEditor.cpp
leer: TopTrim/Source/TopTrimProcessor.h

Claude reviso el paso 4. Las perillas ya se ven bien (nombres, unidades e indicador correctos), pero el .cpp NO compila y los medidores salen mal. Corrige SOLO esto:
1. Error de compilacion: juce::Slider no tiene setTextFromValueFunction ni setValueFromTextFunction. En JUCE 8 son miembros publicos que se asignan: textFromValueFunction es std::function<juce::String (double)> (la lambda recibe solo double, sin int) y valueFromTextFunction es std::function<double (const juce::String&)>. Ejemplo: gainSlider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " dB"; }; Haz lo mismo en las tres perillas y deja el updateText() despues.
2. El tamano debe ser 520 x 300 exacto: setSize (520, 300). Ahora dice 320.
3. Reescribe resized() con esta distribucion exacta, usando juce::Rectangle y removeFrom..., sin numeros sueltos calculados a mano:
   - auto area = getLocalBounds().withTrimmedTop (44).reduced (12);
   - auto meters = area.removeFromRight (124); area.removeFromRight (12);
   - En meters: corrMeter ocupa meters.removeFromBottom (64); luego meters.removeFromBottom (8); lo que queda se parte en dos columnas iguales con 8 px de separacion: inMeter a la izquierda, outMeter a la derecha (todo el alto que queda).
   - En area: los botones van en area.removeFromBottom (32) partidos en tres partes iguales con 8 px entre ellos; luego area.removeFromBottom (8).
   - Lo que queda de area se parte en tres columnas iguales; en cada columna la etiqueta va en columna.removeFromTop (18) y la perilla en el resto.
4. LevelMeter: dibuja la etiqueta usando el ancho completo del componente (no el area reducida) con letra de 10 px, para que "Entrada" no salga cortado. El riel y la barra quedan dentro del area reducida, encima de la etiqueta.
