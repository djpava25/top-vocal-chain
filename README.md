# Top Vocal Chain + Top Tune + Top Summing

Este repositorio contiene **treinta y nueve plugins** (VST3 para Windows y macOS, + AU en macOS): **Top Vocal Chain**, **Top Vocal Chain V2**, **Top Vocal Galaxy** (antes Top Vocal Chain V3), **Top Tune**, **Top Tune 2**, **Top Summing**, **Top Strip 737**, **Top Strip 737 V2**, **Top Strip 737 V3**, **Top Drums**, **Top Blue Comp**, **Top Choir**, **Top Voice MIDI**, **Top Note Editor**, **Top Smooth**, **Top Master**, **Top Rack**, **Top Console B**, **Top Console E**, **Top Meter**, **Top Mini CH**, **Top Mic Collection**, **Top Locker**, **Top EQ-1A**, **Top 73**, **Top 73 V2**, **Top VoxStrips** (antes 6961P), **Top 3A**, **Top 76**, **Top Spectra EQ**, **Top Furia**, **Top Taller**, **Top Bus Bot**, **Top Vox Bot**, **Top Multibanda**, **Top Vox Prime**, **Top Mix Check**, **Top Supernova** y **Top Expansion**.

---

## Top Vocal Chain

Plugin **VST3** (Windows y macOS, + AU en macOS) con una cadena vocal completa en un solo plugin:

**Autotune → Preamp → EQ → Compresor → Wider → Delay → Reverb**, más una perilla **IA Voice** que escucha tu voz y ajusta la cadena sola.

Interfaz estilo tira de consola (diseño original), escalable de 100 % a 200 % y con módulos que se pueden ocultar: módulos verticales lado a lado, perillas con tapa de color por función, botones IN iluminados, pantallas ámbar, curva del EQ en vivo, medidores LED de entrada/salida/GR y fader de salida. Doble clic en una perilla la regresa a su valor por defecto; al girarla se muestra su valor exacto.

## Módulos

| Módulo | Controles |
|---|---|
| **Input / Output** | Faders con vúmetro |
| **Autotune** | Motor natural que conserva los formantes. Tonalidad + escala (Cromática, Mayor, Menor natural, Menor armónica, Pentatónicas, Blues) con **AUTO KEY** (detecta la tonalidad cantando). Modos **NATURAL** y **ROBOTIC**. Retune Speed, Amount, **Humanize** (notas largas más naturales), **Flex-Tune** (solo afina al acercarse a la nota), **Formant** (±5 st), **Transpose** (±12 st), **Vibrato**, **Tracking** y **LOW LAT** (~14 ms para grabar). Pantalla con nota objetivo, nota cantada, Hz, desviación en cents, indicador de voz y de afinación |
| **IA Voice** | Perilla *Inteligencia* (0–100 %), *Escuchar*, *Reset*. Botón **ANALIZAR VOZ**: cantas ~8 s y abre un informe (registro vocal Bajo/Barítono/Tenor/Contralto/Mezzosoprano/Soprano, frecuencia media, tonalidad, nivel, dinámica, resonancias, sibilancia, presencia, graves, ruido) con el botón **APLICAR RECOMENDACIONES** |
| **Preamp** | 8 modelos: **Clean** (transparente), **Tube** (armónicos cálidos), **Vintage** (saturación suave), **Modern** (brillante y limpio), **Tape** (compresión de cinta), **Transformer** (color de hierro), **Transistor**, **Diode**. Drive, Warmth, Trim, Input. Oversampling 2x |
| **EQ** | 4 modelos (Limpio, estilo Neve 1073, API 550/5500, Pultec EQP-1A). **Gráfica grande** con la curva real en vivo, **puntos arrastrables** (rueda del mouse en MID = Q, doble clic = reset) y valores al pasar el mouse. Low Cut y **High Cut** con pendientes de 6/12/18/24 dB/oct, Low, Mid (frecuencia, ganancia, Q), Presence, Air |
| **Compresor** | 7 modos: **Clean VCA**, **Vintage Opto**, **FET Punch**, **Vari-Mu Glue**, **LA Vocal**, **Fast**, **Smooth**. Threshold, Ratio, Attack, Release, **Knee**, Makeup, **Mix** (paralela), **filtro HPF del detector** y **sidechain externo**. **Curva de compresión** en vivo y medidores IN / GR / OUT |
| **Stereo Lab** | 5 efectos (**Wide**, **Chorus**, **Double**, **Shift**, **Dimension**) con perilla Efecto, **Width 0–200 %**, **Mix**, botón **MONO**, modo **SAFE VOCAL** (graves siempre en mono y **corrección automática de fase**: si la correlación se vuelve negativa, cierra el ancho solo y lo devuelve cuando la fase está bien; la pantalla muestra "AUTO FASE -x%") y medidor de **correlación** con aviso de **problema de fase** |
| **Delay / Reverb** | Un módulo con dos pestañas. **Delay**: Time, Feedback, Mix, Width, Lo Cut, Hi Cut, Saturation, Modulation, Ducking, Sync (1/2 … 1/16, con puntillo y tresillo), Ping Pong. **Reverb**: tipos **Room, Plate, Hall, Chamber, Vocal Plate**, Pre-delay, Decay, Size, Damping, Early Reflections, Diffusion, Lo Cut, Hi Cut, Ducking, Width, Mix |
| **Meters** | Peak hold, **True Peak**, RMS, **LUFS momentáneo e integrado**, aviso de clip, correlación y medidores IN/OUT/GR. Clic en la pantalla para resetear |

Cada módulo tiene su botón **IN** (verde = activo, gris = apagado, naranja = saturando). Los módulos se pueden ocultar desde **MÓDULOS** y la ventana tiene tamaños 100/125/150/200 %.

### Flujo de trabajo (barra superior y módulo OUTPUT)

| Función | Qué hace |
|---|---|
| **Tamaño 100 / 125 / 150 / 200 %** | Agranda toda la interfaz sin perder nitidez |
| **MÓDULOS** | Oculta los módulos que no usas; el resto se reacomoda y la ventana se achica |
| **IN de cada módulo** | Verde = activo, gris = apagado (el módulo se ve atenuado), naranja = saturando |
| **Bypass sin clicks** | Encender/apagar cualquier módulo hace un fundido de 20 ms |
| **UNDO / REDO / RESET** | Deshacer, rehacer y volver a los ajustes por defecto |
| **A / B / COPIAR** | Dos juegos de ajustes para comparar cadenas; COPIAR pasa el actual a la otra ranura |
| **MANTENER: ORIGINAL** | Mientras lo mantienes pulsado escuchas la voz original **al mismo volumen** que la procesada |
| **BYPASS** | Bypass general de toda la cadena (sin clicks y alineado con la latencia) |
| **DRY / WET** | Mezcla general entre la voz original y la procesada |
| **LIMIT -0.3 dB** | Limitador de salida opcional |
| **Medidores** | Clic en un medidor para resetear el pico; CLIP se enciende en rojo si la salida satura |

### Modelos analógicos

**Saturación (Preamp)**
- **Clean:** solo ganancia, transparente.
- **Tube:** cálida, armónicos pares e impares. *Warmth* = más asimetría (más pares).
- **Vintage:** saturación suave, cuerpo en medios-graves y agudos redondeados.
- **Modern:** brillante y limpio, graves firmes.
- **Tape:** comprime suave y redondea los agudos como una cinta. *Warmth* = más oscura.
- **Transformer:** satura sobre todo los graves ("hierro"); da cuerpo sin ensuciar.
- **Transistor:** armónicos impares, más filo y mordida.
- **Diode:** asimétrico y agresivo, para efectos y rap duro.

**Compresor**
- **Clean VCA:** transparente, respeta Attack y Release tal cual.
- **LA Vocal:** opto más rápido y denso, deja la voz al frente.
- **Fast:** ataque y release rapidísimos para controlar picos.
- **Smooth:** detección lenta, compresión muy suave.
- **Opto (estilo LA-2A):** lento y musical; cuanto más comprime, más lento suelta. Color de válvula suave.
- **FET (estilo 1176):** atrapa los picos en ~1 ms, agresivo y con presencia. Attack se vuelve 10 veces más rápido.
- **Vari-Mu (estilo Fairchild):** el ratio sube con el nivel; "pega" la voz de forma muy suave.

**EQ**
- **Limpio (Digital):** preciso, sin color.
- **Británico (estilo Neve 1073):** frecuencias por pasos como el original (Mid: 360, 700, 1.6k, 3.2k, 4.8k Hz; Low Cut: 50/80/160/300 Hz a 18 dB/oct), curvas anchas y color de transformador.
- **Americano (estilo API 550/5500):** "Q proporcional": cuanto más subes, más estrecha la curva. Mid por pasos (400, 800, 1.5k, 3k, 5k Hz). Punch y color.
- **Pasivo (estilo Pultec EQP-1A):** al subir **Low** hace el famoso "truco Pultec" (realce de graves + corte encima, graves grandes sin barro). Presencia amplia en 8 kHz, aire sedoso y color de válvula.

> Son modelos inspirados en el carácter de esos equipos; no son emulaciones oficiales ni están afiliados a sus fabricantes.

### Novedades: visuales premium, más procesamiento y funciones de estudio

**Controles y pantalla**
- Perillas con aro metálico, anillo LED que sigue el valor (desde el centro en las bipolares) y el valor exacto mientras las tocas.
- **Doble clic** en una perilla = escribir el valor exacto · **Shift** al arrastrar = ajuste fino · rueda del mouse = ajuste fino · **Alt+clic** = valor por defecto.
- Tooltips profesionales en todos los controles.
- **Analizador de espectro** en el EQ (POST o PRE + POST).
- **Gráfico de afinación en vivo** en el Autotune: la voz que entra (ámbar) y la corregida (verde) sobre las notas de la escala.
- **Imagen estéreo** semicircular en Stereo Lab con medidor de ancho, **MONO CHECK** y aviso de compatibilidad mono.

**Procesamiento**
- Compresor: nuevos modos **Tube** y **Modern Digital** (auto-release), zona de knee en la curva y gráfico de reducción de ganancia en el tiempo (se ve el Attack y el Release).
- Preamp: botón **ANALOG** (tolerancias de componentes y ruido de fondo muy bajo) e indicador **SAT** verde / amarillo / rojo.
- EQ: banda MID **Bell / Notch**, modo **Stereo / Mid / Side**, **SOLO MID** y **EQ dinámico** (DYNAMIC + DYN THR).
- Delay: tipos **Digital, Tape, Analog, Slap**, **TAP tempo** y gráfico de las repeticiones.
- Reverb: tipos nuevos **Vintage** y **Modern** y gráfico de reflexiones y cola.

**Funciones de estudio**
- **PRESET BROWSER**: presets por género, artista, tipo de voz y estilo de mezcla, más tus presets guardados.
- **MIDI Learn**: clic derecho en una perilla → MIDI Learn → mueve un control de tu teclado MIDI (se guarda con el proyecto).
- **OPCIONES**: calidad **Eco / Normal / High** (oversampling 1x / 2x / 4x), tema **Hardware / Oscuro**, quitar MIDI, **exportar / importar configuración** (.tvcconfig).
- Indicador de **latencia** y calidad en la barra superior.

### VOCAL AIR (aire sedoso y riqueza armónica)
Módulo después del compresor, con diseño propio:
- **MID AIR**: presencia aireada alrededor de 5 kHz (hasta +8 dB).
- **HIGH AIR**: aire arriba del todo, centrado por defecto en **20 kHz**, con una curva muy suave (6 dB/oct) que sube poco a poco desde ~8 kHz: abre la voz sin hacerla chillona (hasta +12 dB).
- **AIR FREQ**: dónde se centra el aire (8–20 kHz).
- **HARMONICS**: genera armónicos **2º y 3º reales** de la zona 2.5–7 kHz que rellenan 5–20 kHz (polinomios de Chebyshev: solo esos armónicos, sin aliasing). Da riqueza armónica, no solo brillo.
- **SILK**: más armónico par (cálido y sedoso) y redondea los picos del aire.
- **SMOOTH**: baja el aire automáticamente en las "S" para que no pique.
- **TRIM**: volumen de salida del módulo.

## Presets

Incluye 18 presets de fábrica: *Default, Dominican Dembow, Trap Aggressive, Modern Reggaeton, Bad Bunny Style, El Alfa Style, Melodic Trap, Clean Pop Vocal, R&B Smooth, Rap Punch, Drill Vocal, Bachata Modern, Studio Clean, Clásico Neve + 1176, Pultec + LA-2A (Suave), API + Cinta (Punch), Lo-Fi, Podcast / Voz Hablada*.

> Los presets "Style" son ajustes inspirados en el sonido general de esos géneros/artistas. No están afiliados ni aprobados por ellos.
Con **GUARDAR** / **CARGAR** guardas tus propios presets (`.tvcpreset`) en `Documentos/Top Vocal Chain/Presets`.

## Cómo funciona la perilla IA Voice

Es un motor de **análisis adaptativo en tiempo real** (no una red neuronal). Mientras cantas mide:

- nivel de la toma → ajusta la ganancia de entrada (gain staging a ~-20 dBFS RMS)
- exceso de graves → sube el Low Cut
- "barro" 200–500 Hz → recorta en 330 Hz
- falta o exceso de brillo → ajusta Presencia y Aire
- sibilancia 5–9 kHz → de-esser en 7 kHz
- rango dinámico → baja el threshold y sube el ratio del compresor
- qué tan desafinado cantas → acelera el autotune

La perilla decide **cuánto** de esas correcciones se aplica (0 % = solo tus ajustes, 100 % = corrección completa). Ignora los silencios. Apaga *Escuchar* para congelar el análisis; *Reiniciar* lo empieza de cero.

## Top Tune

Afinador vocal en tiempo real con cambio de tono y de formantes.

| Función | Qué hace |
|---|---|
| **Corrección en tiempo real** | Afina mientras grabas. Tonalidad + escala (Cromática, Mayor, Menor, Menor Armónica, Pentatónicas, Blues, Personalizada) |
| **Estilos naturales** | *Natural* (respeta vibrato y deslizamientos), *Expresivo* (melodías rápidas), *Sostenido* (solo afina las notas largas) |
| **Velocidad / Cantidad** | Velocidad 0 ms = efecto duro tipo trap; valores altos = corrección suave |
| **Pitch Shift + Fino** | ±12 semitonos y ±100 cents, conservando los formantes (sin voz de "ardilla"). Con **Mix** al 50 % creas armonías |
| **Formant** | ±5 semitonos: cambia el carácter de la voz (más grave/más aguda) sin cambiar la nota |
| **MIDI Repitch** | Toca una nota en tu teclado MIDI y la voz canta esa nota |
| **MIDI Escala** | Toca las notas de tu escala en el teclado MIDI y la voz queda fija a esas notas |
| **Detector de tonalidad** | Pulsa *Detectar tonalidad*, canta o reproduce la pista unos segundos y pulsa *Aplicar* |
| **Teclado de escala** | Haz clic en las teclas para crear tu propia escala |
| **Modo Live** | Latencia de ~6 ms para monitorear mientras grabas (sin control de formantes). Modo normal: ~36 ms, compensados por el DAW |
| **Gráfica de tono** | Gris = tu voz, verde = salida afinada |

**Sidechain del compresor en FL Studio:** en el Mixer, envía la pista que debe controlar la compresión a la pista de la voz con *Sidechain to this track*; luego activa **SIDECHAIN EXT** en el compresor.

**MIDI en FL Studio:** en el plugin abre el menú de engranaje (*Wrapper settings*), en **MIDI** pon un *Input port* (por ejemplo 1) y en tu teclado/canal MIDI envía al mismo puerto.

### Motor nuevo (v2)
- **3 motores** (abajo a la derecha):
  - **REALTIME** (~7 ms): remuestreo con saltos de ciclo completo, sin voz doble.
  - **LOW LAT** (~29 ms): PSOLA con formantes.
  - **HIGH Q** (~43 ms): PSOLA con marcas de tono alineadas por correlación.
- Seguimiento más estable: el detector estima el tono el doble de seguido, con histéresis de voz y protección contra saltos de octava.
- Interfaz negro / plata (tema plata opcional):
  - panel KEY & SCALE con afinador ±50 cents y botón AUTO;
  - piano para armar la escala;
  - SUSTAIN, STRENGTH, SPEED, FORMANT, LINK, SHIFT, FINE, MIX y OUTPUT;
  - ENGINE, undo/redo y ESTILO.

## Top Tune 2

