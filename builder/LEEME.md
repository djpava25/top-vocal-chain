# AnalogHM Plugin Builder

Claude dirige y Nemotron 3 Ultra (la IA gratis de NVIDIA) escribe el código.

1. **Claude** escribe el plan de un plugin en una rama `nemotron/<Plugin>` (archivo `builder/planes/<Plugin>/plan.md`), dividido en pasos pequeños.
2. **Tú** corres este programa en tu PC. Le pasa cada paso a Nemotron con tu clave, guarda los archivos que escribe y los sube a GitHub.
3. **GitHub** compila el plugin solo (workflow "Nemotron (Plugin Builder)") cuando ya están todos los archivos.
4. **Nemotron se corrige solo:** el programa espera la compilación. Si falla, le pasa a Nemotron los errores del compilador y de las pruebas, y Nemotron arregla su código (hasta 3 intentos). Cuando un arreglo funciona, anota la lección para no repetir ese error.
5. **Claude** revisa el resultado solo si Nemotron no pudo arreglarlo, o cuando tú quieras.

## Instalar (una sola vez)

1. Instala Python y Git. En PowerShell:
   ```
   winget install --id Python.Python.3.12 -e
   winget install --id Git.Git -e
   ```
2. Baja tu repositorio, por ejemplo en Documentos:
   ```
   cd $HOME\Documents
   git clone https://github.com/djpava25/top-vocal-chain
   ```
3. Saca tu clave gratis en build.nvidia.com: entra con tu cuenta, abre el modelo Nemotron 3 Ultra y pulsa "Get API Key". La clave empieza con `nvapi-`.

## Usar

Doble clic en `builder\Ejecutar Builder.cmd`.

- La primera vez te pide la clave. Se guarda cifrada con tu usuario de Windows en `%APPDATA%\AnalogHM\PluginBuilder`, nunca en el repositorio. No la pegues en ningún chat.
- Eliges el plan y el programa hace los pasos pendientes. Cada paso tarda unos minutos.
- La primera vez que sube a GitHub, Git abre el navegador para que entres a tu cuenta.
- Al terminar te da el enlace de la compilación. Avísale a Claude para que lo revise.

Opciones (desde una terminal en la carpeta del repositorio):

| Comando | Qué hace |
|---|---|
| `py builder\analoghm_builder.py --plan TopTrim` | Corre los pasos pendientes de ese plan |
| `py builder\analoghm_builder.py --plan TopTrim --repetir 2` | Vuelve a hacer el paso 2 |
| `py builder\analoghm_builder.py --clave` | Cambia tu clave o pasa a OpenRouter |
| `py builder\analoghm_builder.py --sin-subir` | Hace todo pero no sube a GitHub |
| `py builder\analoghm_builder.py --plan TopTrim --arreglar` | Espera la última compilación de ese plan y, si falla, Nemotron se corrige solo |
| `py builder\analoghm_builder.py --intentos 5` | Cuántas veces Nemotron intenta corregirse solo (de 0 a 5; 0 = nunca). Normal: 3 |
| `py builder\analoghm_builder.py --vigilar` | Se queda esperando: cada vez que Claude sube un plan o una correccion, se la pasa a Nemotron y sube el codigo solo (Ctrl+C para salir) |

## Modo vigilar

Abre `builder\Vigilar Builder.cmd` (doble clic) y deja la ventana abierta con la PC encendida. Revisa GitHub cada minuto. Asi Claude dirige a Nemotron sin que tengas que correr comandos. Tu clave sigue solo en tu PC.

## Se corrige solo (versión 1.3)

Después de subir los pasos, el programa se queda esperando la compilación de GitHub (revisa cada minuto; suele tardar de 10 a 20 minutos). No hace falta tu clave de GitHub: lee el resultado desde la parte pública de GitHub.

- **Si compila y pasan las pruebas:** te avisa y termina.
- **Si falla:** el flujo de GitHub junta los errores del compilador (Windows y macOS) y las pruebas que dicen FALLO en el trabajo **"Errores para Nemotron"**. El programa se los pasa a Nemotron con el código actual, y Nemotron cambia solo lo necesario. Lo sube y vuelve a esperar. Hasta 3 intentos.
- **Si Claude sube algo a la rama mientras tanto,** el programa se detiene para hacer primero lo de Claude.
- Cada intento queda en `builder/planes/<Plugin>/respuestas/arreglo-N-....md`.

## Cuaderno de lecciones

Cuando un arreglo automático funciona, Nemotron escribe de 1 a 3 lecciones cortas y concretas (qué función de JUCE o de C++ usó mal y cómo se hace bien). Se guardan en dos lugares:

