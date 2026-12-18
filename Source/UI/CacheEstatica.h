#pragma once
#include <juce_graphics/juce_graphics.h>
#include <atomic>
#include <functional>
#include <vector>

// Arreglo del congelado al quitar el plugin del mixer de FL Studio.
//
// Varias interfaces guardan sus imagenes ya dibujadas en variables "static" para no tener que
// dibujarlas de nuevo. En Windows (JUCE 8) esas imagenes son de Direct2D y quedaban vivas hasta
// que el DAW descargaba la DLL del plugin: se liberaban dentro de la descarga, donde Direct2D /
// Direct3D se pueden quedar esperando para siempre y el DAW se congela.
//
// Con esto cada cache "static" se registra y se vacia cuando se cierra la ultima ventana del
// plugin, en el hilo de la interfaz, mucho antes de que el DAW descargue la DLL.
// La imagen es exactamente la misma: solo se vuelve a dibujar la proxima vez que abres la ventana.
namespace ahm
{
class CacheEstatica
{
public:
    // registra una cache static; devuelve true para poder usarlo al iniciar otra variable static
    static bool registrar (std::function<void()> vaciarCache)
    {
        const juce::SpinLock::ScopedLockType sl (lock());
        lista().push_back (std::move (vaciarCache));
        return true;
    }
    static bool registrar (juce::Image& img) { return registrar ([&img] { img = {}; }); }

    // vacia todas las caches registradas
    static void vaciar()
    {
        std::vector<std::function<void()>> copia;
        {
            const juce::SpinLock::ScopedLockType sl (lock());
            copia = lista();
        }
        for (auto& f : copia)
            f();
    }

    // Poner UNA como miembro de cada editor (ventana) y de cada procesador del plugin.
    // Cuenta los plugins y ventanas vivos: las imagenes se guardan mientras quede alguno
    // (volver a abrir la ventana es rapido) y se vacian al borrar el ultimo, antes de que
    // el DAW descargue el plugin.
    struct Ventana
    {
        Ventana() { ++abiertas(); }
        ~Ventana()
        {
            if (--abiertas() == 0)
                vaciar();
        }
        JUCE_DECLARE_NON_COPYABLE (Ventana)
    };
    using Uso = Ventana;

private:
    static std::vector<std::function<void()>>& lista() { static std::vector<std::function<void()>> l; return l; }
    static juce::SpinLock& lock() { static juce::SpinLock l; return l; }
    static std::atomic<int>& abiertas() { static std::atomic<int> n { 0 }; return n; }
};
} // namespace ahm

// Marca una cache static para que se vacie al cerrar la ultima ventana:
//   static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
#define AHM_VACIAR_AL_CERRAR(cache) \
    static const bool JUCE_JOIN_MACRO (ahmCacheRegistrada_, __LINE__) = ahm::CacheEstatica::registrar (cache); \
    juce::ignoreUnused (JUCE_JOIN_MACRO (ahmCacheRegistrada_, __LINE__))