Afinador **aparte** (Top Tune queda igual) con diseño propio: un **portal de otra dimensión**. Las 12 notas son estrellas en el borde del portal, tu voz entra como un cometa y la nota corregida se enciende en dorado. Su comportamiento está **ajustado con 19 mediciones de una referencia de software que eligió el usuario**, hechas con `prueba_TUNE_AnalogHM.wav` (notas desafinadas, frase ligada, deslizamiento, vibratos, notas cortas y largas).

| Control | Qué hace |
|---|---|
| **Velocidad** (−3 a 200 ms) | Qué tan rápido llega a la nota. El valor es el tiempo real de la corrección (medido: 25 ms → 24.4 ms, 200 ms → 199 ms). En 0 es instantáneo; **bajo cero** cambia de nota un poco antes y pasa de largo (efecto robótico) |
| **Cantidad** | Cuánto corrige: 50 % deja la mitad de la desafinación |
| **Sostén** | Notas largas: a la izquierda la corrección se relaja y vuelve el vibrato natural (con −50, ~70 % del vibrato a los 0.6 s); a la derecha se vuelve más firme |
| **Estabilizador** | Apagado / Corto / Medio / Largo: las notas de paso más cortas que 40 / 80 / 200 ms quedan naturales (agrega 200 ms de latencia, compensados por el DAW) |
| **Tonalidad y Escala** | Mayor, Menor, Cromática o Personalizada. **Toca una estrella del anillo** para quitar o agregar esa nota |
| **Referencia** | Afinación del La (A4) de 430 a 450 Hz |
| **Directo** | Latencia de 7.5 ms para cantar o grabar en vivo (la corrección llega un poco más tarde). Normal: ~54 ms, compensados por el DAW |
| **Doble** | Dos copias que flotan levemente desafinadas a los lados (0 a ~30 cents, ~15 ms detrás). **Mezcla** 50 % = voz y copias a volumen completo; **Ancho** las abre |
| **Estela** | Historia del tono: violeta = tu voz, turquesa = salida afinada |

- El centro del portal muestra la nota y los cents antes → después.
- El ataque de cada nota pasa natural ~17 ms antes de que empiece la corrección, igual que en la referencia.
- Motor nuevo: detector con protección contra armónicos (la vocal "a" ya no lo engaña) y PSOLA con marcas alineadas al ciclo real: el tono de salida queda exacto (< 0.1 cent) y el vibrato natural no se achica.
- 11 presets, estado y escala personalizada se guardan con el proyecto. Ventana redimensionable.

Qué se igualó (medido con `tests/TopTune2Test.cpp` contra `tests/TopTune2Ref.h`):

| Parte | Top Tune 2 | Referencia |
|---|---|---|
| Velocidad 10 / 25 / 50 / 100 / 200 ms | 10.0 / 25.0 / 50.0 / 100 / 199 ms | 8.6 / 24.4 / 49.8 / 99.9 / 199 ms |
| Cantidad 50 % / 75 % | 0.496 / 0.745 | 0.500 / 0.750 |
| Notas sostenidas (tono real de salida) | error < 0.6 cents | — |
| Vibrato que queda (velocidad 0 a 200) | 0.05 / 0.28 / 0.61 / 0.83 / 0.94 / 0.98 | 0.10 / 0.41 / 0.66 / 0.86 / 0.96 / 0.99 |
| Sostén −50 | 0.72 del vibrato | 0.72 |
| Escala C mayor (deslizamiento) | las mismas 15 notas, cambio a < 6 ms del punto medio | punto medio |
| Inicio de la corrección | 20 ms | 17 ms |
| Doble 50 % | L 1.34, R 1.28, lados 0.68 | L 1.42, R 1.37, lados 0.70 |

Lo que no se pudo medir: las exportaciones del Estabilizador salieron iguales entre sí (se usan los tiempos 40 / 80 / 200 ms), la de La menor salió igual a la base (la base ya estaba en C mayor, que tiene las mismas notas) y el Sostén positivo con velocidad 0 no cambia nada (su efecto es propio). La referencia no corrigió algunas notas A3 de la prueba (+30 y +45 cents); Top Tune 2 sí las corrige.

## Top Summing

Sumador analógico estilo consola británica (inspirado en el Neve 8816). Da el "pegamento", peso y profundidad de mezclar por una consola.

**Cómo se usa:** pon una instancia en **modo CHANNEL** en cada pista (o en los grupos) y una en **modo BUS** en el master. Cada instancia es como un canal distinto de la consola.

| Control | Qué hace |
|---|---|
| **DRIVE** | Cuánto empujas la señal hacia el transformador (-6 a +18 dB). Más drive = más densidad y armónicos |
| **IRON** | Color del transformador: satura más los graves que los agudos y da "peso" |
| **BUS / CHANNEL** | Switch de modo. BUS agrega crosstalk entre canales y un poco más de color |
| **WIDTH** | Ancho estéreo (Mid/Side): 0 = mono, 100 = normal, 200 = extra ancho |
| **CROSSTALK** | Cuánto se "escuchan" los canales entre sí, como en una consola real (solo en BUS, ~-40 dB) |
| **ANALOG** | Tolerancias de componentes: izquierda y derecha suenan levemente distintos (más profundidad) |
| **NUEVA UNIDAD** | Cambia esas tolerancias, como usar otra consola física. Se guarda con tu proyecto |
| **NOISE** | Ruido de fondo analógico (~-96 dBFS) |
| **SUM IN** | Encendido / bypass |
| **OUTPUT + VU** | Nivel de salida con VU meter de aguja |

Incluye 9 presets: *Neutral (canal), Canal Cálido, Canal Empujado (Hot), Bus de Mezcla, Bus Pegado (Glue), Bus de Batería, Bus de Voces, Master Abierto, Vintage con Ruido*.

> Modelo inspirado en el carácter de esas consolas; no es una emulación oficial ni está afiliado a su fabricante.

## Top 3A

Nivelador óptico de estado sólido con la distribución del clásico de medio rack. **Modelo TOP 3A, fabricante AnalogHM** (logo "HM"; abajo a la derecha "ANALOGHM · DJ PAVA HM MUSIC"): no lleva marcas ajenas. En el DAW aparece con el fabricante **AnalogHM**.

- **Frente** de aluminio negro anodizado con grano muy fino (brilla apenas con la luz).
- **VU ámbar** con marco de dos niveles (marco alto, escalón y cara hundida con sombra interior), vidrio con reflejo de ventana, velo diagonal, ondulado leve y canto; aguja con física de bobina móvil (300 ms, ~1.5 % de sobrepaso) animada al ritmo de la pantalla.
- **Perillas** con falda de acrílico ahumado, cuerpo negro moleteado con el canto gastado y tapa con rayones finos de uso y chaflán pulido. GAIN: aluminio torneado claro; PEAK REDUCTION: níquel satinado un poco más oscuro. La marca blanca se ve en la falda y sobre el aro del cuerpo.
- Palancas cromadas GR/OUTPUT y POWER con piloto ámbar, tornillos Phillips. Debajo, una franja tipo panel trasero con presets, COMP/LIMIT, HF EMPH y **MIX** (seco/comprimido en paralelo, función extra de AnalogHM que el original no tiene).

Cadena como el diagrama de bloques del equipo, **toda a 4x y en doble precisión**: **trafo de entrada → atenuador óptico (resistencia + fotorresistencia) → amplificador de entrada → (sale la cadena lateral) → GAIN → etapa de salida clase A → trafo de salida**. Por eso GAIN no cambia la compresión.

- **Celda T4 simulada por física** (no son ataque/release fijos): el panel electroluminiscente brilla con la envolvente de la tensión (red de 90° sin rizado de rectificador, ley ~V⁴ = rodilla blanda y ~3:1) y la fotorresistencia de CdS tiene generación por luz + recombinación bimolecular + trampas de carga. De ahí salen solos: ataque de 0.5 ms con picos grandes y de decenas de ms con picos chicos; liberación en dos etapas (50% en ~110 ms, < 1 dB en ~1 s); y **memoria**: tras compresión larga suelta en ~3 s.
- **COMP / LIMIT**: COMP ~2.7:1 fijo con rodilla blanda; LIMIT mezcla parte de la entrada en la cadena lateral y la relación sube con la compresión fuerte (2:1 → 35:1) sin sobrecomprimir.
- **Agudos comprimen menos que graves** (como se mide en el equipo) y **HF EMPH** refuerza los agudos en la cadena lateral (hasta ~10 dB más de reducción en 15 kHz).
- **Calibrado con la especificación** (0 dBFS = +24 dBu): umbral -10 dBu con PR al máximo, respuesta 20 Hz-20 kHz dentro de ±0.5 dB, THD 0.26% a +24 dBu (spec < 0.35%), 0.62% a 50 Hz con 16 dB de reducción (spec ≤ 0.7%, viene del parpadeo del panel en graves), 0.04% a 1 kHz con 20 dB de reducción, trafos que saturan en graves. Aliasing < -150 dB, sin clics al mover perillas, estéreo con una sola celda. 12 presets.
- No hay una medición por impulso pública de este equipo: la coloración estática se ajustó a las especificaciones publicadas.

## Top 76

Limitador FET con la distribución del clásico de 2 unidades de rack (estilo 1176LN "blackface" rev. D/E). **Modelo TOP 76, fabricante AnalogHM**: no lleva marcas ajenas. No está afiliado a Universal Audio.

**Frente**: aluminio negro anodizado cepillado, perillas INPUT/OUTPUT con escala ∞-48-36-30-24-18-12-6-0, ATTACK/RELEASE chicas (1-7 y OFF), columna de teclas **RATIO** (20/12/8/4) y **METER** (GR/+8/+4/OFF), VU ámbar retroiluminado con vidrio, aguja con física de bobina móvil y la lámpara que se apaga con OFF. Las teclas hundidas dejan escapar la luz de la lámpara. Debajo, una franja con presets, **STEREO** (DUAL/LINK), **DETECTOR** (CLEAN/VINTAGE), **SC HPF** y **MIX**.

**Cómo usarlo como el equipo**: no hay umbral, el umbral es INPUT (más INPUT = más compresión) y OUTPUT compensa. **ALL BUTTONS**: Shift-clic o clic derecho en cualquier tecla de RATIO (se hunden las cuatro). **METER OFF** apaga el equipo (bypass limpio).

Cadena del equipo, **toda a 4x y en doble precisión**: trafo de entrada → INPUT → **divisor FET** → preamplificador → (sale la cadena lateral: compresor de **realimentación**) → OUTPUT → etapa clase A con el trafo dentro del lazo → trafo de salida.

- **Lazo de realimentación resuelto en cada muestra** (implícito): ni oscila ni "zumba" aunque esté en 20 µs y 20:1. Ataque y liberación dependen del programa; la liberación es en dos etapas tras compresión larga.
- **ATTACK** con la red RC real del detector (0.22 µF, 470 Ω-25.5 kΩ) y **RELEASE** 50 ms-1.1 s. **Relaciones** 4/8/12/20:1 con el umbral que **sube con la relación** y el codo que se endurece. **ALL BUTTONS**: la curva "se pasa" (más golpe → la salida baja), el ataque deja pasar el transiente, la liberación bombea y la distorsión sube mucho.
- **DETECTOR CLEAN** (por defecto): envolvente exacta por cuadratura (red de 8+8 pasatodos optimizada, error < 0.22°), los graves quedan limpios aunque el release sea rápido. **VINTAGE**: agrega el rectificador del equipo y su distorsión de rizado en graves.
- **Sin artefactos digitales**: etapas no lineales con ADAA, envolvente filtrada para que la ganancia no refleje espurias, cambios de botón y de perilla deslizados (la reducción se conserva al cambiar la relación), MIX y OFF alineados con la latencia.

Medido con `tests/Top76Test.cpp` (29 pruebas, todas OK) contra mediciones publicadas del equipo (manual UA, Moore AES 2016 y tesis 2017, UA WebZine):

| Medición | Equipo | Top 76 |
|---|---|---|
| THD 1 kHz sin compresión a 0 / +9 / +16 dBu | 0.01 / 0.06 / 0.25 % | 0.011 / 0.054 / 0.240 % |
| THD con -8 dB de reducción (ATT 3, REL 7) a 1 kHz | 0.07 % | 0.066 % (VINTAGE) · 0.047 % (CLEAN) |
| THD con -8 dB de reducción a 125 Hz | 0.40 % | 0.35 % (VINTAGE) · 0.046 % (CLEAN) |
| Relaciones medidas | 4 / 8 / 12 / 20:1 | 4.0 / 7.9 / 11.8 / 18.6:1 |
| ATTACK 3: 63 % de la reducción | pocos ms (~5 ms) | 1.5 ms |
| RELEASE 7 / RELEASE 1 | 50 ms / 1.1 s | 54 ms / 0.86 s |
| Respuesta 20 Hz-20 kHz | ±1 dB | -0.6 / 0 dB |
| Aliasing (9 kHz saturado en ALL) | — | -120 dBc |

16 presets (voz pop, rap, reguetón, bombo, caja, 808, batería ALL en paralelo, room, guitarras, piano, bus, limitador de picos, solo color).

## Top Furia

Compresor VCA de **8 curvas con distorsión programable**, con el comportamiento publicado del compresor clásico de los 90 que se usa para "todo" (voces, baterías, bajos). **Modelo TOP FURIA, fabricante AnalogHM**: panel rojo de diseño propio (no copia el aspecto, el nombre ni el logo del equipo original). No está afiliado a Empirical Labs.

**Frente** (rojo anodizado, 2 unidades de rack): ENCENDIDO con piloto, **ENTRADA** grande, **ATAQUE** y **SOLTADO**, medidor de aguja de **reducción** retroiluminado con dos luces de **DISTORSIÓN** (1 % y 3 %), selector giratorio de **RELACIÓN** y **SALIDA** grande. Bandeja: presets, **DETECTOR** (HP 100 · BANDA 6K · LINK), **AUDIO** (HP 62 y COLOR: LIMPIO / VÁLVULA / CINTA), **BRUTO** y **MEZCLA**.

**Cómo usarlo como el equipo**: no hay umbral; cada relación trae el suyo y la ENTRADA empuja la señal hacia él (más ENTRADA = más compresión), SALIDA compensa (5 = sin cambio). Motor a 2x en doble precisión.

- **Relaciones**: 1:1 (solo color, sin compresión), 2:1 y 3:1 con rodilla parabólica larguísima, 4:1, 6:1 (la relación sigue subiendo después de la rodilla), **10:1 OPTO** (detector aparte con soltado en dos etapas, hasta ~20 s), 20:1 y **TOTAL** (ladrillo; suelta rápido al principio y después lento).
- **Ataque** 50 µs-30 ms (más rápido aún en 2:1-4:1 con ataque 0) y **soltado** 50 ms-3.5 s.
- **Detector**: HP de 100 Hz (6 dB/oct), énfasis en 6 kHz (sibilancia), LINK estéreo.
- **Audio**: HP Bessel de 3er orden (-3 dB en 62 Hz, -12 dB en 30 Hz), **VÁLVULA** (2do armónico, crece mientras comprime, armónicos altos bajo -60 dB) y **CINTA** (3er armónico, crece con el nivel).
- **BRUTO**: la compresión agresiva de "todos los botones" (rodilla que sobrecomprime, envolvente brusca, más distorsión), con cualquier relación.

Medido con `tests/TopFuriaTest.cpp` (46 pruebas, todas OK) contra el manual y las reseñas del equipo:

| Medición | Equipo (publicado) | Top Furia |
|---|---|---|
| Ataque 0 / 10 | 50 µs / 30 ms | 42 µs / 30 ms |
| Soltado 0 / 10 | 50 ms / 3.5 s | 58 ms / 4.0 s |
| OPTO con soltado al máximo | hasta 20 s | ~12-20 s (según cuánto comprimió) |
| HP de audio | -3 dB ~60-65 Hz, -12 dB a 30 Hz, 18 dB/oct | -3.0 dB a 62 Hz, -12.7 dB a 30 Hz |
| TOTAL | la salida queda dentro de ~1 dB | +0.05 dB con +8 dB de entrada |
| THD LIMPIO / VÁLVULA / CINTA | 0.025-0.3 % / 0.05-3 % / 0.1-20 % | 0.08 % (10 dB GR) / 0.4 % (6 dB GR) / 0.1-13 % |

17 presets (voz al frente, opto clásica, 2:1 de grabación, rap/reguetón, sin sibilancia, bombo y caja, room TOTAL, batería en paralelo, 808, guitarras, bus, solo válvula, solo cinta, BRUTO).

## Top Taller

