#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
namespace dt {
constexpr float kPi = 3.14159265358979f;
inline float dbToGain(float db) { return std::pow(10.0f, db * 0.05f); }
inline float gainToDb(float g)  { return 20.0f * std::log10(std::max(g, 1.0e-6f)); }
inline float msCoef(float ms, float sr) { return std::exp(-1.0f / (0.001f * ms * sr)); }

// Filtro de estado variable TPT: estable aunque se mueva la frecuencia.
struct SVF {
    float g = 0, k = 1.4142f, a1 = 1, a2 = 0, a3 = 0, s1 = 0, s2 = 0, lp = 0, bp = 0, hp = 0;
    void set(float hz, float sr, float q = 0.7071f) {
        g = std::tan(kPi * std::min(std::max(hz, 10.0f), sr * 0.45f) / sr);
        k = 1.0f / q; a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick(float x) {
        const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
        lp = v2; bp = v1 * k; hp = x - k * v1 - v2;   // bp normalizado: ganancia 1 en el centro
    }
    void reset() { s1 = s2 = lp = bp = hp = 0; }
};

// Suavizado de parámetros (evita clicks).
struct Smooth {
    float v = 0, c = 0;
    void prepare(float sr, float ms = 30.0f) { c = msCoef(ms, sr); }
    float next(float t) { return v = t + c * (v - t); }
};

// Línea de retardo con lectura fraccional.
struct Line {
    std::vector<float> b; int w = 0;
    void prepare(int n) { b.assign((size_t) n + 4, 0.0f); w = 0; }
    float read(float d) const {
        const int n = (int) b.size();
        float p = (float) w - std::min(std::max(d, 1.0f), (float) n - 3);
        if (p < 0) p += (float) n;
        const int i = (int) p; const float f = p - (float) i;
        return b[(size_t)(i % n)] + f * (b[(size_t)((i + 1) % n)] - b[(size_t)(i % n)]);
    }
    void push(float x) { b[(size_t) w] = x; if (++w >= (int) b.size()) w = 0; }
};
}
