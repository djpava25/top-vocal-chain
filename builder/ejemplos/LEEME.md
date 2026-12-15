# Ejemplos de referencia para Nemotron

Codigo de plugins de AnalogHM escrito por Nemotron, revisado y corregido con Claude, que compila en Windows y macOS.
Claude los pone en la linea `leer:` de los planes nuevos para que Nemotron siga la forma correcta.
Estos archivos no se compilan desde aqui (no hay nemotron-plugin.cmake).

- `TopMesa/`: EQ de 3 bandas con paso alto, coeficientes IIR sin reservar memoria, suavizado por tramos, sobremuestreo 2x con saturacion, perillas con LookAndFeel propio, medidores. `TopMesaTest.cpp`: 20 pruebas de audio que pasan (modelo para los pasos de pruebas). Rama original: `nemotron/TopMesa`.