**Preamp de válvula + compresor FET + EQ de 2 bandas, con piezas que se cambian por dentro.** Hace lo mismo que un channel strip "de taller" como el Pawn Shop Comp 2.0 (no está afiliado a Korneff Audio), con **panel, nombre y sonido propios de AnalogHM**: chasis verde petróleo martillado, placa de latón grabada, ventana redonda donde se ve la válvula encendida (brilla más con DRIVE) y medidor redondo de reducción.

**Frente**: **DRIVE** de 10 pasos (de limpio a saturado; a 0 VU el volumen queda igual), **BIAS** (FRÍO = más limpio y más graves / CALIENTE = más 2do armónico y la punta muerde), **PESO** (graves, 63 o 171 Hz, ±9 dB) y **FOCO** (presencia, 1.6 o 2.4 kHz, ±9 dB), palanca **COMPRESOR** (apaga solo el FET: la válvula, el trafo y el EQ siguen sonando), **AUTO**, **UMBRAL**, **RELACIÓN** 2:1-50:1, **ATAQUE** 0.1-200 ms, **SOLTADO** 8-1200 ms y **GANANCIA**. Bandeja: presets, ENTRADA, SALIDA, MEZCLA y **ABRIR TAPA**.

**Por dentro** (ABRIR TAPA o tocar la ventana): se ve la placa y se cambia cada pieza con un clic.

- **Válvula**: 12AX7 (completa), ECC83 (un poco más de 2do armónico y punta más suave), 5751 (3 dB menos de ganancia, más limpia y con más aire).
- **Transformador**: NÍQUEL (lineal, graves apretados), ACERO (el del medio), HIERRO (gordo, los graves se saturan antes y la punta se redondea). El núcleo se satura con el flujo, así que ensucia los graves y casi nada los agudos.
- **Transistor FET**: SUAVE (rodilla ancha, ataque más lento, casi limpio), CLÁSICO y DURO (rodilla cerrada, ataque más rápido y más distorsión al comprimir).
- **Resistencias**: PELÍCULA METÁLICA (limpia), PELÍCULA DE CARBÓN (un poco de calor, suelta 8 % más lento) y CARBÓN COMPRIMIDO (el más cálido, suelta 20 % más lento).
- **NIVEL DE OPERACIÓN** ±12 dB: empuja la válvula y el trafo (más color) y después devuelve el volumen.

Motor a 4x en doble precisión, latencia de 63 muestras a 48 kHz (MEZCLA sin desfase). El soltado del FET depende del programa: después de un golpe suelto suelta más rápido que cuando viene comprimiendo hace rato.

Medido con `tests/TopTallerTest.cpp` (36 pruebas, todas OK):

| Medición | Top Taller |
|---|---|
| DRIVE 1 → 10 (THD a 0 VU) | 0.05 · 0.10 · 0.20 · 0.39 · 0.8 · 1.5 · 2.7 · 4.7 · 10.4 · 22 % |
| Volumen a 0 VU en los 10 pasos | ±0.05 dB |
| BIAS (2do armónico, DRIVE 5) | FRÍO -99 dB · centro -42 dB · CALIENTE -35 dB |
| 3er armónico a 40 Hz, -3 dBFS (NÍQUEL / ACERO / HIERRO) | -58 / -47 / -38 dB |
| THD comprimiendo ~10 dB (SUAVE / CLÁSICO / DURO) | 0.22 / 0.38 / 0.89 % |
| Respuesta 20 Hz - 20 kHz (NÍQUEL) | -0.55 .. 0 dB |

17 presets (voz pop, rap con cuerpo, R&B cálida, voz grabando, bombo, caja, batería aplastada en paralelo, 808, guitarras, piano, bus, solo válvula, solo trafo de hierro, lo-fi y master suave).

## Top Bus Bot

**Compresor VCA de bus estéreo** (el "pegamento" de la mezcla) con el comportamiento del clásico compresor de bus de las consolas de los 80, como el SSL G-Series Bus Compressor (no está afiliado a Solid State Logic). **Robot propio de AnalogHM**, verde militar y gastado por los años: su cara es una pantalla con dos ojos cian que se entrecierran cuando el compresor trabaja duro, la aguja de reducción cuelga de la "nariz" sobre una escala en forma de sonrisa y la antena se prende con la compresión. En el pecho están todos los controles.

**Controles**: **UMBRAL** (-20 a +20; 0 = -10 dBFS de pico), **GANANCIA** (-5 a +15 dB), **ATAQUE** (0.1, 0.3, 1, 3, 10 y 30 ms), **SOLTADO** (0.1, 0.2, 0.4, 0.8 y 1.6 s, **AUTO** y **AUTO 2**), **RELACIÓN** (1.5, 2, 3, 4, 5 y 10:1), **FILTRO** del detector (OFF, 30, 60, 105, 125 y 185 Hz), **MEZCLA** (paralelo sin desfase), **VCA** (MODERNA / VINTAGE) y **EN LÍNEA**.

**Cómo trabaja (igual que el circuito publicado)**:

- **Un solo detector** para los dos lados: L y R se suman antes del detector. Lo que está paneado a un lado comprime menos, y los dos lados bajan siempre lo mismo (la imagen estéreo no se mueve).
- **Realimentado**: el detector escucha una VCA "fantasma" que copia la reducción, o sea, mira la salida. Por eso la rodilla es suave y se cierra en relaciones altas, y un escalón fuerte no hace pasarse a la reducción.
- **Rectificador de pico** con capacitor: el ATAQUE carga y el SOLTADO descarga siempre. Con ataque lento y soltado rápido pasa el golpe del bombo y la caja (más punch), y el soltado rápido ensucia un poco los graves, como el equipo.
- **AUTO** con dos capacitores apilados: después de un golpe suelto suelta en ~0.1 s, y después de comprimir seguido suelta en segundos. **AUTO 2** es el doble de rápido.

Motor a 2x en doble precisión.

Medido con `tests/TopBusBotTest.cpp` (25 pruebas, todas OK):

| Medición | Top Bus Bot |
|---|---|
| Relación medida (6-16 dB sobre el umbral) | 1.5 → 1.46, 2 → 1.87, 4 → 3.45, 10 → 7.6 (rodilla suave, realimentado) |
| Soltado fijo 0.1 / 0.4 / 1.6 s | 0.100 / 0.400 / 1.600 s |
| AUTO: golpe suelto / compresión sostenida | 126 ms / 2.35 s (AUTO 2: 70 ms / 1.17 s) |
| Golpe de 2 ms con ataque 0.1 → 30 ms | 14.3 → 2.4 dB de reducción |
| Factor de cresta de batería, ataque 0.1 → 30 ms | 12.0 → 18.8 dB |
| Paneado a un lado vs al centro | 1.5 dB vs 5.3 dB de reducción |
| FILTRO 185 Hz con 40 Hz fuerte | 6.1 → 0.0 dB de reducción |
| THD con ~6 dB de reducción, VCA MODERNA / VINTAGE | 0.026 % / 0.128 % |

15 presets (pegamento clásico 4:1, master suave 2:1 y transparente 1.5:1, mezcla pop, rap/reguetón, bus de batería, batería aplastada en paralelo, voces, guitarras, sintes, bombeo EDM, vintage caliente, acústico/jazz y limitador de picos).

## Top Vox Bot

Channel strip vocal de 4 módulos (DINÁMICA, TONO, ESPACIO y EFECTOS), con ruteo creativo, SOLO y ON por módulo. Es un proyecto de Dj Pava Hm Music, corregido y con nombre propio de AnalogHM. Se puede compilar también solo, desde su carpeta. Los detalles y la lista de arreglos están en `TopVoxBot/README.md`; las pruebas, en `tests/TopVoxBotTest.cpp` (17 pruebas, todas OK).

## Top Multibanda

**Compresor multibanda de 2, 3 o 4 bandas** con los controles del clásico multibanda de estudio, como el McDSP MC2000 (no está afiliado a McDSP). Tiene panel propio de AnalogHM: pintura azul marino muy vieja (desteñida, con la base gris donde más se tocó, saltaduras al aluminio y rayones), letras amarillas, perillas de baquelita y medidores de luces: por cada banda una fila amarilla de reducción (0 a 20 dB) y una fila azul de nivel, más dos columnas de salida L/R.

**Controles por banda**:

- **GANANCIA** (±24 dB), **UMBRAL** (0 a -45 dB) y **RELACIÓN** (1:1 a 10:1).
- **RODILLA** (-10 a +15):
  - negativa: suave;
  - 0: dura;
  - 0 a 10: la curva sube un poco después del umbral (más golpe);
  - 10 a 15: además aprieta cada vez más arriba (cola).
- **MORDIDA** (1 a 50): deja pasar el golpe aunque el ataque sea rápido, y suelta más rápido cuando el sonido cae.
- **ATAQUE** (0.03 a 250 ms), **SOLTADO** (5 ms a 2.5 s) y **SOLTADO 2** (5 ms a 5 s).
- **CIRCUITO**:
  - TIPO 1: pico puro;
  - TIPO 2: el soltado se adapta;
  - AUTO.
- **EN**, **SOLO** y **MUDO**.

En la pantalla de bandas se arrastran los cruces, y al lado se ve la curva de la banda elegida.

**Mejoras sobre el original**:

- Los cruces Linkwitz-Riley de 24 dB/oct tienen compensación de fase: sin comprimir, la suma es plana (±0.001 dB).
- Motor a 2x en doble precisión.
- **ANTICIPO** de 0 a 5 ms, con latencia fija bien informada al programa.
- Estéreo **ENLAZADO / SEPARADO / MEDIO-LADOS** (M/S).
- **MEZCLA** en paralelo en fase (sin cancelaciones en los cruces).
- **TECHO**: limitador final que se vuelve a asegurar a la frecuencia del programa.
- **DELTA**: escuchar solo lo que quita.

Medido con `tests/TopMultibandaTest.cpp` (24 pruebas, todas OK):

| Medición | Top Multibanda |
|---|---|
| Suma de 2, 3 y 4 bandas sin comprimir (20 Hz - 20 kHz) | -0.001 .. 0.000 dB |
| MEZCLA 50 % con +6 dB en todas las bandas (en los cruces) | +3.51 dB (esperado +3.52) |
| Relación 4:1 medida | 3.99:1 |
| Aplastar los graves: cambio a 4 kHz | 0.000 dB |
| M/S: lados con el centro fuerte (ENLAZADO → M/S) | -19.9 → -0.1 dB |
| ANTICIPO 0 → 5 ms (pico del primer golpe) | +4.83 → +0.22 dB |
| MORDIDA 1 → 50 (cresta de batería, ataque 0.03 ms) | 12.7 → 15.2 dB |
| TIPO 2: golpe suelto / compresión sostenida | 164 ms / 1.14 s |
| TECHO -6 dBFS con ruido +12 dB | -6.00 dBFS |

15 presets (master suave, pop, urbano, voz principal, rap, de-esser multibanda, batería, 808, acústica, piano, locución, solo graves, aire y aplastar en paralelo).

## Top Mix Check

**Medidor para saber si tu mezcla está bien.** Va al final del master, después del limitador. El audio pasa sin ningún cambio (probado bit a bit). Diseño propio de AnalogHM: frente de aluminio cepillado con laterales de nogal y pantallas de vidrio. No copia el nombre ni el aspecto de otros medidores.

- **Sonoridad** (motor del Top Meter, ITU-R BS.1770-4 / EBU R128):
  - LUFS S grande con estado ✓ EN LA META / ▼ BAJO / ▲ ALTO;
  - integrada, momentánea, LRA, PSR, PLR y máximo S;
  - regla con la zona de la meta (± tolerancia);
  - **historia de los últimos 60 s**.
- **Picos**:
  - pico de muestra y **true peak** (4x);
  - límite de TP con aviso;
  - **clips** (cada vez que toca 0 dBFS);
  - barras L/R con retención.
- **Estéreo**:
  - vectorscopio, anchura (mono = 0 %), balance L/R y correlación;
  - **anchura y correlación por banda**: avisa si los graves se abren o se desfasan y se perderían en mono.
- **Balance tonal**: graves (20-120 Hz), medios (120 Hz-2 kHz), medios altos (2-7.5 kHz) y brillo (7.5-20 kHz).
  - Cada banda se mide contra el resto de la mezcla y se compara con una referencia.
  - Perfiles: urbano / reggaetón, trap / hip-hop, pop, rock, electrónica, acústico y voz / podcast.
  - **CAPTURAR REF.**: pones una canción que te guste, le das play y su balance queda como tu meta (se guarda con el proyecto). Su volumen también se puede usar como meta.
  - El botón **REVISAR** dice qué hacer con la banda que más se sale.
- **Espectro y referencia** (vista PRECISIÓN):
  - espectro en 1/6 de octava, ahora y promedio, con el rango de la referencia (±3 dB);
  - vista L+R o M/S;
  - lectura de frecuencia y nivel al pasar el mouse.
- **Avisos con el minuto de la canción**: true peak, clip, sonoridad alta o muy baja, PSR bajo (demasiado comprimido), fase, graves anchos, balance L/R y bandas fuera de rango. Incluye HISTORIAL y DESCARTAR.
- **Otras funciones**:
  - 3 vistas: MÍNIMA (una franja), ESTÁNDAR y PRECISIÓN;
  - **español / inglés**;
  - 10 metas listas: streaming -14, Apple Music -16, reggaetón -7, trap -8, pop -9, club -6, rock -9, acústico -12, podcast -16 y cine/TV -23;
  - REINICIAR;
  - se pausa solo cuando el DAW está parado.

Medido con `tests/TopMixCheckTest.cpp` (25 pruebas, todas OK):

| Prueba | Resultado |
|---|---|
| Seno 1 kHz a -23 dBFS (EBU Tech 3341) | -22.99 LUFS en I, S y M |
| Seno a fs/4 con fase 45° | pico -3.01 dBFS y true peak -0.08 dBTP, con aviso |
| 6 toques a 0 dBFS | 6 clips |
| Ruido rosa | cada banda queda a ±0.12 dB de la teoría |
| L y R sin relación | 97 % de anchura y correlación 0.03 |
| Fase invertida, graves desfasados, balance -3.1 dB, sonoridad alta, PSR bajo y bandas fuera de rango | cada uno da su aviso |
| Captura de referencia | desvío máximo 0.15 dB |
| CPU | unas 170 veces tiempo real |

## Top Vox Prime

**Cadena vocal completa en un solo plugin**, en el orden clásico de mezcla de voz: ganancia → limpieza → gráfica + pre → de-esser → EQ pasiva → compresor óptico → doblador (coros) → limitador. Diseño propio de AnalogHM: frente de aluminio cepillado gris con laterales de nogal, letras grabadas, pantalla de vidrio y medidor de aguja con luz cálida. No copia el aspecto de ningún plugin.

| Módulo | Qué hace |
|---|---|
| **1 ENTRADA** | Ganancia ±24 dB y FASE Ø, con medidor de entrada |
| **2 LIMPIEZA** | Paso alto Butterworth de 12 a 48 dB/oct (30 por defecto) y corte de **CAJA** (campana con Q) para la voz entaponada. Los dos se arrastran en la pantalla (rueda = Q) |
| **3 GRÁFICA + PRE** | 10 faders por octava (31 Hz-16 kHz, ±12 dB). **CARÁCTER**: SÓLIDO (la campana se cierra al subir más, color impar) o VÁLVULA (campanas anchas, 2º armónico). **PRE** empuja el preamplificador con volumen compensado |
| **4 DE-ESSER** | De banda partida: solo baja la banda DESDE-HASTA (cruces Linkwitz-Riley de 8º orden con suma plana). UMBRAL, RELACIÓN, RANGO, ATAQUE, SOLTADO, MEZCLA y ESCUCHAR |
| **5 PASIVA** | La EQ pasiva a válvulas del Top EQ-1A (el circuito completo por análisis nodal): graves 20/30/60/100 subir y bajar (el truco sale solo), campana de agudos con ancho, corte de agudos y VÁLVULA |
| **6 ÓPTICO** | Compresor óptico a válvulas con la celda T4 simulada por física (del Top 3A): ataque según el nivel, liberación en dos etapas y memoria. REDUCCIÓN, GANANCIA, AGUDOS (énfasis en la cadena lateral), MEZCLA en paralelo y COMP/LIMIT. La luz de la CELDA brilla con la compresión |
| **7 DOBLADOR** | Doble de cinta estéreo para coros y ad-libs: dos copias con velocidad variable, TIEMPO, VARIACIÓN, ANCHO, MEZCLA y TONO |
| **8 SALIDA** | Ganancia ±24 dB y limitador con anticipo de 1.2 ms (latencia fija): el TECHO es exacto |

