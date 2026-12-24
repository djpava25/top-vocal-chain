// Prueba de "quitar del mixer": hace lo mismo que FL Studio cuando quitas un plugin de una ranura.
// Carga el .vst3, procesa audio, abre y cierra la ventana dos veces, borra el plugin
// (al borrar la ultima copia el host descarga la DLL) y avisa si algo se queda pegado.
// Uso: PruebaDescarga "ruta/al/plugin.vst3"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace
{
std::atomic<int> etapa { 0 };
const char* nombres[] = { "inicio", "cargar plugin", "procesar audio", "abrir ventana", "cerrar ventana",
                          "abrir ventana (2a vez)", "cerrar ventana (2a vez)", "borrar plugin (descarga de la DLL)",
                          "cerrar el host", "fin" };

void bombear (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

double ahora() { return juce::Time::getMillisecondCounterHiRes(); }

void marcar (int e)
{
    static double t0 = ahora();
    std::printf ("  [%7.0f ms] %s\n", ahora() - t0, nombres[e]);
    std::fflush (stdout);
    etapa.store (e);
}
}

int main (int argc, char* argv[])
{
    if (argc < 2) { std::printf ("Uso: PruebaDescarga plugin.vst3\n"); return 2; }

    std::atomic<bool> listo { false };
    std::thread vigilante ([&]
    {
        for (int i = 0; i < 1800 && ! listo.load(); ++i)
            std::this_thread::sleep_for (std::chrono::milliseconds (100));
        if (! listo.load())
        {
            std::printf ("CONGELADO: se quedo pegado en \"%s\" (180 s)\n", nombres[etapa.load()]);
            std::fflush (stdout);
            std::_Exit (3);
        }
    });

    int resultado = 0;
    {
        juce::ScopedJuceInitialiser_GUI gui;
        marcar (1);
        juce::VST3PluginFormat formato;
        juce::OwnedArray<juce::PluginDescription> tipos;
        formato.findAllTypesForFile (tipos, juce::String::fromUTF8 (argv[1]));

        if (tipos.isEmpty())
        {
            std::printf ("ERROR: no se pudo leer el plugin\n");
            resultado = 1;
        }
        else
        {
            juce::String error;
            const double tCarga = ahora();
            auto plugin = formato.createInstanceFromDescription (*tipos[0], 48000.0, 512, error);

            if (plugin == nullptr)
            {
                std::printf ("ERROR: %s\n", error.toRawUTF8());
                resultado = 1;
            }
            else
            {
                marcar (2);
                std::printf ("  cargar: %.0f ms\n", ahora() - tCarga);
                plugin->enableAllBuses();
                plugin->prepareToPlay (48000.0, 512);
                const int chs = juce::jmax (2, plugin->getTotalNumInputChannels(), plugin->getTotalNumOutputChannels());
                juce::AudioBuffer<float> buf (chs, 512);
                juce::MidiBuffer midi;
                juce::Random rnd (7);
                auto llenar = [&] (float nivel)
                {
                    for (int c = 0; c < chs; ++c)
                        for (int i = 0; i < 512; ++i)
                            buf.setSample (c, i, (rnd.nextFloat() * 2.0f - 1.0f) * nivel);
                };
                // consumo: 940 bloques de 512 a 48 kHz = 10 s de audio
                double peor = 0.0, total = 0.0;
                for (int b = 0; b < 940; ++b)
                {
                    llenar (b < 470 ? 0.3f : 0.0f);   // primero ruido, luego silencio (para ver numeros "denormales")
                    const double t = ahora();
                    plugin->processBlock (buf, midi);
                    const double d = ahora() - t;
                    total += d; peor = juce::jmax (peor, d);
                }
                const double bloqueMs = 512.0 / 48.0;
                std::printf ("  CONSUMO: %.1f%% de un nucleo de media, bloque mas lento %.2f ms (limite %.2f ms)\n",
                             100.0 * total / (940.0 * bloqueMs), peor, bloqueMs);

                // abrir proyecto: guardar el estado y cargarlo en una copia nueva
                juce::MemoryBlock estado;
                plugin->getStateInformation (estado);
                {
                    const double t = ahora();
                    auto copia = formato.createInstanceFromDescription (*tipos[0], 48000.0, 512, error);
                    if (copia != nullptr)
                    {
                        copia->enableAllBuses();
                        copia->setStateInformation (estado.getData(), (int) estado.getSize());
                        copia->prepareToPlay (48000.0, 512);
                        for (int b = 0; b < 20; ++b) { llenar (0.3f); copia->processBlock (buf, midi); }
                        std::printf ("  ABRIR PROYECTO (crear + cargar estado de %d bytes): %.0f ms\n", (int) estado.getSize(), ahora() - t);
                        copia->releaseResources();
                    }
                }
                bombear (200);
                llenar (0.3f);

                for (int vuelta = 0; vuelta < 2; ++vuelta)
                {
                    marcar (vuelta == 0 ? 3 : 5);
                    const double tVentana = ahora();
                    if (auto* editor = plugin->createEditorIfNeeded())
                    {
                        auto ventana = std::make_unique<juce::DocumentWindow> ("Prueba", juce::Colours::black, juce::DocumentWindow::allButtons);
                        ventana->setUsingNativeTitleBar (true);
                        ventana->setContentNonOwned (editor, true);
                        ventana->setTopLeftPosition (40, 40);
                        ventana->setVisible (true);
                        bombear (1);
                        std::printf ("  abrir ventana: %.0f ms\n", ahora() - tVentana);
                        // procesar audio mientras la ventana esta abierta (los medidores se mueven)
                        for (int b = 0; b < 40; ++b)
                        {
                            plugin->processBlock (buf, midi);
                            bombear (60);
                        }
                        marcar (vuelta == 0 ? 4 : 6);
                        ventana->clearContentComponent();
                        ventana = nullptr;
                        delete editor;
                        bombear (400);
                    }
                }

                marcar (7);
                plugin->releaseResources();
                plugin = nullptr;
                bombear (400);
            }
        }
        marcar (8);
    }
    marcar (9);
    listo.store (true);
    vigilante.join();
    std::printf (resultado == 0 ? "OK: se quito sin congelarse\n" : "FALLO\n");
    return resultado;
}
