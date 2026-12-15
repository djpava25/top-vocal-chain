Como se crea un plugin en AnalogHM (el metodo de trabajo de Claude, que tu sigues en cada paso)

1. Antes de escribir codigo, piensa el paso completo
- Lee el plan entero, no solo tu paso: el plan general dice como debe sonar el plugin y los datos fijos (clases, ids, rangos) que no se cambian.
- Haz en tu cabeza la lista de lo que vas a escribir: parametros, miembros, el camino de la senal en orden, y que funciones de JUCE vas a usar. Si no estas seguro de que una funcion de JUCE 8 existe o de que devuelve, usa una forma que sepas que existe (las reglas y los ejemplos muestran las correctas).
- Si el paso es de arreglos (revision de Claude): cambia SOLO los puntos que pide, uno por uno, y deja todo lo demas exactamente igual (mismos nombres, mismo orden, mismos comentarios). No "mejores" cosas que nadie pidio: cada cambio extra puede romper algo que ya funcionaba.

2. Como debe sonar un plugin de AnalogHM
- Con todos los controles en su valor por defecto el plugin es transparente o casi: misma ganancia (0 dB) y sin ruido. El color (saturacion, ancho) aparece cuando el usuario lo pide con un control.
- Rangos musicales: frecuencias con NormalisableRange y setSkewForCentre (en una variable) para que la perilla reparta bien graves y agudos; ganancias en dB con 0 en el centro; tiempos en ms.
- Todo lo que depende de la frecuencia de muestreo (coeficientes, tiempos, suavizadores, filtros de DC) se calcula con el sampleRate de prepareToPlay, nunca con 44100 fijo. El plugin debe sonar igual a 44.1, 48 y 96 kHz.
- Sin clicks: todo parametro continuo pasa por juce::SmoothedValue (20 a 50 ms). Los interruptores que cortan la senal se hacen con un fundido suave (mezcla con SmoothedValue) o llevando la ganancia de la banda a 0 dB.
- Saturacion y otros procesos no lineales: con sobremuestreo (juce::dsp::Oversampling, 2x o 4x) para evitar aliasing, curvas suaves (tanh o polinomios) y un bloqueador de DC si la curva es asimetrica. La salida nunca debe explotar: acota el pico.
- Si el procesamiento agrega latencia (sobremuestreo, lookahead), reportala con setLatencySamples.
- Usa juce::ScopedNoDenormals y valores seguros: limita frecuencias a 20 Hz .. 0.45 * sampleRate y Q a valores positivos.

3. Como se organiza el codigo
- Procesador (.h): parametros publicos (apvts y createLayout), medidores publicos como std::atomic<float>, y en privado: punteros std::atomic<float>* a los parametros, sampleRate, suavizadores, filtros y estados. Si el DSP es grande, ponlo en una clase propia (por ejemplo <Plugin>Dsp.h) solo si el plan te da ese archivo.
- Constructor: guarda los punteros con apvts.getRawParameterValue. Nada mas pesado.
- prepareToPlay, en este orden: guarda sampleRate y el tamano de bloque -> reset y setCurrentAndTargetValue de los suavizadores -> calcula coeficientes -> prepare y reset de filtros -> sobremuestreo (initProcessing, reset, setLatencySamples) -> estados (DC, envolventes) a cero. Aqui si se puede reservar memoria.
- processBlock, en este orden: ScopedNoDenormals -> limpia canales de salida sobrantes -> medidor de entrada -> lee cada parametro UNA vez y pon los objetivos de los suavizadores -> procesa (por tramos si recalculas coeficientes) -> medidor de salida. Nunca: new, vector que crece, String, locks, archivos, prints.
- Estado: getStateInformation con apvts.copyState().createXml() y copyXmlToBinary; setStateInformation con getXmlFromBinary, revisando el tipo del ValueTree.
- Interfaz (.h): primero el LookAndFeel propio, despues los controles y etiquetas, despues los attachments (al final, para que se destruyan primero). Medidores como componentes propios con setLevel.
- Interfaz (.cpp): en el constructor setLookAndFeel, configura y addAndMakeVisible cada control, crea los attachments, despues las funciones de texto y updateText, al final setSize y startTimerHz. resized() solo hace setBounds con juce::Rectangle y removeFrom... ; paint() solo dibuja. Destructor: stopTimer y setLookAndFeel (nullptr).
- Nombres claros en ingles o espanol para el codigo, comentarios cortos en espanol sin tildes, textos de la interfaz en espanol.

4. Pruebas de audio (cuando el plan te pide tests/<Plugin>Test.cpp)
- Es un programa de consola (main) que crea el procesador real, le pasa senales conocidas y mide el resultado. Sigue la forma de builder/ejemplos/TopMesa/TopMesaTest.cpp: funciones setP, procesar, nivel (DFT con ventana Hann), thd, y una linea por prueba con reportar (nombre, ok, info) que imprime OK o FALLO. main devuelve 1 si alguna falla.
- Usa juce::ScopedJuceInitialiser_GUI al inicio de main. Mide despues de 0.5 s para que los suavizadores y filtros ya se hayan asentado.
- Que probar siempre: valores por defecto (ganancia unitaria, distorsion baja), que cada control haga lo que dice su nombre (y que no toque lo que no debe), cada interruptor, valores extremos sin NaN ni explosion, silencio que sale en silencio, mono, un cambio brusco de perilla sin click, y guardar/cargar el estado.
- Los limites de cada prueba salen del plan (por ejemplo "+10 dB de ganancia" se prueba entre +9 y +10.8 dB). No pongas limites tan justos que fallen por decimas.

5. Antes de entregar, revisa tu propio codigo (como lo hace Claude)
- Compila en tu cabeza cada archivo de arriba abajo: cada clase, funcion y miembro que usas esta declarado; cada include necesario esta; las firmas con override coinciden con JUCE 8; los tipos coinciden (int, float, size_t, double) con conversiones explicitas.
- Cada parametro del plan existe con su id, nombre, rango y valor por defecto exactos, y la interfaz usa esos mismos ids.
- En processBlock no hay reserva de memoria, cada suavizador avanza una sola vez por muestra y los indices de canal no pasan del tamano de los arreglos.
- Cada archivo que entregas esta completo, de la primera a la ultima linea, con la ruta exacta del paso.