- **Pantalla**: analizador de la salida, la curva de EQ de los módulos encendidos y una **guía de equilibrio**: las eses deben quedar entre 5 y 10 dB por debajo de la presencia. Te avisa "Eses fuertes", "Falta brillo" o "Equilibrio bien".
- **Medidor de aguja** con fuente elegible (reducción del óptico, del de-esser, del limitador o nivel de salida) y columnas de salida L/R.
- **Comparación A/B** (y COPIAR de un lado al otro), botón EN con fundido en cada módulo (sin clics; un módulo apagado no gasta CPU), ventana que se agranda o achica.
- Todo a **4x** (2x desde 88.2 kHz) y en doble precisión. 14 presets: cadena clásica, rap, reggaetón, pop, trap, balada, R&B, coros estéreo, ad-libs, locución, voz grave, voz aguda, solo limpiar y todo apagado.

Medido con `tests/TopVoxPrimeTest.cpp` (33 pruebas, todas OK): todo apagado = plano ±0.001 dB y latencia exacta. Paso alto de 30 dB/oct: -3.0 dB en el corte y -30.1 dB una octava abajo. Caja -6.00 dB. Gráfica ±6.00 dB hasta 16 kHz. PRE VÁLVULA: 2º armónico -19.5 dB y 3º -41.8 dB. De-esser sin actuar: suma plana; actuando: -9.3 dB en la banda y 0.0 dB en 1 kHz. Pasiva igual al circuito del Top EQ-1A (truco de graves -4.79 dB, ajustado a la referencia medida). Óptico: 10.4 dB de reducción, suelta más de la mitad en 150 ms y deja una cola lenta. Limitador: -6.000 dBFS exacto. CPU con todo encendido a 4x: unas 9 veces tiempo real.

## Top Spectra EQ

Ecualizador paramétrico de **24 bandas** de AnalogHM con dinámica por banda, **dinámica espectral**, fase lineal, modos de carácter y un flujo de trabajo visual rápido. Inspirado en lo que hacen el FabFilter Pro-Q 4 y el Kirchhoff-EQ (no está afiliado a ninguno).

**Flujo de trabajo**: doble clic en la curva crea una banda (en los extremos crea cortes). Se arrastra el nodo para cambiar frecuencia y ganancia (Shift = fino). Rueda = Q, Ctrl + rueda = rango dinámico, Alt + rueda = pendiente. Doble clic en un nodo lo borra y clic derecho abre su menú (tipo, pendiente, estéreo, dinámica). **Shift + arrastrar** en el vacío atrapa el pico del espectro más cercano. SOLO (mantener) escucha solo la región de la banda. Deshacer/rehacer con Ctrl+Z. El analizador muestra entrada y salida, y en rojo lo que la dinámica espectral está bajando en ese momento.

- **10 tipos**: Bell, Low/High Shelf, Low/High Cut, Notch, Band Pass, Tilt Shelf, Flat Tilt y All Pass. Pendientes de 6 a **96 dB/oct** en cortes y estantes. Cada banda puede ir en Stereo, Left, Right, Mid o Side.
- **Curvas analógicas sin "cramping"**: cada banda se diseña como su circuito analógico. Graves y medios usan bilineal con pre-warp. En agudos se usa un diseño "matched" con ajuste fino por mínimos cuadrados (Levenberg-Marquardt), con una mezcla continua entre topologías para que barrer la frecuencia no haga clics. Error contra la curva analógica: 0.02 dB a 1 kHz y 0.06-0.15 dB cerca de Nyquist.
- **Fase**: Zero Latency (0 muestras), Linear Phase Low (~53 ms) y Linear Phase High (~213 ms). La fase lineal es un FIR diseñado desde la curva analógica (ventana Blackman-Harris) con fundido al cambiar el núcleo.
- **Dynamic**: la ganancia de la banda se mueve con el nivel (umbral, rango ±30 dB, ataque, liberación, modo BELOW). Puede escuchar un **sidechain externo**.
- **Spectral**: dentro de la banda solo bajan las frecuencias que sobresalen de su entorno (resonancias, dureza, sibilancia). El resto queda igual.
- **Carácter**: Clean (transparente), Subtle (trafo: los graves saturan un poco) y Warm (válvula). Todo con ADAA, sin aliasing.
- Auto Gain, Gain Scale (0-200 %), Output, 9 presets.

Medido con `tests/TopSpectraTest.cpp` (25 pruebas, todas OK): Low Cut de 96 dB/oct = -96.3 dB una octava abajo. La fase lineal es simétrica a -240 dB. La dinámica da -6.0 dB con señal fuerte y 0 con suave. La espectral baja **-11 dB** una resonancia de 5 kHz y deja el resto de la banda en 0.0 dB. Una banda Side no toca lo mono. No hay clics al mover las perillas. CPU con 8 bandas (2 dinámicas, 1 espectral): 11x tiempo real en Zero Latency y 8x en Linear High.

## Top Supernova

Saturador de **5 estilos** con diseño espacial propio: una estrella a punto de explotar. El medidor es el **núcleo** de la estrella, que crece y pasa de azul a blanco, dorado y rojo cuanto más empujas el Drive. Los estilos son astros en una órbita. El orden de las etapas y los valores fijos salen del **manual público de una referencia de software que eligió el usuario**; los estilos son curvas propias.

| Control | Qué hace |
|---|---|
| **Drive** (0 a 10) | Cuánto empujas la señal hacia la saturación (0 a +36 dB). También sube el volumen: compénsalo con Salida o Auto |
| **Big Bang** | 20 dB más de Drive, para llevarlo al extremo |
| **Estilo** | **Luna** (tubo suave, 2o armónico), **Cometa** (graves gruesos y aire arriba), **Saturno** (germanio: graves pesados y medios enfocados), **Púlsar** (triodo: muchos armónicos pares, con golpe; reacciona a la dinámica) y **Quásar** (pentodo: armónicos impares, agresivo) |
| **Corte bajo** + **Gravedad** | Quita graves **antes** de saturar (20 Hz a 1 kHz, 12 dB/oct). Gravedad suma ~4 dB de graves justo en el corte |
| **Tono** | Inclina el color **antes** de saturar: oscuro (+5 dB graves / −5 dB agudos) a brillante |
| **Corte alto** + **Horizonte** | Quita agudos **después** de saturar (1 a 20 kHz): 6 dB/oct, o 30 dB/oct con Horizonte (para guitarra, 4 a 5 kHz) |
| **Salida** + **Auto** | Salida −24 a +6 dB. Auto baja el volumen a medida que subes el Drive para que suene igual de fuerte (calculado con ruido rosa a −18 dBFS); la perilla queda como ajuste fino |
| **Mezcla** | Original con saturada (en paralelo), sin desfase |

- Saturación con sobremuestreo 4x (menos aliasing). Latencia de 69 muestras, compensada por el DAW.
- 11 presets: Calor en la voz, Bombo con peso, Caja agresiva, Bajo gordo, Triodo con golpe, Guitarra con horizonte, Radio vieja, Paralelo en batería, Brillo de cinta y Big Bang total.
- Ventana redimensionable.

Qué se comprobó (`tests/TopSupernovaTest.cpp`, 20 pruebas):

| Prueba | Resultado |
|---|---|
| Big Bang | +20.00 dB antes de saturar |
| Corte bajo 200 Hz | −3.0 dB en 200 Hz, −12.3 dB en 100 Hz; Gravedad +4.0 dB |
| Corte alto 5 kHz | −3.1 dB en 5 kHz; 10 kHz: −8.2 dB (6 dB/oct) y −35.8 dB con Horizonte (30 dB/oct) |
| Tono | oscuro +4.8 / −5.4 dB, brillante −5.1 / +4.6 dB (50 Hz / 12 kHz) |
| Carácter | Púlsar: 2o armónico 6 dB sobre el 3o; Quásar: 3o armónico 34 dB sobre el 2o |
| Auto | el volumen queda a menos de 1.2 dB con Drive de 0 a 10 en los 5 estilos |
| Mezcla 0 % y apagado | idénticos al original |

Aproximación: no se midió el sonido de la referencia, solo se siguió su manual. Para igualarlo se puede medir como Top Console E.

---

## Top Expansion

Realzador de volumen (VST3 Windows/macOS + AU en macOS) con diseño espacial propio: al centro, una singularidad muestra la forma de la curva, el punto donde está tu señal y cuántos dB más fuerte suena.

- Una curva sube la parte media de la señal y redondea los picos: suena más fuerte sin que el pico pase de 0 dBFS.
- Calibrado con las mediciones de una referencia de software que eligió el usuario: las curvas, el techo y las tres bandas dan lo mismo que sus renders (en música, menos de 0.2 dB de diferencia en casi todos los ajustes).
- Sobremuestreo 4x para que los agudos fuertes no generen aliasing, y un techo con 1 ms de anticipación para que el pico siga sin pasar de 0 dBFS (latencia de 117 muestras a 48 kHz, compensada por el DAW).

| Control | Qué hace |
|---|---|
| **Entrada** | Cuánto empujas la señal hacia la curva (-6 a +12 dB) |
| **Expansión** | Mezcla la señal original con la curva (0 a 100 %) |
| **Curva** | -50 más transparente (lo suave queda igual, solo redondea los picos), 0 sube lo suave +3.5 dB, +50 más cuerpo (+6 dB en lo suave) |
| **Techo 0 dB** | La entrada no pasa de 0 dBFS antes de la curva; apagado, lo que pasa de 0 dBFS (hasta +6 dB) vuelve a bajar por la curva |
| **Tres bandas** | Graves, medios y agudos por separado, con cruces suaves en 250 Hz y 2.2 kHz (cerca de los cruces sube un poco más) |
| **Salida** | Volumen final (-12 a 0 dB) |
| **Encendido** | Apagado = señal original, para comparar |

---

## Descargar los plugins compilados

Cada vez que se sube código, GitHub Actions compila para Windows y macOS automáticamente:

1. Ve a la pestaña **Actions** del repositorio → abre la última ejecución verde.
2. Descarga **TopVocal-Plugins-Windows** o **TopVocal-Plugins-macOS** (sección *Artifacts*). Cada zip trae todos los plugins.

**Compilación propia por plugin (rápida):** los plugins nuevos (desde **Top 76**) tienen su propio flujo en Actions que compila **solo ese plugin** en minutos. En **Actions** elige el flujo con su nombre (por ejemplo **Top 76**) y descarga **Top76-Windows** o **Top76-macOS**. También se puede lanzar a mano con **Run workflow**. El paquete completo con todos los plugins sigue existiendo (flujo *Build Top Vocal Chain*), pero ya no se dispara cuando solo cambia un plugin con compilación propia.

Para crear una *Release* con descargas permanentes: crea un tag que empiece por `v` (por ejemplo `v1.1.0`). Cada Release trae los dos paquetes completos y **un zip por plugin** (`Top-3A-Windows-VST3.zip`, `Top-3A-macOS-VST3-AU.zip`, etc.).

**Página web de AnalogHM:** está en la carpeta `docs/` (catálogo con la interfaz de cada plugin y botones de descarga). Sus enlaces usan `releases/latest/download/...`, así que siempre bajan la última Release sin tener que cambiar la página. Para publicarla gratis: *Settings → Pages → Deploy from a branch → main / docs*. Dominio propio: **analoghm.store** (archivo `docs/CNAME`). En el DNS del dominio van 4 registros A de `@` a 185.199.108.153, 185.199.109.153, 185.199.110.153 y 185.199.111.153, y un CNAME de `www` a `djpava25.github.io`.

## Instalación

