#pragma once

// TOP CONSTELLATION: el enlace entre copias (AnalogHM / Dj Pava Hm Music).
//
// Cada copia del plugin que se abre en el proyecto es una "estrella". Todas las copias cargadas en el mismo
// programa (el mismo proceso del DAW) comparten este registro en memoria: cada estrella publica aqui, ~94 veces
// por segundo, cuanto suena en cada una de las 40 bandas, su rol, su prioridad y su constelacion (grupo).
// Las demas lo leen sin bloquearse (todo son variables atomicas), asi que ninguna pista espera a otra.
//
// Limite conocido: si el DAW abre una copia "en puente" (bridged / proceso aparte), esa copia vive en otra
// memoria y solo ve a las copias que esten en su mismo proceso.
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cstring>

namespace cst
{
constexpr int numBands = 40;
constexpr int maxStars = 32;
constexpr int numGroups = 8;
constexpr juce::uint32 staleMs = 700;     // una estrella que no publica en este tiempo se considera apagada

struct Star
{
    std::atomic<int> used { 0 };
    std::atomic<juce::uint32> serial { 0 };       // cambia cada vez que el puesto se ocupa de nuevo
    std::atomic<juce::uint32> lastMs { 0 };
    std::atomic<int> group { 0 }, role { 0 }, priority { 5 };
    std::atomic<int> hostColour { 0 };            // ARGB que manda el DAW (0 = ninguno)
    std::atomic<float> levelDb { -100.0f }, cutAvg { 0.0f }, harmDb { -100.0f };
    std::array<std::atomic<float>, numBands> bandDb;      // nivel de ENTRADA (antes de ceder) por banda
    std::array<std::atomic<float>, numBands> cutDb;       // lo que esta estrella se quita por banda
    std::array<std::atomic<float>, maxStars> yieldTo;     // dB medios que cede por culpa de cada otra estrella
    std::array<std::atomic<float>, maxStars> yieldHz;     // frecuencia del choque mas fuerte con cada otra
    juce::SpinLock nameLock;
    char name[64] {};

    Star() { clearData(); }
    void clearData()
    {
        for (auto& b : bandDb) b.store (-100.0f, std::memory_order_relaxed);
        for (auto& c : cutDb) c.store (0.0f, std::memory_order_relaxed);
        for (auto& y : yieldTo) y.store (0.0f, std::memory_order_relaxed);
        for (auto& y : yieldHz) y.store (0.0f, std::memory_order_relaxed);
        levelDb = -100.0f; cutAvg = 0.0f; harmDb = -100.0f; hostColour = 0;
    }
    void setName (const juce::String& s)
    {
        const juce::SpinLock::ScopedLockType l (nameLock);
        std::memset (name, 0, sizeof (name));
        s.copyToUTF8 (name, sizeof (name) - 1);
    }
    juce::String getName() const
    {
        const juce::SpinLock::ScopedLockType l (nameLock);
        return juce::String::fromUTF8 (name);
    }
    bool alive (juce::uint32 now) const
    {
        return used.load (std::memory_order_acquire) != 0 && (now - lastMs.load (std::memory_order_relaxed)) < staleMs;
    }
};

class Link
{
public:
    static Link& get() { static Link l; return l; }

    // Ocupa un puesto libre. Devuelve -1 si ya hay maxStars copias (esa copia funcionara sola).
    int join()
    {
        for (int i = 0; i < maxStars; ++i)
        {
            int expected = 0;
            if (stars[(size_t) i].used.compare_exchange_strong (expected, 2))      // 2 = preparandose
            {
                auto& s = stars[(size_t) i];
                s.clearData();
                s.setName ({});
                s.serial.fetch_add (1);
                s.lastMs.store (juce::Time::getMillisecondCounter());
                // nadie debe heredar lo que otra estrella cedia por culpa de este puesto
                for (int j = 0; j < maxStars; ++j) stars[(size_t) j].yieldTo[(size_t) i].store (0.0f, std::memory_order_relaxed);
                s.used.store (1, std::memory_order_release);
                return i;
            }
        }
        return -1;
    }
    void leave (int i)
    {
        if (! juce::isPositiveAndBelow (i, maxStars)) return;
        auto& s = stars[(size_t) i];
        s.clearData();
        s.used.store (0, std::memory_order_release);
    }
    Star& star (int i) { return stars[(size_t) i]; }
    const Star& star (int i) const { return stars[(size_t) i]; }

    // Cuantas estrellas vivas hay en un grupo (incluida la que pregunta)
    int countAlive (int group) const
    {
        const auto now = juce::Time::getMillisecondCounter();
        int n = 0;
        for (auto& s : stars) if (s.alive (now) && s.group.load() == group) ++n;
        return n;
    }

private:
    Link() = default;
    std::array<Star, maxStars> stars;
};
} // namespace cst
