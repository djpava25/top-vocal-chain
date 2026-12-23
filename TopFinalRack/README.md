# Top Final Rack 2 (AnalogHM)

Rack modular de masterización. Ocho espacios donde se elige el aparato, y una salida fija que pone el volumen final.
VST3 para Windows, VST3 y AU para macOS.

## Los aparatos

| Aparato | Qué es | Para qué sirve |
| --- | --- | --- |
| MS-1 | Matriz M/S con osciloscopio | Graves en mono, ancho, brillo solo en los lados |
| PEQ-2 | EQ pasiva de válvulas | Bajo gordo y limpio, aire suave |
| LCR-3 | EQ pasiva de bobinas en paralelo | Subidas grandes que no suenan a ecualizador |
| SEQ-4 | Paramétrico de cuatro bandas, clase A | Corregir: barro, pitos, presencia |
| BAX-2 | Repisas muy anchas | El toque final de aire y cuerpo |
| BC-2 | Compresor de bus VCA | Pegar la mezcla |
| VMU-2 | Compresor de válvulas de ganancia variable | Compresión suave que crece con la música |
| OPT-2 | Compresor óptico | Nivelar sin que se note |
| DBR-2 | Compresor de puente de diodos | Garra para batería y mezclas densas |
| MB-3 | Compresor de tres bandas | Controlar el 808 sin tocar la voz |
| TM-30 | Cinta de master | Redondear picos y juntar |
| TUB-3 | Armónicos a válvulas | Calor, filo y graves que se oyen en el celular |
| FIN-1 | Salida: recortador, limitador true peak, dither y medidores | Volumen final |

Cada espacio tiene encendido, solo, candado (se queda aunque cambies de preset) y quitar. El orden se cambia arrastrando
el nombre. Hay A/B, igualar volumen, presets de fábrica y presets propios (`%APPDATA%/AnalogHM/Top Final Rack/Presets`).

## Cómo suena

* Los aparatos trabajan en voltios, no en números digitales. **0 VU** dice a cuántos dBFS equivale el cero de las agujas:
  "Ajustar a mi mezcla" lo elige solo, midiendo lo que suena.
* Los presets de fábrica se acomodan solos: si la mezcla ya sonó, al cargarlos se mueven el calibre y EMPUJE para que salgan
  igual con una mezcla floja que con una caliente (probado con 16 dB de diferencia).
* Las redes pasivas (PEQ-2, LCR-3) se resuelven como circuito: bobinas, condensadores y resistencias que se cargan entre
  sí. Por eso realzar y atenuar a la vez no se cancela, y dos bandas juntas no se suman como en un ecualizador digital.
* Válvulas por sus curvas, transformadores con flujo y fricción, cinta con histéresis, puente de diodos resuelto muestra
  a muestra, célula óptica con sus dos tiempos de soltado.
* Sobremuestreo 4x (2x a 88.2/96 kHz). Latencia fija: 400 muestras a 48 kHz (8 ms).

## Código

* `Source/motor`: aparatos, salida y rack. No depende de la ventana.
* `Source/interfaz`: los frentes. Son fotos hechas en un taller 3D propio; las perillas son fotos de la misma perilla
  girada en 101 posiciones, y las agujas, el ojo, la cinta y el osciloscopio se mueven con la señal.
* `Resources/arte`: las fotos y las letras (Barlow Condensed, Oswald y Share Tech Mono, licencia OFL).
* `tests/TopFinalRackTest.cpp`: mide cada aparato contra los números de su tipo de circuito, prueba el rack como lo usa
  un DAW y maneja la ventana con un ratón simulado.

Los proyectos hechos con la versión 1 abren con los mismos aparatos en el mismo orden.