**Windows (FL Studio, Ableton, Reaper, Cubase…)**
Copia `Top Vocal Chain.vst3`, `Top Tune.vst3` y `Top Summing.vst3` a `C:\Program Files\Common Files\VST3\`.
En FL Studio: *Options → Manage plugins → Find plugins*, y luego búscalo como **Top Vocal Chain**.

**macOS**
Copia `Top Vocal Chain.vst3` a `~/Library/Audio/Plug-Ins/VST3/` y `Top Vocal Chain.component` (AU, para Logic) a `~/Library/Audio/Plug-Ins/Components/`.
Como no está firmado con certificado de Apple, la primera vez ejecuta en Terminal:

```bash
xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Top Vocal Chain.vst3"
xattr -cr ~/Library/Audio/Plug-Ins/Components/"Top Vocal Chain.component"
xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Top Tune.vst3"
xattr -cr ~/Library/Audio/Plug-Ins/Components/"Top Tune.component"
xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Top Summing.vst3"
xattr -cr ~/Library/Audio/Plug-Ins/Components/"Top Summing.component"
```

## Compilar tú mismo

Requisitos: CMake 3.22+, y Visual Studio 2022 (Windows) o Xcode (macOS). JUCE se descarga solo.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Prueba offline del audio (opcional): `cmake -B build -DTVC_BUILD_TESTS=ON` y ejecuta `TVCOfflineTest`.

## Datos técnicos

- Latencia: ~36 ms con el autotune natural, ~14 ms con LOW LAT (reportada al DAW, que la compensa automáticamente)
- CPU: ~2 % de un núcleo a 44.1 kHz
- Autotune: detección de tono YIN + TD-PSOLA (conserva formantes); precisión medida de ±2 cents
- Limitador suave de seguridad en la salida (nunca pasa de 0 dBFS)
- Hecho con [JUCE](https://juce.com) 8 (licencia AGPLv3 / comercial de JUCE)

---

## Top Strip 737

Channel strip de válvulas clase A (VST3 Windows/macOS + AU en macOS) modelado a nivel de circuito y **calibrado con las especificaciones publicadas del canal original** (hoja de datos y manual de operación). Panel foto-realista con la misma distribución del aparato, dibujado con el renderizador 3D propio.

| Sección | Qué hace (y con qué dato del hardware se calibró) |
|---|---|
| **Preamp (2 × 6922)** | PREAMP GAIN (escala LINE -28 a +9 dB), INPUT **LINE / INSTRUMENT / MIC** (MIC = trafo de entrada: más cuerpo en graves a nivel alto; INSTRUMENT = Hi-Z, más pares), **HIGH GAIN** (+8 dB en LINE, +18 dB en MIC/INST, menos realimentación), **PHASE REV**, **+48v** (decorativo). THD 0.025 % a +4 dBu, **0.5 % justo antes del recorte**, salida máxima **+30 dBu**, respuesta plana 10 Hz–20 kHz (±0.1 dB) |
| **High Pass** | 30–140 Hz, 6 dB/oct (**FILTER IN**) |
| **Compresor óptico** | THRESHOLD -30 a +20 dB (0 = 0 VU = -18 dBFS), COMPRESSION 1:1–20:1 (codo que se estrecha con la ratio), ATTACK 2–200 ms (más rápido con transitorios fuertes), RELEASE 100 ms–5 s en dos etapas **con memoria de la celda** (frases largas sueltan más despacio), triodo de ganancia. **EQ ▸ COMP PRE**, **METER** (VU en reducción de ganancia), sidechain enlazado en estéreo |
| **EQ discreto** | BASS shelf pasivo 15/30/60/150 Hz ±24 dB, LOW MID 35–450 Hz (x10: 350 Hz–4.5 kHz) ±16 dB, HIGH MID 220 Hz–2.8 kHz (x10: 2.2–28 kHz) ±16 dB, **HI-Q** (Q 0.2 → 0.85), TREBLE shelf pasivo 10/15/20/32 kHz ±20 dB, **SC ◂ MIDS** (las bandas medias solo en el sidechain = de-esser), **EQUALIZER IN** |
| **Salida** | OUTPUT -40 a +10 dB, VU de aguja (0 VU = +4 dBu), interruptor **POWER** (apagado = señal original, sin clicks) |

Calidad: todo el camino no lineal corre a **8x con filtros de -110 dB, en doble precisión y con anti-aliasing por antiderivada (ADAA)** en cada etapa de válvula: incluso con 13 dB de recorte a 7 kHz el aliasing queda por debajo de -94 dB. Las curvas del EQ coinciden con la función de transferencia del circuito con un error < 0.1 dB. Las perillas usan la misma escala impresa en el panel (el indicador apunta al número real).

Presets: *Default, Voz Calida, Voz Rap Presencia, Voz Aire (Pop), De-Esser (SC Mids), Bass DI, Guitarra Acustica, Color de Valvula, Valvula Caliente (High Gain), Bombo Peso Sub*.

Las pruebas `TopStripTest` comprueban cada dato de la especificación (THD, salida máxima, ganancias, HPF, curvas del EQ, compresor, release con memoria, SC ▸ MIDS, aliasing, bypass, presets).

### Top Strip 737 V2

Plugin aparte (el 737 original se conserva igual). Misma base de circuito, más:

- **Respuesta medida con 9 impulsos del aparato** (MIC, INSTRUMENT en ganancia alta y baja, LINE, con EQ y compresor). De cada captura se guardaron solo números ajustados, nunca los archivos:
  - MIC: paso bajo de 1er orden a 16.9 kHz (igual en ganancia alta y baja).
  - INSTRUMENT: paso alto 3.2 Hz; paso bajo 21.1 kHz con HIGH GAIN y 46 kHz sin él.
  - LINE: plana (referencia).
- Las capturas confirman la forma del circuito: pasa altos de 6 dB/oct (ajuste de 1er orden, error 0.03 dB) y el EQ (shelves de 1er orden, campanas Q 0.2/0.85). Con los ajustes del panel encontrados por búsqueda, el plugin reproduce las 5 capturas con un error máximo de 0.04 a 0.29 dB (prueba `TopStrip2Test`).
- **MIX** (compresión en paralelo) en la barra superior: la señal directa se alinea con el circuito dentro del sobremuestreo, sin filtro de peine (-0.002 dB a 18 kHz con 50 %).
- Panel afinado: biseles achaflanados con brillos especulares, cara torneada con brillo radial, línea indicadora blanca, botones con bombilla interna (centro rojo-rosado, bordes oscuros y canto visible), sombras más definidas, serigrafía negra, aluminio más claro con grano marcado, placas esmaltadas con bisel, tornillos y tuerca del jack cromados, LED rojo como el original y rayas de escala que no se cruzan.

### Top Strip 737 V3

Plugin aparte (V1 y V2 se conservan). Mismo sonido que la V2 (respuesta calibrada con los impulsos). El trabajo de esta versión es el realismo y el manejo:

- **Perillas en capas**: el cuerpo 3D (bisel, pared moleteada, sombra de contacto) se renderiza una vez. La textura de mecanizado gira con la perilla, así el brillo cambia un poco según el ángulo. El indicador blanco se dibuja con la luz fija arriba a la izquierda, con sombra y destello en el canto.
- **Textura por sección**: preamp torneado, compresor cepillado radial, EQ granallado mate con cara levemente cóncava.
- **Animación suave a 60 fps**: las perillas siguen al valor con inercia (también al cambiar de preset o al deshacer). Los botones encienden y apagan como una bombilla (~90 ms), con luz que se escapa por la ranura. El LED y la lámpara del VU calientan y se enfrían.
- **VU**:
  - Retroiluminación cálida con punto caliente.
  - Aguja afinada con física de VU real (2do orden: 99 % en 300 ms y 1.5 % de sobrepaso, sobre la tensión lineal, con topes).
  - Sombra de la aguja sobre la escala, reflejo tenue en el cristal.
  - Zona roja de 0 a +3, escala de porcentaje y marcas cada 0.5 dB.
  - Sombra interior del bisel, viñeta, reflejo curvo, canto brillante del cristal y luz que se escapa al bisel.
- **Metal**: micro rayas en el aluminio y la banda de reflejo del cepillado.
- **Barra superior**:
  - Logo HM MUSIC (monograma propio) y nombre TOP STRIP 737 V3 con presencia.
  - Selector de presets en pantalla de cristal.
  - **A/B** con copia, **deshacer/rehacer** por gesto.
  - Carga **DSP** medida, LED de señal e indicador **OS 8x**.

**Novedades 3.1**

- **Presets propios**: en el menú de presets, *Guardar como preset nuevo...* (con nombre), *Guardar cambios* y *Borrar*. Se guardan como archivos en `Documentos/AnalogHM/Top Strip 737 V3/Presets` (se pueden copiar a otra computadora o compartir) y aparecen en **MIS PRESETS**. Las flechas recorren los de fábrica y los tuyos. El proyecto recuerda qué preset propio estaba puesto.
- **MIC con válvulas empujadas** (3.1, reemplazado en 3.2 por la versión medida de abajo).

**Novedades 3.2: preamp ajustado a una referencia medida**

Se midieron 5 renders de un archivo de prueba (tonos de 100 Hz y 1 kHz de -36 a 0 dBFS, barrido, ruido rosa, ráfagas e IMD) con el preamp solo (sin EQ ni compresor), y el preamp se ajustó para dar lo mismo:

| Ajuste | Referencia | Top Strip 737 V3 |
|---|---|---|
| LINE -13 / 0 / +9 | -12.89 / -0.17 / +8.51 dB | igual (±0.01 dB) |
| MIC en el centro / al máximo | +13.48 / +29.6 dB | +13.50 / +29.50 dB |
| LINE + HIGH GAIN en el centro | +29.85 dB | +29.82 dB |
| Respuesta LINE / MIC | plana / -0.45 dB en 10 kHz, -1.42 en 20 kHz | igual (±0.1 dB) |
| 2º y 3º armónico, tonos de -36 a -6 dBFS antes del recorte | medidos | error máx 0.2 dB (2º) y 1.2 dB (3º) |
| Recorte (LINE + HIGH GAIN a -12 dBFS) | +14.11 dBFS, 3º -13.5 dB | +14.13 dBFS, 3º -14.0 dB |

- **LINE**: casi solo 2º armónico (2º = nivel de salida - 58.4 dB; en +9 con 0 dBFS: 0.32 % THD).
- **MIC** usa la escala exterior del panel (2 a 45): mucha más ganancia que LINE y 2.9 veces más 2º armónico (2º = salida - 49.2 dB, el 3º crece 2 dB por dB). Paso bajo suave (31 kHz).
- **HIGH GAIN**: +30 dB en LINE, con el color de MIC. En MIC e INSTRUMENT queda en +18 dB hasta medirlo.
- **PAD -20** (nuevo, en el lugar del +48v decorativo): baja 20 dB la entrada de MIC para fuentes fuertes.
- El color es igual en graves y agudos y no hay "fuente que cede": la distorsión depende solo del nivel de salida. Recorte de salida en +11.9 dBFS (duro arriba, suave abajo), sin aliasing (-90 dB con 20 dB de recorte, 8x + ADAA).
- Los presets con MIC se reajustaron para mantener el volumen. Medido con `tests/TopStrip3Test.cpp` (todas OK); `TopStrip3Test --render` pasa un archivo por el plugin para comparar.

**EQ ajustado a la misma referencia** (9 renders, una perilla cada vez):

| Banda | Cómo es en la referencia | Error del Top |
|---|---|---|
| BASS | shelf muy ancho: en 60 Hz +12 sube +14.8 dB abajo y todavía +2.9 dB en 1 kHz; al máximo +20.3 dB; bajar -12 en 150 Hz da -11.35 dB | < 0.2 dB |
| TREBLE | shelf muy ancho: en 15 kHz +12 empieza a subir desde ~1 kHz (+3.5 dB en 2 kHz, +14.1 dB en 20 kHz) | < 0.45 dB |
| LOW / HIGH MID | campanas anchas (Q 0.245) y HI-Q (Q 0.50); +12 en la perilla da +13.3 dB | < 1.4 dB (la frecuencia de la referencia se puso a mano) |

Subir y bajar los shelves no es simétrico, igual que en la referencia. LOW MID sin HI-Q usa la misma campana que HIGH MID hasta volver a medirlo.

**Compresor óptico ajustado a la misma referencia** (8 renders: tono en escalera de -40 a 0 dBFS, golpe corto y largo, tonos de 60 Hz / 1 kHz / 8 kHz):

- Modelo de la celda: el sidechain pasa por un paso alto (~72 Hz, los graves comprimen menos), el LED tiene umbral, la fotorresistencia se satura (~10 dB de reducción con RATIO 4) y su conducción sube en escala logarítmica: por eso el ataque "espera" y luego agarra de golpe, como en la referencia. No tiene memoria: suelta igual tras un golpe corto o una frase larga.
- THRESHOLD 0 y RATIO 4: empieza en ~-20 dBFS y baja 7.2 dB con 0 dBFS. RATIO 2 casi no comprime; al máximo empieza ~4 dB antes, baja hasta ~16 dB, agarra 3.5 veces más rápido y suelta 1.7 veces más lento.
- Error contra la referencia: reducción estable < 1 dB (2 dB con RATIO al máximo y 0 dBFS); ataque y release < 1.5 dB en todo el golpe.
- Los presets con compresor se reajustaron al nuevo umbral.

> Top Strip 737 es una emulación con diseño y textos propios (marca "TOP STRIP" / "Dj Pava Hm Music"). No está afiliado a Avalon Design ni a Universal Audio; no se usan sus nombres, logotipos ni archivos.

---

## Top Drums

Procesador para el bus de batería (VST3 Windows/macOS + AU en macOS): transient shaper + color + glue + asistente de mezcla con IA.

| Sección | Controles |
|---|---|
| **Transient** | **Attack** (golpe), **Sustain** (cola), **Speed**, **Focus** (Full / Kick / Snare / Hats) y barra de transientes en vivo |
| **Color** | **Weight** (sub + armónicos del kick/808), **Drive** (saturación tipo cinta), **Tone** (oscuro ↔ brillante), **Clip** (recorte suave para drums pesados) |
| **Glue** | Compresor de bus: Threshold, Ratio (1.5/2/4/10), Attack (0.1–30 ms), Release (0.1–1.2 s o **Auto**), Makeup, **Glue Mix** (paralelo), **SC HPF** (el kick no hace bombear) y VU de GR |
| **Output** | Output, Mix global, Power (bypass) y VU |

Oversampling 2x de fase lineal en el color: el MIX en paralelo no produce cancelaciones.

**Presets por género:** Bad Bunny Heavy, Reggaeton Moderno, Reggaeton Clasico, Dembow, Trap Latino, Corridos Tumbados, Bachata, Salsa, Merengue, Cumbia, Drill, Afrobeats, Pop, Hip-Hop Boom Bap, Rock, Lo-Fi.

### AI Mix Assistant
- **IA local (gratis, sin internet):** elige el **género**, pulsa **ANALIZAR DRUMS** y reproduce 8 s. Mide pegada (pico/RMS), peso de graves, brillo, fuerza de los transientes y golpes por segundo, lo compara con el perfil del género y da recomendaciones. **APLICAR IA** pone los ajustes sugeridos.
- **Claude online (opcional):** pulsa **CLAVE API** y pega una clave de API de Anthropic (se crea en console.anthropic.com, se paga aparte por uso y es distinta de la suscripción de Claude). La clave se guarda solo en tu ordenador. **PREGUNTAR A CLAUDE** envía las medidas y tus ajustes (no envía audio) y muestra los consejos; **APLICAR CLAUDE** pone sus ajustes.

> Los presets "Style"/con nombre de artista son ajustes inspirados en el sonido general de esos géneros. No están afiliados ni aprobados por los artistas.

---

## Top Vocal Chain V2

Segunda versión con **el mismo motor de sonido** que Top Vocal Chain y una interfaz nueva, oscura con acentos neón, pensada para trabajar rápido. Es un plugin aparte (la versión 1 sigue igual).

- **Cuatro tarjetas de un clic** (LED = encender, flechas = estilo, engranaje = ajustes finos):
  - **Afinación**: Natural, Suave, Moderno, Robot.
  - **Tono**: Oscuro, Cálido, Neutro, Brillante, Aire.
  - **Espacio**: Seco, Sala, Plate, Hall, Eco.
  - **Carácter**: Limpio, Válvula, Cinta, Transformador, Fuego.
- **Compresor**, **De-Esser** (nuevo: baja solo las "S") y **Doubler**, cada uno con su lectura y engranaje.
- **Tonalidad** (nota, Mayor/Menor, medidor de cents), **Velocidad** y **Humanizar**.
- **EQ** de 4 faders (Graves, Medios, Agudos, Aire) con analizador y curva en vivo.
- **Reverb** y **Delay** con pantalla de puntos animada.
- **Aire**, **Armónicos**, **Saturación** y **Ancho**.
- Arriba: presets (clic en el nombre para la lista), **+** para guardar, **Antes/Después**, **A/B**, **UNDO/REDO**, **ASSIST** (la IA escucha 8 s y propone ajustes; tú decides si aplicarlos) y idioma **ES/EN**.
- Abajo: entrada, ayuda del control bajo el mouse, **MIX** y salida (arrastra los valores; doble clic = reset).
- Firma: *by Dj Pava Hm Music*.

---

## Top Vocal Galaxy (antes Top Vocal Chain V3)

Tercera versión del Top Vocal Chain, ahora con nombre propio. Plugin aparte (V1 y V2 siguen igual). El VST3 se llama **Top Vocal Galaxy** y por dentro tiene el mismo código de plugin que el V3 (en FL Studio puede que tengas que volver a escanear los plugins).

**Diseño espacial propio de AnalogHM**: fondo de nebulosa con estrellas que titilan, logo de una galaxia que gira y paneles de cristal. Cada módulo es un astro que reacciona a tu voz:

| Módulo | Astro | Qué hace el astro |
|---|---|---|
| **DYNAMICS** (naranja) | Una estrella | Su corona crece cuando el compresor trabaja |
| **TONE** (verde) | Un planeta de bandas | Las bandas giran y la aurora del polo brilla con tu voz |
| **SPACE** (lila) | Un planeta con anillos | Los anillos brillan más con más reverb |
| **SFX** (rosa) | Un púlsar | Sus dos rayos de luz crecen con la cantidad de efecto |

**Los modos son lunas en órbita** alrededor de cada astro: haz clic en una luna para elegir ese modo (o usa las flechas). La luna blanca grande es el modo actual y la órbita gira para traerla al frente. El botón de encendido está arriba a la izquierda de cada módulo y la perilla pequeña es el trim.

**Perillas orbitales**: cada perilla es una luna oscura con un satélite que deja una estela de cometa del color del módulo (las de ± salen desde el centro). Doble clic = valor inicial; Shift = ajuste fino.

| Módulo | Modos | Panel de abajo |
|---|---|---|
| **DYNAMICS** | OPTO FET, SMOOTH, VCA FET, MODERN, BUS GLUE, TUBE FET, FET | **GATE** (abajo = apagado), medidores **GR** y **DS**, **COMP**, **COLOR** (0 % brillante, 50 % neutro, 100 % oscuro), **DE-ESS** y **FOCUS** (4–20 kHz) |
| **TONE** | NATURAL, CLEAR, VINTAGE, CLASSIC, WARM TUBE, CITY, SCULPT | Espectro y curva del EQ con las manijas **L** (Low Cut) y **H** (High Cut) de 18 dB/oct, faders **LOW / MID / HIGH** (±100 %) y **AIR+**, **ST / MID**, cajas **LOW CUT** y **HIGH CUT** |
| **SPACE** | DARK HALL, PLATE, LARGE ROOM, VIBRANT, DIGITAL, ROOM, CHAMBER, SHORT PLATE, CRYSTAL, BRIGHT HALL, ENDLESS, RETRO, AMBIENCE, MASSIVE | Ventana con la caída de la reverb (graves, medios y agudos) y los ecos del delay, **VRB DUCK**, **DLY DUCK**, **REVERB**, **DELAY**, **TIME**, **RATE** (sigue el tempo), **PP** (ping pong) y tono del espacio |
| **SFX** | WIDENER, CHORUS, TAPE SAT, SUPER MOD, PHASER, UNISON, AMP, ANALOG HOT, TUBE HOT, TAPE HOT, PHONE | **SFX**, **ENHANCER**, **SPC POST** (reverb y delay después del SFX) y **FLT POST** (Low / High Cut después del SFX) |

Arriba: Undo / Redo, presets (clic en el nombre = lista, **+** = guardar el tuyo), **AI** (la IA escucha tu voz y propone ajustes) y **Bypass**. Abajo: Input y Output con sus medidores.

**Los cuatro módulos están ajustados a una referencia de software que eligió el usuario**, medida con un archivo de prueba (escalones de nivel, ráfagas, barrido, voz sintética con "s", compuerta, ruido rosa y tono largo). La cadena: entrada → DYNAMICS → TONE → SFX → SPACE → salida (SPC POST cambia el orden de SFX y SPACE).

Qué se igualó (medido con `tests/V3Test.cpp`, todas las pruebas OK):

- **DYNAMICS**: compresor de 2 etapas por modo (curva con knee + ataque/release medidos, filtro de graves y lookahead donde la referencia lo tiene). Curva con error < 0.4 dB en 5 modos (< 1.3 dB en TUBE FET y FET); COMP al 25 / 50 / 100 % como la referencia; ataque y release con error < 1 dB; COLOR, DE-ESS y GATE iguales.
- **TONE**: las curvas de los 7 modos y de LOW / MID / HIGH / AIR+ con error < 1 dB; plano no cambia el sonido.
- **SPACE**: 14 reverbs FDN con caída distinta en graves, medios y agudos; nivel de reverb por octava con error < 0.3 dB y tiempo de caída cercano a la referencia; estéreo descorrelacionado como la referencia; TIME y tono del espacio medidos. Delay con eco de −4.4 dB y repeticiones de −12.5 dB (al 50 %), ping pong y ducking con release de ~0.25 s.
- **SFX**: los 6 de saturación (TAPE SAT, AMP, ANALOG HOT, TUBE HOT, TAPE HOT, PHONE) y el ENHANCER copian la ganancia según el nivel, los armónicos y el tono medidos; WIDENER y UNISON con detune de ±9.85 cents; CHORUS, SUPER MOD y PHASER con LFO de 0.3 Hz y nivel / estéreo cercanos a la referencia.
- Latencia fija del V3: 4 ms (lookahead del compresor), aunque DYNAMICS esté apagado.
- `TVCV3Test --render entrada.f32 salida.f32 [id=valor]` pasa un archivo por el V3 para comparar.

## Top Blue Comp

Compresor óptico a válvulas (VST3 Windows/macOS + AU en macOS), con diseño espacial: las perillas son planetas en órbita y el medidor es una ventana redonda donde la aguja es el rayo de la lámpara óptica, que brilla más cuanto más comprime (abajo muestra el número exacto).

El motor (`TubeOptoCompressor`) está basado en el código de Dj Pava HM y calibrado con mediciones de una referencia de software que eligió el usuario (escalones de nivel, ráfagas de 50 ms a 4 s, barridos y el filtro del sidechain):

- **Fixed**: detector doble (uno rápido y uno lento a la vez), con ataque y release automáticos.
- **Fix/Man**: el mismo detector, con el release a mano (de unos 30 ms a varios segundos).
- **Manual**: el ataque es una espera antes de comprimir (de 4 a 62 ms) y el release baja a velocidad casi pareja (de unos 13 ms a varios segundos).
- **Curva**: codo suave de unos 3 dB; el ratio actúa sobre todo cuando la señal pasa unos 10 dB el threshold.
- **Filtro del sidechain** de 2º orden.
- **Color** muy sutil con el COLOR en 100 %: 2º armónico más fuerte en graves, +0.3 dB en 20-30 Hz y +0.2 dB en agudos. En 200 % se suma la válvula.
- **GAIN limpio** después del color: no recorta aunque la salida pase de 0 dBFS.
- Procesado con oversampling 2x de fase lineal (el Dry/Wet en paralelo no cancela).

| Control | Qué hace |
|---|---|
| **GAIN** | Volumen de salida (-20 a +30 dB), limpio |
| **RATIO** | 2:1 a 10:1 (empieza en 2:1) |
| **THRESHOLD** | A la derecha = más compresión (0 a -40); todo a la izquierda = **off** (solo color) |
| **DRY / WET** | Compresión en paralelo |
| **ATTACK / RELEASE** | Rápido ↔ lento (la perilla muestra el tiempo) |
| **ATTACK/RELEASE SELECT** | **Fixed** (automático), **Fix/Man** (ataque automático, release a mano), **Manual** |
| **SIDECHAIN HPF** | Off, 60, 120, 180, 250, 500 |
| **LR / M / S / Δ** | Estéreo enlazado, solo centro, solo lados, delta (escucha lo que se quita) |
| **COLOR** | 0 = limpio, 100 % = color normal, 200 % = más válvula |
| **Medidor** | Entrada, Compresión o Salida, con la lectura en número |

> Desde esta versión el threshold está calibrado de nuevo: una sesión vieja con el mismo número comprime unos 12 dB más. Los presets ya vienen corregidos.

> El color está modelado matemáticamente. Top Blue Comp es un diseño propio y no está afiliado a ningún fabricante.

---

## Top Choir

Crea un **coro a partir de una sola voz** (VST3 Windows/macOS + AU en macOS), diseño propio.

1. **Arrastra tu voz** (WAV, AIFF, FLAC o MP3) o pulsa **Buscar archivo**.
2. Elige el **Modelo** de coro: Gospel, Pop, Clasico, Urbano, Etereo o Iglesia (cuántas voces, cuánto se desafinan entre ellas, diferencia de tiempo, vibrato, formantes y sala).
3. Elige el **Micrófono**: Tubo Clasico, Condensador Estudio, Ribbon, Dinamico Broadcast o Valvula Vintage (color de EQ).
4. Añade **Octava Arriba / Abajo** y **Armonías**: **Tercera** y **Quinta**, arriba o abajo, **dentro de la tonalidad** (Tono + Escala; en el botón de Tono puedes **detectar la tonalidad** de tu voz).
5. **ST / MONO** y **Crear Voces**: genera el coro y lo guarda como WAV de 24 bits en *Documentos/Top Choir*.
6. **Arrastra el coro a FL Studio** desde el recuadro de resultado (o **Abrir carpeta**). Con **▶** lo escuchas en el plugin y con **M** lo escuchas junto a tu voz original.

Cada cantante del coro se crea con PSOLA (cambia la nota sin efecto "ardilla"), con su propia afinación, tiempo, formante, vibrato y lugar en el estéreo.

> Top Choir no está afiliado a ningún otro producto de coros.

## Top Voice MIDI

Convierte tu voz en MIDI en tiempo real: canta o tararea y salen notas; haz beatbox y salen golpes de batería.

- **Melodía**: detección de tono de baja latencia (~20-25 ms), velocidad según tu volumen, octava, respuesta y estabilidad.
- **Ritmo**: 4 pads (Bombo, Caja, Hi-Hat, Extra). Pulsa **ENTRENAR**, haz el sonido 5-10 veces y listo. Sin entrenar ya reconoce graves/medios/agudos.
- **Armonía**: tonalidad automática, 7 escalas, escala personalizada (toca las teclas o **APRENDER CON MI VOZ**) y acordes (mayor, menor, diatónico, 7ma, power, sus, maj7, min7, add9 o personalizado) con voicing e inversión.
- **Expresión**: pitch bend *Inteligente* (te sostiene en la nota) o *Exacto*, y 4 CC (envolvente, brillo, afinación, vocal a/u).
- **Captura**: graba el MIDI dentro del plugin, limpia notas fantasma, compensa la latencia y exporta un `.mid` que arrastras al DAW.
- **Sinte de prueba** integrado para oír las notas sin cargar instrumento.

Para tocar un instrumento de FL Studio en vivo: en el engrane del plugin → ajustes del wrapper → MIDI → *Output port* = 1, y en el instrumento *Input port* = 1. En otros DAW puedes usar loopMIDI y elegirlo en **Salida MIDI**.

> Top Voice MIDI es un diseño propio y no está afiliado a Vochlea ni a Dubler.

## Top Note Editor

Editor de notas por "blobs": ves cada nota cantada como una forma en un piano roll y la editas a mano.

1. **TRANSFERIR**: pulsa y dale play en tu DAW a la pista de voz; pulsa otra vez para terminar. La toma queda anclada a la línea de tiempo y al reproducir suena con tus ediciones en su sitio. También puedes **IMPORTAR** o arrastrar un WAV/AIFF/FLAC/MP3.
2. Algoritmo **Melódico** (voz e instrumentos de una nota) o **Percusivo** (batería: todas las notas en una línea).
3. Herramientas:
   - **Principal**: arriba/abajo = tono por semitonos (Alt = centésimas), izquierda/derecha = tiempo con cuadrícula (Alt = libre), bordes = duración, doble clic = afinar, doble clic justo encima = dividir (en la unión = unir).
   - **Modulación** (vibrato 0-200 %), **Deriva**, **Formantes** (timbre sin cambiar la nota), **Amplitud** (volumen y silenciar), **Separar**.
4. Macros: **Corregir afinación** (centro y deriva), **Cuantizar tiempo** (1/4 … 1/32 al tempo del DAW) y **Nivelar notas**.
5. Tonalidad/escala con **Ajustar a escala**, deshacer/rehacer, PLAY interno y **EXPORTAR WAV** para arrastrar al DAW.

Atajos: Ctrl+Z / Ctrl+Y, Ctrl+A, flechas (tono y tiempo), Supr (silenciar), espacio (play), Ctrl+rueda (zoom).

> Top Note Editor es un diseño propio y no está afiliado a Celemony ni a Melodyne. No incluye el algoritmo polifónico (acordes) ni el editor de sonido espectral.

### Motor nuevo (v2)
- Las notas editadas se procesan en **islas continuas**, con transiciones de tono suaves entre notas. Antes cada nota se cortaba y se pegaba, y eso causaba clics y "voces dobles" en los bordes.
- **Re-alineado**: en los bordes de cada isla, el audio procesado vuelve a coincidir en fase con el original (−42 dB de diferencia en el empalme). Lo que no editas queda idéntico.
- **Control de volumen**: al subir o bajar el tono, la nota conserva su volumen original (antes perdía ~1.7 dB).
- Marcas de tono alineadas por correlación, igual que el HIGH Q de Top Tune.
- **Navegación**: barras de desplazamiento abajo y a la derecha, ← → (Shift = página), Inicio/Fin, Shift+rueda o rueda sobre la regla, Alt+arrastrar o botón central (mano). Además, la vista sigue la reproducción.
- **Arrastrar al DAW** (botón naranja abajo a la derecha): agárralo y suéltalo en la lista de reproducción. Crea la voz afinada sola (y la reutiliza si no cambiaste nada). Con **"Empezar en el compás 1"**, el WAV trae silencio hasta donde empezaba la toma, así que al soltarlo en el compás 1 queda alineado con la voz original. Un clic sin arrastrar abre la carpeta del archivo.

## Top Smooth

Supresor dinámico de resonancias: encuentra las frecuencias que "pican" (dureza, silbidos, resonancias de sala o de micro) y las baja solo mientras suenan, sin apagar el resto.

- **Profundidad** (cuánto baja), **Detalle** (cortes estrechos en los picos más marcados ↔ cortes amplios y suaves), **Ataque**, **Release**, **Corte máx**, **Inclinación**, **Mezcla** y **Trim**.
- Modos **Suave** (umbral adaptativo, el más transparente) y **Duro** (más preciso y fuerte).
- **Fase lineal** (máxima calidad, latencia compensada por el DAW) o **Baja latencia (0 ms)** para grabar o en vivo.
- **Foco**: 5 puntos arrastrables en la gráfica para trabajar más o menos en cada zona, más cortes grave/agudo.
- Estéreo **Enlazado**, **L / R** o **Mid / Side**, **sidechain** externo, **Delta** (escucha solo lo que se quita) y 10 presets.

> Top Smooth es un diseño propio y no está afiliado a oeksound ni a soothe.

## Top Master

Suite de mastering todo en uno con asistente.

- **Asistente de mastering**: eliges género (Pop, Hip-Hop/Trap, Reggaetón/Urbano, Dembow, Tropical, EDM, Rock, R&B, Acústico), volumen final (Streaming -14, -11, -9, Club -7.5 LUFS) e intensidad; pulsas **ESCUCHAR**, le das play a la parte más fuerte y arma la cadena: EQ hacia el balance tonal del género, dinámica de 3 bandas, graves en mono, imagen estéreo, brillo y el Maximizador con la ganancia exacta para llegar al LUFS (simula la cadena antes de aplicarla). También puede usar **tu canción de referencia** como objetivo de tono y volumen.
- **Módulos** (se pueden reordenar): Ecualizador 8 bandas (estéreo/Mid/Side), EQ Dinámico, Moldeador Espectral, Dinámica multibanda, Control de Graves, Impacto, Deslimitador, Claridad, Excitador, Cinta Vintage, Imagen Estéreo, **Maximizador** true-peak (Transparente, Punch, Agresivo, Clipper) y Dither.
- **Medidores**: LUFS integrado / corto / momentáneo, true peak, reducción del maximizador y correlación.
- **Referencia A/B** con **igualar volumen**, y bypass igualado para comparar de forma justa.

> Top Master es un diseño propio y no está afiliado a iZotope ni a Ozone. No incluye separación de stems (Stem EQ / Master Rebalance) ni Codec Preview.

## Top Rack

Rack de mezcla modular: 8 ranuras donde pones los módulos que quieras, en el orden que quieras.

- **15 módulos**: EQ Clase A (estilo británico con dos medios), EQ Consola (4 bandas, tipo Negro/Marrón), EQ Americano (pasos con Q proporcional), EQ de Aire, Comp FET (con modo "Todos"), Comp VCA, Comp Óptico, Comp Bus (auto release), Estresador (ratios por pasos, Nuke, Dist 2/3), Monstruo (paralelo extremo), De-Esser, Puerta, Revivir (Brillo/Cuerpo), Bombardero (Golpe/Cuerpo/Crunch/Mezcla) y Trim.
- **Por ranura**: encendido, **trim** de entrada, **sidechain externo** para los módulos de dinámica, subir/bajar y quitar.
- **4 Macros**: clic derecho en cualquier perilla → asignar a una macro; una perilla mueve varias a la vez.
- **8 Dream Strips** para guardar y cargar cadenas con un clic, **11 presets de cadena** (voz pop, voz urbana, rap, bombo, caja, bajo, guitarra, bus de batería, mix bus, piano), **oversampling 2x**, entrada, salida y mezcla global.

> Top Rack es un diseño propio inspirado en los racks modulares de mezcla; no está afiliado a Slate Digital ni usa sus nombres ni gráficos. Los módulos imitan el estilo de equipos clásicos, no son modelados medidos de un equipo concreto.

- **Interfaz estilo rack de hardware**: los módulos van lado a lado (desplazamiento horizontal), cada uno con su propio frente (VU, LEDs, perillas estriadas, de tapa de color, cromadas o "pico de pollo").
- **Navegador** a la izquierda con miniaturas, categorías y buscador: clic o arrastra un módulo al rack. Pestaña **Macro** con las 4 macros.
- Por ranura: encendido, **S** (solo), menú del módulo (cambiar, mover, quitar), **OUT GAIN** y sidechain **INT/EXT**.
- Barra superior: cadena de presets, **UNDO/REDO**, **A/B** con copia, vaciar rack, **HQ** y entrada/salida/mezcla. Fila de **Dream Strips**.

## Top Console B

Canal de consola estilo serie 4000 (diseño y nombre propios, sin relación con ningún fabricante). **Versión 2.1**: dos motores de sonido, el **CLÁSICO** (modelado con las especificaciones publicadas del hardware) y el **Motor HM** (lo que una consola real no puede hacer).

- Interfaz estilo consola: filtros y EQ a la izquierda, medidores de entrada/salida, fader VCA al centro y dinámica a la derecha.
- **Entrada**: in trim ±20 dB, DRIVE con botón pre, inversión de fase y modo HQ (oversampling 2x).
  - El **DRIVE** sube la ganancia del preamp (hasta +24 dB) contra su techo real de +22 dBu, como al subir la ganancia en la consola: 0 = limpio, 30 = calor, 60 = color claro, 100 = saturado. El transformador satura primero los graves (sin comerse más de 6 dB) y el amplificador recorta suave y un poco asimétrico (2o armónico = cuerpo). Un igualador lento devuelve el volumen, así el DRIVE cambia el color y no el volumen.
- **Imagen**: width (0–2), pan, MONO y CUT.
- **EQ en tres versiones** (selector junto a FILTERS):
  - **B**: ±15 dB, Q 0.5–2.5, shelves de 6 dB/oct, campana Q 0.8, filtros de 12 dB/oct.
  - **MARRÓN**: como la B pero con medios más anchos y suaves.
  - **NEGRO**: ±18 dB, Q hasta 4, shelves de 12 dB/oct, campana Q 1.3 y pasa altos de 18 dB/oct.
  - Bandas: HF 1.5–16 kHz, HMF 0.6–7 kHz, LMF 0.2–2.5 kHz, LF 30–450 Hz; HPF 16–350 Hz y LPF 3–22 kHz. Q constante (el corte es espejo del realce).
  - Filtros "a la medida": las campanas y shelves siguen la curva analógica hasta 20 kHz, sin aplastarse cerca de Nyquist.
- **Dinámica en dos versiones** (selector B / E debajo de COMPRESSOR):
  - **B**: detección de pico con realimentación, ratios fijos 1…∞ y posición **ds** de de-esser.
  - **E**: detección RMS, rodilla suave (**DURA** = rodilla dura), ratio continuo 1:1 a ∞, ataque según la música (3–30 ms; rápido 3 ms para 20 dB), release logarítmico o lineal (**LIN**, que sube el umbral 6 dB).
  - Las dos con make-up automático (al bajar el umbral sube la ganancia), **mix** paralelo y LEDs de atenuación.
  - Gate 20:1 o expansor 2:1, con range 0–40 dB, histéresis, hold y ataque de 1.5 ms (rápido 0.1 ms).
- **Fader VCA**: armónicos que cambian con el nivel (2o cerca de −60 dB a 0 dBu; al empujar el fader bajan los pares y suben los impares) y recorte suave a +26 dBu (0 dBu = −18 dBFS).
- **RUIDO** (ruido de fondo de unos −94 dBu) y **VAR** (L y R con pequeñas tolerancias, como dos canales reales), apagados por defecto.
- **Visor de ruteo**: qué alimenta el sidechain (filtros, EQ, externo), orden de los procesos y escucha del sidechain (listen s/c).
- **Motor HM** (selector CLÁSICO / HM en la barra inferior; usa las mismas perillas):
  - **Preamp que deja pasar el golpe**: la saturación se aparta en cada transiente y vuelve en el cuerpo del sonido, así el DRIVE calienta sin aplastar el ataque. Los armónicos se equilibran solos: en un sonido oscuro agrega impares (presencia), en uno brillante pares (calidez).
  - **EQ vivo**: cada banda escucha su zona. Los cortes son suaves mientras todo está parejo y se hacen hondos solo cuando la resonancia aparece; los realces se apartan cuando esa zona ya viene fuerte (nada de agudos que pinchan).
  - **Compresor de dos cerebros**: mide cuerpo (RMS) y golpe (pico) a la vez, oye como el oído (los graves no lo disparan de más), deja pasar los primeros ms del golpe y suelta al tempo de la canción (el release se ajusta a la figura musical más cercana: 1/32 a 1 compás). Los picos cortos sueltan rápido y la compresión sostenida con el release.
  - **Gate que reconoce el instrumento**: aprende la huella del sonido con los golpes fuertes y no abre con lo que se cuela de otros instrumentos (por ejemplo el hi-hat en el micro de la caja). Escucha 2 ms antes de abrir y cierra siguiendo la cola natural de cada golpe. Si cambias de instrumento, vuelve a aprender solo.
  - Atrasa el audio 4 ms para escuchar antes de abrir (el DAW lo compensa solo).
- Barra inferior: UNDO/REDO, comparación A/B, navegación de presets, selector de motor, RUIDO, VAR y HQ.
- 20 presets: los 11 de siempre + Voz negro + E, Rap al frente E, Bombo negro, Caja marrón, Bus suave E, HM Voz viva, HM Caja que reconoce, HM Bombo con golpe y HM Bus al tempo.
- 69 pruebas automáticas (incluye que el DRIVE se oiga y crezca paso a paso con el volumen igualado): las del motor clásico comparan cada parte con los datos del hardware; las del Motor HM comprueban cada idea nueva (golpe limpio, armónicos, EQ vivo, oído, guardia del golpe, release al tempo, huella del gate y cola).


## Top Console E

Canal de consola **aparte** (Top Console B 2.1 queda igual), con el mismo tablero de Top Console B en color acero azulado. Su sonido está **ajustado con 32 mediciones de una referencia de software que eligió el usuario**, hechas con `prueba_VOX_AnalogHM.wav` (barrido, escalera de 1 kHz, tonos graves, ráfagas, compuerta, ruido rosa e IMD).

- **Preamp**: entrada **LINE** (±20.5 dB) o **MIC** (−20 a +70 dB, con **XFMR** y **PAD** de −20 dB), **Ø** y **pre** (apagado = sin color). Como en la referencia, la ganancia cambia el volumen: si subes LINE o MIC, baja el **out trim** lo mismo.
  - 2o armónico que crece 1 dB por cada dB (−57.9 dB con 0 dBFS adentro) y recorte casi duro cerca de +4 dBFS (3er armónico de −10 dB cuando se satura de más).
  - Acople de entrada de 2o orden a 18 Hz y caída mínima arriba (−0.1 dB a 20 kHz). El XFMR agrega un poco de 3er armónico en los graves.
- **Filtros**: pasa altos de **18 dB/oct en NEGRO** y **12 dB/oct en MARRÓN**, pasa bajos de 12 dB/oct. El pasa altos negro sube la banda de paso +0.7 dB (+0.2 dB al tope) y el marrón la baja 0.18 dB, como en la medición.
- **EQ** (selector MARRÓN / NEGRO):
  - **NEGRO** (±18 dB): medios cuya campana se ensancha al subir la ganancia (perilla +5 → 3.7 dB, +15 → 15.6 dB), shelf de graves de 6 dB/oct con un pequeño valle encima, shelf de agudos suave, campanas LF y HF anchas.
  - **MARRÓN** (±15 dB): medios de Q fija y shelf de agudos con joroba (sube hasta 5 kHz y baja un poco arriba).
  - Curvas "a la medida": siguen la forma analógica hasta 20 kHz.
- **Compresor**: ratio continuo de 1:1 (apagado) a ∞, umbral −20 a +10, release 0.1–4 s, ataque **automático** (≈50 ms) o **rápido** (≈1.4 ms). Rodilla muy suave (16 a 26 dB según el ratio), make-up automático medido y release doble (con valores altos suelta rápido y después lento).
- **Gate / expansor** (selector **EXP / G1 / G2**): expansor 1:2.1, gate con histéresis corta (G1) o de 10 dB (G2, no titubea en las colas), range 0–40, release 0.1–4 s y ataque rápido.
- Igual que en B: imagen (width, pan, MONO, CUT), fader, out trim, mezcla paralela del compresor, sidechain (filtros, EQ, externo, listen), A/B, presets, RUIDO, VAR y HQ (oversampling 2x).

Qué se igualó (medido con `tests/TopConsoleETest.cpp` contra `tests/TopConsoleERef.h`):

| Parte | Diferencia con la medición |
|---|---|
| Respuesta base y filtros | < 0.05 dB (pasa altos al tope y pasa bajos: < 0.5 dB en la pendiente) |
| Bandas del EQ (11 casos) | rms 0.01–0.24 dB (hasta 0.8 dB cerca de 16 kHz en las campanas y shelves de agudos) |
| Preamp (escalera de 1 kHz) | ganancia < 0.25 dB, 2o armónico < 0.2 dB, 3o < 4 dB |
| Compresor (6 ajustes) | curva estática < 0.45 dB; ráfagas < 1.2 dB |
| Expansor y gates | expansor < 0.2 dB; los gates abren y cierran en los mismos pasos |

Aproximaciones: el MARRÓN en LF y LMF no se midió (usa las formas del negro, con Q fija), el fader es limpio, y los tiempos del gate salen de una sola posición de release.

## Top Meter

Medidor profesional de sonoridad y nivel (diseño propio, sin relación con ningún fabricante).

- **Sonoridad ITU-R BS.1770-4 / EBU R128**:
  - Integrated (con compuertas), Short-Term, Momentary y sus máximos;
  - LRA (EBU Tech 3342), PLR y PSR;
  - verificado con las señales de prueba EBU Tech 3341/3342 (±0.02 LU).
- **True Peak** con sobremuestreo x4.
- Gráfica de historia (10 s a 10 min) con objetivo, histograma y vista general para revisar lo anterior.
- Objetivos: -9, -14 (Spotify/YouTube), -16 (Apple Music), -18 (podcast), -23 (EBU) y -24 LUFS (ATSC).
- **Level**: barras L/R de pico o true peak con retención, cajas de pico y RMS (máx/actual), goniómetro, balance y correlación.
- **VU** analógicos L/R con referencia ajustable (0 VU = -18 dBFS por defecto).
- **Espectro** en tercios de octava (31 bandas) con picos, promedio y lectura por banda.
- DAW Sync (reinicia al dar play), pausa, reset, nombre de canal editable, UNDO/REDO, A/B y presets.

## Top Mini CH

Canal compacto estilo módulo 500 de mini consola (diseño y nombre propios, sin relación con ningún fabricante).

- **INPUT**: GAIN ±20 dB (preamp limpio), Ø, **COLOR** (armónicos analógicos, en el lugar del 48V del hardware), filtro pasa altos **75 Hz 12 dB/oct**, medidor de 5 LED en dBu (0 dBu = -18 dBFS).
- **EQ** de 2 bandas ±15 dB: HF shelf 3.5 kHz o campana 5 kHz (BELL); LF shelf 60 Hz o campana 200 Hz (BELL); EQ IN.
- **COMP** de una perilla: THRESHOLD +10 a -20 dBu, relación fija 2:1 con rodilla suave, feed-forward, ataque según el programa y release fijo, compensación automática suave y LEDs de reducción (verde/amarillo/rojo).
- **[LINE]** (9 dB menos de ganancia) y **Hi-Z** (carácter de entrada de instrumento).
- 10 presets (clic derecho o clic abajo en "MiNi").

## Top Mic Collection

Emulador de micrófonos de **AnalogHM** (modelos con nombres propios; cada uno se inspira en un clásico de estudio, indicado en su descripción). Rediseñado por completo:

- **Curvas medidas, no aproximadas**: la respuesta de cada micrófono se armó con las hojas de datos y pruebas publicadas (Sound On Sound, Mix, Tape Op, bonedo, fabricantes). Por ejemplo, el estilo 103 es plano hasta 5 kHz con una meseta de +4 dB hasta 15 kHz y sin transformador; el estilo 87 tiene algo de calidez en 100-200 Hz, un pico definido en ~9 kHz y transformador de salida. Cada curva se ajusta con filtros invertibles con error ≤ 0.44 dB.
- **SOURCE MIC exacto**: el micro con el que grabaste se quita con su curva invertida (mismo origen y destino = plano dentro de 0.06 dB). Incluye **Neumann TLM 103**, **AKG C414 XLII**, **Neumann U 87 Ai** y tipos genéricos.
- **Proximidad física**: depende del patrón (la figura 8 suma más graves que la cardioide), de la **DISTANCIA** real a la que grabaste y de la **CERCANÍA** del micro virtual; de costado no hay proximidad; Variable-D casi no tiene.
- **Fuera de eje** según el tamaño del diafragma (los agudos caen más que los graves) y patrones propios de cada micro (en los multipatrón el timbre cambia con el patrón).
- **Electrónica**: válvula/FET con los armónicos según el SPL máximo de cada hoja de datos y transformador con saturación por flujo (la calidez en graves fuertes que no tiene un micro sin transformador). Sin aliasing (< -130 dB) y sin latencia.
- **16 micrófonos** dibujados en 3D por pixel (rejilla tejida, cápsula visible, acabados metálicos y pintados, placa "HM"); diseños propios, no copias.
- Gráfica de respuesta (resultado, curva medida y origen), diagrama polar con la posición de la voz, **DUAL** con mezcla A/B y 21 presets.

## Top Locker

Colección virtual de 12 micrófonos (versión 2.0) con preamp y sala integrados. Cada micrófono no es solo una EQ: tiene su propia **respuesta en frecuencia**, **saturación y armónicos** (válvula = pares, dinámico y cinta = impares), **transientes**, **compresión natural** en niveles altos, **efecto de proximidad** y **cuánta sala capta**.

- **Micrófonos** dibujados al estilo foto (malla cuadrada tejida, níquel mate, suspensión elástica, sombras y reflejos), con nombres propios; debajo de cada uno dice a cuál imita: Studio Silver (U87 Ai), Modern Silver (TLM 103), Gold Detail (C414 XLII), Crown Tube (C-800G), Classic Tube (ELA M 251), Black Reference (Manley Reference), Broadcast Black (SM7B), Ribbon Modern (R-121), Ribbon Classic (4038), Air Tube (C12), Velvet Tube (M49), Voice Line (RE20). Al elegir uno se enciende un foco de luz.
- **SOURCE MIC**: le dices con qué grabaste (incluye **Neumann TLM 103** y **AKG C414 XLII**) y le quita ese color antes de poner el nuevo micrófono.
- **Mic Position**: ángulo de 0° (en eje) a 90°, con vista desde arriba donde el micrófono gira y se ve su patrón polar.
- **Proximity**: distancia de ~2 a ~60 cm, con vista de lado (persona y micrófono) y zonas Close / Medium / Far.
- **Tone Control**: Low (60/100/200/300 Hz, Shelf o Bell), Mid (400 Hz a 5 kHz), High (5 a 16 kHz, Shelf o Bell) y curva de EQ en pantalla junto al color del micrófono.
- **Character**: circuitos Clean, Modern, Vintage, Tube, Transformer, Analog y Smooth, con cantidad Clean ↔ Color.
- **Mic Preamp**: N-73 (Neve-style), A-12 (API-style), S-4K (SSL-style), T-76 (Tube-style), M-70 (Modern clean), V-610 (Vintage tube) o Clean, con **Drive** (color) e **Input** (nivel que entra: más saturación, salida compensada).
- **Room**: Vocal Booth, Studio A, Studio B, Live Room, Hall, Plate, Chamber, Habitación vintage o seco, con Amount, Size, Decay, Early Reflections, Width y Damping.
- 19 presets (Male/Female Vocal, Trap, Dembow, Reggaeton, Rap, R&B, Pop, Balada, Drill, Afrobeat, Podcast, Rock, Coro, Plate, Transformador, Lofi 610...). Los presets no cambian tu SOURCE MIC. **Save/Load** para tus propios presets.
- Sobremuestreo 2x (49 muestras de latencia, compensada). Ventana escalable.

## Top Cápsula

Gabinete de micrófonos: le quita a tu voz el color del micrófono con el que la grabaste y le pone el de uno de **9 micrófonos de estudio**. **Versión 2:** sonido rehecho micrófono por micrófono con las respuestas publicadas de cada uno, y ventana nueva con los micrófonos en 3D.

**Los 9 micrófonos** (nombres propios; el estilo solo indica a qué sonido se parece cada uno):

| Sonido | Estilo | De dónde sale la curva | Patrones | Electrónica |
|---|---|---|---|---|
| Terciopelo | M 49 | gráfica oficial de la reedición | cardioide, omni, ocho | válvula, 0.5 % a 125 dB SPL |
| Estudio | U 87 | gráfica oficial | cardioide, omni, ocho | transistor y transformador, 0.5 % a 117 dB |
| Cálido | U 67 | gráfica oficial de la reedición | cardioide, omni, ocho | válvula, 0.5 % a 114 dB |
| Gigante | U 47 | gráficas oficiales de la reedición actual, con cápsula M7 (cardioide, omni de frente y omni por detrás) | cardioide, omni | válvula y transformador grande, 1 % a 127 dB |
| Golpe | 47 FET | gráfica oficial | cardioide | transistor, 0.5 % a 137 dB |
| Seda | C12 | manual oficial del C12 VR | cardioide, omni, ocho | válvula fina |
| Brillo | C414 | manual oficial del C414 XLII | cardioide, omni, ocho | sin color a estos niveles |
| Aire | C-800G | folleto oficial | cardioide, omni | válvula, 1 % a 131 dB |
| Fuego | Reference Cardioid | **medición independiente** publicada de una unidad (el manual de su fabricante no trae gráfica) | cardioide | válvula caliente y transformador chico: 1 % cerca de 120 dB, y cinco veces más en 50 Hz |

- **Grabado con** (tu micrófono, 13): Ninguno, TLM 103, C414 XLII, AT2020, AT2035, NT1-A, NT1, SM58, SM7B, MXL 990, C-1, C01 y Yeti. Seis usan la gráfica oficial (TLM 103, C414 XLII, AT2020, AT2035, SM58 y SM7B); los demás son aproximados. **Corrección** de 0 a 100 %: lo que a tu micrófono le sobra se baja completo y lo que le falta se sube hasta +8 dB como mucho.
- **Cantidad**: 100 % es la respuesta publicada, tal cual; hasta 200 % la exagera.
- **Distancia** (regla de marfil, 3 a 100 cm): el efecto de proximidad de una cápsula grande, despejado de las curvas oficiales de campo cercano (20 cm) y lejano. 20 cm es neutro; en omni no hay proximidad y en ocho hay el doble.
- **Ángulo** (gira el micrófono o la manecilla, 0 a 90 grados): lo que pierde cada micrófono de lado, según sus diagramas polares publicados. Sirve para domar eses.
- **Patrón**: solo los que tiene el micrófono de verdad.
- **Electrónica**: válvula o transistor (armónicos pares e impares) y transformador que se satura con los graves. A 100 % distorsiona lo que publica su fabricante para su nivel máximo, contando 0 dBFS como 120 dB SPL: es sutil, como en la realidad. De 100 a 200 % le sube la presión hasta +18 dB.
- **Corte de graves** (40, 80 o 120 Hz), **Salida** ±12 dB y **Nivelar**, que deja la voz igual de fuerte con cualquier micrófono (ponderado con el promedio de una voz cantada y la curva K).
- **Sin latencia**: se puede cantar a través del plugin. La curva se convierte en un filtro de fase mínima (4096 muestras a 48 kHz) y se aplica con las primeras 128 muestras en directo y el resto por particiones de FFT.
- **Ventana**: un gabinete de madera de ziricote con nichos forrados de galuchat, latón, marfil y esmalte. El micrófono elegido está en un plato giratorio, se ve la cápsula por la malla y se enciende por dentro con la voz. La hoja de papel dibuja tres curvas: tu micrófono, el elegido y lo que hace el plugin. Todos los micrófonos son diseños propios de AnalogHM, modelados en 3D para este plugin; no copian el cuerpo de ningún micrófono de marca.
- 12 presets, que no cambian tu micrófono.
- **Proyectos de la versión 1:** abren con el sonido de antes (curvas medidas de una referencia de software) para no cambiar una mezcla terminada. La hoja lo avisa y con un clic pasan al sonido nuevo.

Los nombres de los modelos son marcas de sus dueños y solo se usan como referencia; AnalogHM no está afiliado a ellos. Las curvas publicadas describen al micrófono típico: entre dos unidades reales del mismo modelo también hay diferencias de uno o dos decibeles. El plugin reproduce la respuesta, el patrón, la distancia y la distorsión; no puede agregar lo que tu micrófono no captó (el cuarto, el ruido o los detalles que se perdieron al grabar).

Qué se comprobó (`tests/TopCapsulaTest.cpp`):

| Prueba | Resultado |
|---|---|
| Latencia | 0 muestras, sin pre-eco |
| Curvas de los 9 micrófonos contra las gráficas publicadas | diferencia máxima 0.12 dB en los puntos comprobados |
| Lo que suena contra la curva diseñada (todos los micrófonos y patrones, con distancia, ángulo y corte; 44.1 a 192 kHz) | error máximo 0.08 dB (35 Hz a 18 kHz) |
| De TLM 103, C414 XLII, AT2020 o AT2035 a la curva publicada de cada micrófono | error máximo 0.02 dB (60 Hz a 15 kHz; calculado con las curvas publicadas, no con grabaciones) |
| Proximidad de lejos a 20 cm, contra la gráfica oficial | 50 Hz +6.6 dB (6.8), 100 Hz +4.5 (4.6), 200 Hz +2.4 (2.5) |
| Ángulo de 45 grados (Estudio) | -9.2 dB en 16 kHz y -1.7 dB en 1 kHz |
| Distorsión en su nivel máximo (publicada: 0.5 %) | Estudio 0.46, Cálido 0.52, Terciopelo 0.51 y Golpe 0.47 % |
| Cálido 20 dB más arriba (publicado: menos de 5 %), Gigante a 127 dB (1 %) y Aire a 131 dB (1 %) | 4.9 %, 1.01 % y 1.03 % |
| Todo plano (cantidad y electrónica sin efecto) | sale idéntico a la entrada |
| Nivelar, con 9 micrófonos, sus patrones y tres distancias | de -0.32 a +0.17 dB |
| Cambiar micrófono, ángulo, distancia, electrónica y encendido mientras suena | sin clics |
| Tamaño de bloque de 1 a 4096 | mismo sonido |
| Proyecto guardado con la versión 1 | a 0.05 dB de su fórmula original |
| Consumo | cerca de 2 % de un núcleo en estéreo a 48 kHz |
| Ventana | se redibuja completa en 3 a 5 ms |

## Top EQ-1A

Ecualizador pasivo a válvulas con el panel distribuido como el original de los años 50 (placa azul pizarra pintada, perillas de baquelita con falda y estrella, perillas de barra para CPS y KCS, selector de pico para ATTEN SEL, palanca **IN** que saca solo el EQ, lámpara piloto de joya y perilla **OFF/ON**). El texto de marca es propio ("TOP / PROGRAM EQUALIZER / EQ-1A").

**No es una copia de curvas: es una simulación del circuito.** La red pasiva completa (resistencias, condensadores, bobina con tomas y potenciómetros) se resuelve por análisis nodal con reglas trapezoidales a 8x, así que las secciones interactúan igual que en el aparato. La topología sigue el análisis publicado del circuito original (Barrera, Lizarraga-Seijas y Font, SMC 2024).

**Versión 2: ajustada a una referencia medida.** Se midieron 8 renders de un archivo de prueba (barrido + ruido rosa + tonos), uno con todo en 0 y los demás con una perilla movida cada vez. Con eso se ajustaron los valores de las piezas y la curva de cada perilla del mismo circuito (la resistencia serie del condensador de graves y una bobina con Q fijo en todas las tomas hacen que las posiciones no medidas se comporten igual que las medidas):

| Medida | Referencia | Top EQ-1A |
|---|---|---|
| Todo en 0 | +0.79 dB parejo, -0.25 dB en 20 Hz, plano hasta 22 kHz | igual (±0.02 dB) |
| Subir graves 5 (100 Hz) | curva medida | error máx 0.21 dB |
| Bajar graves 5 (100 Hz) | curva medida | error máx 0.60 dB |
| Graves +10 / -5 (60 Hz) | curva medida | error máx 0.26 dB |
| Agudos +5 (10 kHz, ancho 5) | curva medida | error máx 0.21 dB |
| Agudos +10 SHARP (10 kHz) | +20.5 dB | error máx 0.36 dB |
| Bajar agudos 5 (10 kHz) | curva medida | error máx 0.05 dB |
| Ajuste combinado del usuario | curva medida | error máx 0.24 dB (antes 1.3 dB) |
| Armónicos a -12 dBFS (DRIVE 0) | H2 -91.5, H3 -84.6 dB | H2 -91.5, H3 -84.6 dB |
| Armónicos con graves +8 dB | H2 -83.1, H3 -68.0 dB | H2 -83.1, H3 -68.0 dB |

- Máximos: LOW BOOST ~14 dB y LOW ATTEN ~15.4 dB en las 4 CPS, HIGH BOOST SHARP 20-23 dB (BROAD ~13), HIGH ATTEN ~13.6 dB. Truco 10/10 a 60 Hz: hueco de -4.8 dB en 582 Hz.
- **DRIVE en 0 = limpio como la referencia**: casi sin distorsión, la misma en graves y agudos (el 3º crece 2 dB por cada dB de nivel). **Subiendo el DRIVE hasta +12 dB** entra el color de válvula (12AX7 → 12AU7 en contrafase, 0.47% THD) y el transformador que satura por flujo en el grave (1.2% en 40 Hz). El volumen no cambia con el DRIVE.
- **OUTPUT** ±12 dB, en la barra superior junto a los presets. Con todo en 0 sale +0.79 dB, igual que la referencia.
- Las perillas se mueven sin clicks: el circuito guarda la carga real de cada condensador y bobina.
- 12 presets (voz, rap, bombo, 808, guitarra, overheads, master, lofi). Sobremuestreo 8x con filtros de -110 dB (sin aliasing al saturar).
- Medido con `tests/TopEqTest.cpp` (26 pruebas, todas OK). `TopEqTest --render entrada.f32 salida.f32 [ajustes]` pasa un archivo por el EQ para comparar.

## Top 73

Preamp + EQ clase A con transformadores (estilo 1073). **Panel vertical de módulo de consola**, dibujado con el renderizador 3D por píxel y medido sobre una foto frontal del módulo clásico: panel azul pizarra, perilla roja de dos alas con falda de acrílico transparente (MIC 20-80 / LINE -20 a +10, con sus marcas OFF), agudos en perilla gris moleteada, medios y graves con **aro blanco de frecuencia** y perilla gris de ganancia, filtro en perilla azul de dos alas, teclas blancas **EQL** y **PHASE**, tornillos y tornillo de mano. Logotipo propio ("HM"), sin marcas ajenas. Al lado, una bandeja del mismo estilo con el nombre, pantalla de presets, medidor de LEDs (I/P - O/P), **LEVEL**, **AUTO** y **POWER**. Ventana escalable (proporción fija).

**Motor 2 (rehecho desde cero), todo a 8x y en doble precisión:**

- **El EQ simula el circuito**, no son filtros "parecidos": análisis nodal modificado + integración trapezoidal en tiempo real, con los valores de componentes del esquema (resistencias, condensadores, inductores y la etapa inversora). Validado contra las curvas medidas de un clon que sigue el original (error ~1 dB) y contra la descripción técnica del original:
  - **Graves** (35/60/110/220 Hz, ±16): shelving tipo Baxandall con su rebote bajo la frecuencia elegida y la pequeña "muesca" por encima.
  - **Medios** (0.36/0.7/1.6/3.2/4.8/7.2 kHz, ±18): inductor + condensador en serie. **Q proporcional** (poca ganancia = campana ancha) y más estrecho en frecuencias altas, como el original.
  - **Agudos 12 kHz** (±16): shelf de pendiente muy suave; con +16 empieza a subir desde 1 kHz (+9 dB en 3 kHz) y con +6 queda igual a la medición por impulso de un 1073 real (+0.4 en 3 kHz, +2.9 en 10 kHz, +5.5 en 20 kHz). Muesca de ~1 dB en 330 Hz al reforzar fuerte.
  - **HPF** 50/80/160/300 Hz: red pasiva C-L-C de 3er orden (18 dB/oct) cargada con 5k1.
  - Las perillas leen dB reales (graves = ganancia en el estante, medios = ganancia en el centro, agudos = ganancia en 12 kHz).
- **Preamp clase A con realimentación**: cada etapa es un transistor (curva exponencial: corte suave abajo, saturación arriba) dentro de un lazo de realimentación. De MIC 55 a 80 entra la segunda etapa y hay menos realimentación: más 2º armónico y más armónicos altos, como mide un 1073 real. Calibrado: THD 0.05% a +20 dBu en 1 kHz y 0.066% en 50 Hz (spec ≤ 0.07%), 2º y 3º parecidos a ganancia baja, salida máxima +26.25 dBu, -85 dB a nivel normal. MIC 80: 0.69% con más 2º que 3º.
- **Transformador de salida con entrehierro (estilo LO1166)**: flujo magnético con histéresis tipo Rayleigh (da peso en graves también a nivel normal: 0.04% en 20 Hz a -18 dBFS), saturación cúbica y un término par por la corriente continua de la etapa clase A. 0.39% en 20 Hz a +20 dBu.
- **Respuesta**: ±0.5 dB de 20 Hz a 20 kHz y -3 dB en 40 kHz (spec), leve rebote en graves por el transformador. A ganancia alta se mantiene lo medido por impulso en un 1073 vintage: resonancia en ~13 Hz y agudos que se abren (+5.6 dB en 20 kHz en MIC 80).
- **Perilla roja**: MIC 20-80 y LINE -20 a +10, en pasos de 5 dB. **AUTO** compensa el volumen para que solo cambie el color. **LEVEL**, medidor de LEDs (I/P u O/P), **POWER**, teclas **PHASE** y **EQL**, 11 presets. Sin aliasing al saturar fuerte (-117 dB).

## Top 73 V2

El Top 73 ajustado a una **referencia de software que eligió el usuario**, medida con archivos de prueba (barridos, ruido rosa, escalones de nivel). Mismo panel que el Top 73 con el título "TOP 73 V2". **Es un plugin aparte**: el Top 73 original no cambia y los proyectos viejos suenan igual.

- **Perilla roja como en la referencia**: LINE -10 da +9.9 dB, LINE +10 da -10.2 dB y MIC 30 da +26.9 dB (error < 0.1 dB). Arranca en LINE 0 (ganancia unitaria).
- **Limpio hasta el recorte**: casi sin 2º armónico y un piso de impares constante (~-81 dBFS) como la referencia. Los transformadores agregan 3º en graves (100 Hz a 0 dBFS: -58.5 dB, ref -58.8).
- **Recorte asimétrico** cerca de +10 dBFS, igual que la referencia (MIC 30 con -12 dBFS: +11.5 dBFS, ref +11.4). Con antiderivada (ADAA) a 8x: sin aliasing (-117 dB).
- **EQ medido**: agudos ±12 dB con error < 0.1 dB, graves < 0.9 dB, medios < 1.1 dB, HPF 80/300 < 0.15 dB. Con EQL dentro y todo plano colorea igual que la referencia (+0.7 dB en 1 kHz, -3.3 dB en 20 kHz).
- **Respuesta**: LINE -1.4 dB en 20 Hz; MIC -1.6 dB en 20 Hz y un poco de brillo arriba.
- **AUTO** y **3D** quedan como extras, apagados por defecto. Presets reajustados para la nueva ganancia.
- Medido con `tests/Top73V2Test.cpp` (23 pruebas, todas OK). `Top73V2Test --renderp entrada.f32 salida.f32 [id=valor]` pasa un archivo por el plugin para comparar.

## Top VoxStrips (antes 6961P)

Canal de voz a válvulas con el panel copiado de las fotos del original: aluminio azul acero con cepillado de pelo fino, placas negras anodizadas también cepilladas, serigrafía gris clara de peso medio, perillas negras con barra central mate y dos conchas laterales satinadas, palancas cromadas tipo bat con tuerca, jack de níquel negro con aro cromado, tornillos allen en aro negro, VU ámbar con la escala medida en la foto (más plana que un círculo) y aguja con física de 2do orden a 60 Hz. El nombre grabado es propio ("TOP VOX / STRIPS"). **Mismo código de plugin que el 6961P**: los proyectos guardados abren igual (borra el `6961P.vst3` viejo para no ver los dos).

Cadena en el orden del hardware, **toda a 8x y en doble precisión**: **HPF → INPUT → compresor óptico ELOP 3:1 (antes del preamp) → preamp a válvula (40-60 dB) → EQ pasivo → de-esser LC / limitador 10:1 → etapa final a válvula (5751 + 6414) → XFMR → salida**.

- **Preamp**: GAIN 40/45/50/55/60, INPUT ±20 dB, filtro de graves 6 dB/oct en 80 o 120 Hz, fase 0°/180°.
- **Preamp calibrado con la especificación del VOXBOX** (0 dBFS = +22 dBu, o sea -18 dBFS = +4 dBu): THD del preamp 0.27% a +20 dBu (spec 0.3%), preamp + EQ 0.34% (spec 0.35%), salida máxima +29.5 dBu a 1.5% THD (spec ~+30), respuesta -0.5 dB en 10 Hz (spec ±1 dB). Como en el original, GAIN **no es un pad**: cambia la realimentación de la válvula. 40 = limpio (0.09%), 50 = normal, 60 = caliente y al frente (0.86%, más 2º armónico). Las curvas de válvula usan ADAA (antiderivada en tabla) a 8x: componentes fuera de armónicos a -138 dB saturando fuerte.
- **Compresor ELOP 3:1** con compresión "paramétrica" de cuatro constantes de tiempo: ataque (4, 8, 15, 30, 70 ms) más rápido cuanto más fuerte es el pico, release rápido del pico, "plataforma" que se carga con la compresión sostenida y se suelta con RELEASE (0.3, 0.5, 1, 2, 5 s), y memoria de la celda (frases largas vuelven más lento, golpes cortos rápido, frenado suave cerca de 0 dB). RELEASE también cambia el ataque, como en el original. Calibrado con la hoja de datos: con THRESHOLD al máximo y un seno de +4 dBu reduce 8 dB; reducción máxima 16 dB. LINK/SEPARATE para estéreo.
- **EQ pasivo**: LOW PEAK 0 a +10 dB (20 Hz-1 kHz), MID DIP 0 a -10 dB (200 Hz-7 kHz), HI PEAK 0 a +10 dB (1.5-20 kHz), 11 frecuencias cada uno, XFMR IN (transformador de salida). **La forma de las bandas está ajustada a 14 mediciones por impulso** (paquete "VOXBOX IRS" de PastToFutureReverbs; los archivos no se incluyen): LOW Q 0.6, MID Q 1.1, HI Q 0.8. Ahora se calcula desde el prototipo analógico a 8x (sin compresión de frecuencias cerca de 20 kHz). 13 presets llevan el nombre y el ajuste de cada medición.
- **De-esser LC / limitador** (después del EQ, antes de la etapa final): 3K, 6K, 9K o 12K con una red LC pasiva en serie con la fotorresistencia (con poca reducción la muesca es ancha y suave, con mucha es profunda y estrecha), 10:1, ataque 2 ms, release 0.5 s, hasta 32 dB. LIMIT 10:1 calibrado: 5 dB de reducción con +4 dBu y THRESHOLD al máximo.
- **VU** con 5 lecturas: G-R, LINE IN, PRE OUT, EQ OUT y D-S. POWER, lámpara READY y OUTPUT. El interruptor de 48V y el jack son solo decorativos.
