# Plan: Top Mesa
objetivo: TopMesa
producto: Top Mesa

Top Mesa es un ecualizador de consola de AnalogHM: tres bandas (graves, medios, agudos), un filtro paso alto y una etapa de saturacion de consola que se empuja con la perilla de entrada. Debe sonar musical y suave, como el canal de una mesa de mezcla. El nombre, los colores y el panel son propios de AnalogHM: no uses nombres, logos ni disenos de ninguna otra marca.

Datos fijos (no los cambies):
- Clase del procesador: TopMesaProcessor (TopMesa/Source/TopMesaProcessor.h/.cpp).
- Clase de la interfaz: TopMesaEditor (TopMesa/Source/TopMesaEditor.h/.cpp).
- Nombre que devuelve getName(): "Top Mesa".
- El archivo TopMesa/nemotron-plugin.cmake ya existe (lo escribio Claude) y compila esos 4 archivos.
- Parametros (id, nombre visible, rango, valor por defecto). Las frecuencias usan juce::NormalisableRange<float> con setSkewForCentre (centro indicado):
  - "input"   "Entrada"          -20 a +20 dB, paso 0.1, defecto 0
  - "hpfOn"   "Filtro IN"        booleano, defecto apagado
  - "hpfFreq" "Filtro frec"      20 a 500 Hz, paso 1, centro 100, defecto 80
  - "eqOn"    "EQ IN"            booleano, defecto encendido
  - "loGain"  "Graves ganancia"  -10 a +10 dB, paso 0.1, defecto 0
  - "loFreq"  "Graves frec"      40 a 800 Hz, paso 1, centro 180, defecto 120
  - "loBell"  "Graves campana"   booleano, defecto apagado (apagado = shelf, encendido = campana)
  - "midGain" "Medios ganancia"  -10 a +10 dB, paso 0.1, defecto 0
  - "midFreq" "Medios frec"      400 a 8000 Hz, paso 1, centro 1800, defecto 1500
  - "midQ"    "Medios ancho"     0.4 a 4.0, paso 0.01, centro 1.0, defecto 0.9 (Q de la campana)
  - "hiGain"  "Agudos ganancia"  -10 a +10 dB, paso 0.1, defecto 0
  - "hiFreq"  "Agudos frec"      800 a 15000 Hz, paso 1, centro 4000, defecto 8000
  - "hiBell"  "Agudos campana"   booleano, defecto apagado (apagado = shelf, encendido = campana)
- Etiquetas de unidad con juce::AudioParameterFloatAttributes().withLabel: "dB" en las ganancias y la entrada, "Hz" en las frecuencias, "Q" en midQ.

## Paso 1: Procesador de audio
archivos: TopMesa/Source/TopMesaProcessor.h, TopMesa/Source/TopMesaProcessor.cpp

Escribe el procesador completo.
- Hereda de juce::AudioProcessor. Buses: una entrada y una salida, estereo por defecto; acepta mono-mono y estereo-estereo.
- Miembros publicos: juce::AudioProcessorValueTreeState apvts { *this, nullptr, "TopMesa", createLayout() }; y static juce::AudioProcessorValueTreeState::ParameterLayout createLayout().
- Medidores publicos para la interfaz: std::atomic<float> inPeak { 0 }, outPeak { 0 }, satPeak { 0 }; (pico lineal del bloque, el mayor de los canales: inPeak a la entrada del plugin, satPeak justo antes de la saturacion, outPeak a la salida).
- Lee los parametros con punteros std::atomic<float>* guardados en el constructor (apvts.getRawParameterValue), nunca buscando el texto del id en processBlock.
- Orden de la senal: ganancia de entrada -> filtro paso alto -> graves -> medios -> agudos -> saturacion (con sobremuestreo 2x) -> bloqueador de DC.
- Filtros: usa juce::dsp::IIR::Filter<float>, un std::array<juce::dsp::IIR::Filter<float>, 2> por banda (uno por canal). Calcula los coeficientes con juce::dsp::IIR::ArrayCoefficients<float> (makeHighPass, makeLowShelf, makeHighShelf, makePeakFilter) y asignalos con *filtro.coefficients = arreglo; asi no se reserva memoria. NUNCA uses juce::dsp::IIR::Coefficients<float>::make... dentro de processBlock (reserva memoria).
  - Paso alto: 12 dB/oct, makeHighPass (sr, frec, 0.707f).
  - Graves: shelf con makeLowShelf (sr, frec, 0.6f, ganancia) o campana con makePeakFilter (sr, frec, 0.8f, ganancia) segun loBell.
  - Medios: siempre campana, makePeakFilter (sr, frec, midQ, ganancia).
  - Agudos: shelf con makeHighShelf (sr, frec, 0.6f, ganancia) o campana con makePeakFilter (sr, frec, 0.8f, ganancia) segun hiBell.
  - La ganancia es lineal: juce::Decibels::decibelsToGain (dB). Limita toda frecuencia con juce::jlimit (20.0f, (float) (sampleRate * 0.45), f).