- `builder/lecciones.md` en la rama del plugin, para que Claude las vea y pase las buenas a `builder/reglas.md`.
- En tu PC (`%APPDATA%\AnalogHM\PluginBuilder\lecciones.md`), así sirven en todos los plugins siguientes aunque estén en otra rama.

El Builder le manda a Nemotron las reglas, el método **y sus lecciones** en cada paso y en cada arreglo, y el Chat también las usa. Esto no cambia el modelo de NVIDIA (eso no se puede): es como un cuaderno que Nemotron relee antes de trabajar.

## Formato del plan (lo escribe Claude)

```
# Plan: Top Trim
objetivo: TopTrim
producto: Top Trim

Descripción general que Nemotron lee en todos los pasos.

## Paso 1: Procesador de audio
archivos: TopTrim/Source/TopTrimProcessor.h, TopTrim/Source/TopTrimProcessor.cpp
leer: (opcional) archivos que Nemotron debe leer como referencia

Instrucciones del paso.
```

- Nemotron solo puede escribir los archivos de la línea `archivos:` de cada paso. Si escribe otros, el programa los ignora.
- Cada respuesta completa de Nemotron queda en `builder/planes/<Plugin>/respuestas/` para que Claude la revise.
- Los pasos hechos quedan en `builder/planes/<Plugin>/progreso.txt`.
- `<Plugin>/nemotron-plugin.cmake` (lo escribe Claude) agrega el plugin a la compilación.
- Las reglas que Nemotron sigue siempre están en `builder/reglas.md`.
- `builder/reglas.md` también tiene los errores que Nemotron ya cometió, para que no los repita. Claude los actualiza después de cada plugin.
- `builder/ejemplos/` tiene código ya revisado que Claude pone en la línea `leer:` de los planes nuevos como referencia.
- `builder/metodo.md` es el método de trabajo de Claude (de la idea a la compilación y las pruebas). El Builder se lo manda a Nemotron en cada paso, junto con las reglas.
- Pruebas de audio: el último paso de cada plan pide `tests/<Plugin>Test.cpp` (como `builder/ejemplos/TopMesa/TopMesaTest.cpp`). Si el `nemotron-plugin.cmake` define el objetivo `<Plugin>Test` con `TVC_BUILD_TESTS`, GitHub las corre y muestra el resultado en el resumen de la compilación.

Bloque que Claude agrega al final de `<Plugin>/nemotron-plugin.cmake` para las pruebas:

```
if(TVC_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/<Plugin>Test.cpp")
    juce_add_console_app(<Plugin>Test PRODUCT_NAME "<Plugin>Test")
    target_sources(<Plugin>Test PRIVATE tests/<Plugin>Test.cpp <Plugin>/Source/<Plugin>Processor.cpp <Plugin>/Source/<Plugin>Editor.cpp)
    target_include_directories(<Plugin>Test PRIVATE <Plugin>/Source)
    target_compile_definitions(<Plugin>Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="<Producto>")
    target_link_libraries(<Plugin>Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
```

## Privacidad

Lo que el programa manda a Nemotron (el plan y el código) lo recibe NVIDIA, que puede guardarlo para mejorar sus productos. No pongas contraseñas ni datos privados en los planes.

## Chat con Nemotron

Para conversar con Nemotron en una página con el estilo de la app de Claude en el teléfono (fondo negro, burbujas). Nemotron tiene como contexto las reglas, el método, el ejemplo de Top Mesa y sus lecciones aprendidas del Builder, así que sabe cómo trabaja AnalogHM.

- **Solo en la PC:** doble clic en `builder\Chat Nemotron.cmd`. Se abre el navegador en `http://127.0.0.1:8765`.
- **En la PC y el teléfono:** doble clic en `builder\Chat Nemotron (PC y telefono).cmd`. La ventana muestra una dirección (por ejemplo `http://192.168.1.20:8765`) y un código de 6 letras. En el teléfono, conectado al **mismo wifi de la casa**, abre esa dirección en Safari o Chrome y escribe el código (solo la primera vez). Para tenerlo como app: Compartir → "Agregar a pantalla de inicio".
- La primera vez Windows pregunta por el Firewall: marca **solo "Redes privadas"**, nunca "Redes públicas".
- Deja la ventana abierta mientras usas el chat; al cerrarla, el chat se apaga.

Seguridad: usa la clave que ya guardó el Builder, pero la clave nunca sale de la PC (ni a la página ni al teléfono). El chat solo responde a equipos de la red de la casa con el código, y no abre nada hacia internet: fuera de tu casa no funciona. La conversación se guarda solo en el navegador de cada equipo; el botón "Nuevo" la borra.