- Suavizado sin clicks: juce::SmoothedValue de 30 ms para las tres ganancias, las tres frecuencias y midQ (las frecuencias con ValueSmoothingTypes::Multiplicative). Procesa el bloque en tramos de 32 muestras: al inicio de cada tramo avanza cada suavizador con skip (n), recalcula los coeficientes y luego filtra las muestras del tramo con processSample.
  - EQ IN apagado: el objetivo de las tres ganancias pasa a 0 dB (asi se apaga suave, sin otro interruptor).
  - Filtro IN: el paso alto se calcula siempre y se mezcla con un SmoothedValue de 20 ms (0 = sin filtro, 1 = filtrado), por muestra: x = x + mezcla * (filtrado - x).
- Entrada: ganancia en dB a lineal, SmoothedValue multiplicativo de 20 ms, aplicado por muestra.
- Saturacion de consola (la parte importante del sonido):
  - Sobremuestreo: std::unique_ptr<juce::dsp::Oversampling<float>> creado en prepareToPlay con (numCanales, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false), luego initProcessing (samplesPerBlock). Usa setLatencySamples (juce::roundToInt (oversampling->getLatencyInSamples())).
  - En processBlock: auto bloque = juce::dsp::AudioBlock<float> (buffer); auto alto = oversampling->processSamplesUp (bloque); aplica la curva a cada muestra de alto; oversampling->processSamplesDown (bloque).
  - Curva asimetrica suave con margen H = 2.0f y sesgo b = 0.08f: t0 = std::tanh (b); f(u) = (std::tanh (u + b) - t0) / (1.0f - t0 * t0); y = H * f (x / H). Con senal baja la ganancia es 1; con la entrada alta comprime y agrega armonicos pares.
  - Despues, bloqueador de DC por canal (filtro de un polo a 5 Hz: y = x - xAnterior + r * yAnterior, r = 1 - 2*pi*5/sr), porque la curva asimetrica genera DC.
- prepareToPlay: guarda sampleRate en un miembro, prepara y resetea todos los filtros, fija los suavizadores con reset (sr, tiempo) y setCurrentAndTargetValue con los valores actuales, calcula los coeficientes iniciales.
- Nada de reservar memoria, bloqueos ni prints en processBlock. Usa juce::ScopedNoDenormals. Limpia los canales de salida sobrantes.
- getStateInformation/setStateInformation con apvts.copyState()/replaceState() y XML.
- createEditor() devuelve new TopMesaEditor (*this); incluye "TopMesaEditor.h" solo en el .cpp. hasEditor true.
- Al final del .cpp: juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopMesaProcessor(); }
- getTailLengthSeconds 0, sin MIDI, un solo programa.

## Paso 2: Interfaz
archivos: TopMesa/Source/TopMesaEditor.h, TopMesa/Source/TopMesaEditor.cpp
leer: TopMesa/Source/TopMesaProcessor.h

Escribe la interfaz. Tamano fijo: setSize (760, 440).
- Estilo propio AnalogHM "mesa": panel pizarra (0xff262a30), franja superior de 44 px (0xff31363e) con "TOP MESA" a la izquierda (marfil 0xffe8dcc2, 20 px, negrita) y "EQ de consola  -  AnalogHM" a la derecha (gris 0xff9a9ca3, 13 px). Lineas verticales finas (0xff3a4048) separando las secciones.
- Cinco secciones de izquierda a derecha, cada una con su titulo arriba (marfil, 13 px, negrita, centrado): "ENTRADA", "FILTRO", "GRAVES", "MEDIOS", "AGUDOS". A la derecha, los medidores.
- Color de acento por seccion (arco de la perilla y boton encendido): ENTRADA y FILTRO marfil 0xffe8dcc2, GRAVES cobre 0xffd9774a, MEDIOS verde agua 0xff6fb3a8, AGUDOS azul claro 0xff8fa8d8.
- Perillas: juce::Slider RotaryHorizontalVerticalDrag con caja de texto debajo (TextBoxBelow, 64 x 18, sin borde). Encima de cada perilla un juce::Label pequeno (gris 0xff9a9ca3, 12 px, centrado): "Nivel", "Frec", "Ganancia", "Ancho Q".
- Contenido de cada seccion:
  - ENTRADA: perilla input ("Nivel"); debajo un LED redondo "SAT" que se enciende ambar (0xffffb347) con brillo proporcional a satPeak (apagado por debajo de 0.5 lineal, pleno en 1.5 o mas); abajo el boton "EQ IN" (eqOn).
  - FILTRO: perilla hpfFreq ("Frec"); debajo el texto fijo "12 dB/oct" en gris; abajo el boton "IN" (hpfOn).
  - GRAVES: perilla loFreq ("Frec"), perilla loGain ("Ganancia"), abajo el boton loBell.
  - MEDIOS: perilla midFreq ("Frec"), perilla midGain ("Ganancia"), perilla midQ ("Ancho Q").
  - AGUDOS: perilla hiFreq ("Frec"), perilla hiGain ("Ganancia"), abajo el boton hiBell.
- Botones: juce::TextButton con setClickingTogglesState (true), encendidos con el color de acento de su seccion y texto oscuro. Los botones loBell y hiBell muestran "SHELF" cuando estan apagados y "CAMPANA" cuando estan encendidos (cambia el texto en onStateChange y tambien al crear el editor).
- Textos de las cajas: usa textFromValueFunction y valueFromTextFunction (son miembros publicos de juce::Slider que se ASIGNAN: textFromValueFunction es std::function<juce::String (double)> y valueFromTextFunction es std::function<double (const juce::String&)>). Ponlos DESPUES de crear los attachments y luego llama updateText().
  - Ganancias y entrada: con signo y una decimal, "+2.5 dB", "-3.0 dB", "0.0 dB".
  - Frecuencias: menos de 1000 como entero "120 Hz"; desde 1000 en kHz con una decimal "2.5 kHz".
  - Ancho Q: dos decimales, "0.90".
- Conecta todo con juce::AudioProcessorValueTreeState::SliderAttachment y ButtonAttachment (declara los attachments en el .h DESPUES de los controles).
- LookAndFeel propio (clase dentro de TopMesaEditor.h que hereda de juce::LookAndFeel_V4) con drawRotarySlider: circulo oscuro (0xff1a1d22) con borde fino, riel del arco gris oscuro, arco del valor con el color de acento (guardalo en la propiedad del slider: slider.getProperties()["accent"] como juce::int64 del ARGB) y una linea indicadora marfil. En JUCE el angulo 0 esta arriba y crece en sentido del reloj: el punto es x = centro.x + radio * std::sin (angulo), y = centro.y - radio * std::cos (angulo). Las perillas de ganancia (rango con 0 en el centro) dibujan el arco desde el centro (las 12) hasta el valor. Pon setLookAndFeel (nullptr) en el destructor antes de destruir el LookAndFeel.
- Medidores a la derecha: dos barras verticales "Entrada" y "Salida" en dB de -60 a +6, que leen inPeak y outPeak, con riel oscuro (0xff101114) de todo el alto, barra verde (0xff7fbf7f) que pasa a ambar sobre -6 dB y a rojo sobre 0 dB, y la etiqueta abajo (10 px, usando el ancho completo del componente). Actualizalos con un juce::Timer a 30 Hz, con caida suave (cada tick: mostrado = max (nuevo, mostrado * 0.85)).
- Fuentes: usa juce::Font (juce::FontOptions (tamano, estilo)). No uses los constructores obsoletos de juce::Font.
- resized(), exacto, con juce::Rectangle y removeFrom... (sin numeros calculados a mano):
  - auto area = getLocalBounds().withTrimmedTop (44).reduced (14);
  - auto meters = area.removeFromRight (84); area.removeFromRight (14); en meters, inMeter = meters.removeFromLeft (meters.getWidth() / 2).reduced (4, 0); outMeter = meters.reduced (4, 0).
  - Parte area en cinco columnas iguales: const int w = area.getWidth() / 5; para cada una auto col = area.removeFromLeft (w).reduced (6, 0); guarda los rectangulos de columna para dibujar los separadores en paint().
  - En cada columna: titulo = col.removeFromTop (22); boton = col.removeFromBottom (30) reducido a 26 de alto; col.removeFromBottom (8); lo que queda se parte en tres filas iguales con const int h = col.getHeight() / 3; fila = col.removeFromTop (h). En cada fila la etiqueta va en fila.removeFromTop (16) y la perilla en el resto.
  - Filas: ENTRADA (Nivel, LED SAT, vacia), FILTRO (Frec, texto "12 dB/oct", vacia), GRAVES (Frec, Ganancia, vacia), MEDIOS (Frec, Ganancia, Ancho Q), AGUDOS (Frec, Ganancia, vacia). Botones abajo: ENTRADA "EQ IN", FILTRO "IN", GRAVES loBell, MEDIOS ninguno, AGUDOS hiBell.
- Todos los textos en espanol.
