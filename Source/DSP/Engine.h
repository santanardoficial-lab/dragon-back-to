#pragma once
#include "Filters.h"
#include "Reverb.h"
namespace dt {
struct Settings {
    bool power = true, front = false, back = false, ambOn = true, monoSafe = true;
    bool posOn = true, widthOn = true, airOn = true, bodyOn = true, stereoOn = true;
    int distance = 1;                               // 0 cerca, 1 medio, 2 lejos
    float position = 0.5f, depth = 0.5f, pan = 0, width = 1, air = 0.5f, body = 0.5f, sat = 0;
    float presence = 0.5f, separation = 0, level = 0.25f, outGain = 0, abGain = 1;
    ReverbSettings verb { 0.3f, 0.8f, 0.45f, 20, 0.8f, 0.35f, 200, 9000, 1, 0.6f };
};

// Posición efectiva: 0 = frente, 1 = fondo.
inline float effectivePosition(const Settings& s) {
    float p = s.position;
    if (s.front != s.back) p = s.front ? std::min(p, 0.1f) : std::max(p, 0.85f);
    p += s.distance == 0 ? -0.2f : s.distance == 2 ? 0.2f : 0.0f;
    return std::min(1.0f, std::max(0.0f, p));
}

struct Engine {
    float sr = 48000, midE = 0, sideE = 0; int n = 0;
    struct Ch { SVF pres, air, dist, far, body; Line delay; } ch[2];
    SVF sideLow; Reverb verb;
    Smooth pos, dep, pan, wid, air, body, sat, pr, sep, wet, out, power, safety;
    void prepare(double rate) {
        sr = (float) rate; n = 0; midE = sideE = 0;
        for (auto& c : ch) {
            c.pres = c.air = c.dist = c.far = c.body = SVF();
            c.pres.set(3500, sr, 0.8f); c.air.set(9000, sr); c.dist.set(9000, sr); c.far.set(4500, sr); c.body.set(250, sr, 0.8f);
            c.delay.prepare((int)(0.02f * sr));
        }
        sideLow = SVF(); sideLow.set(220, sr); verb.prepare(sr);
        for (auto* m : { &dep, &pan, &sep, &wet, &out, &sat }) { m->prepare(sr); m->v = 0; }
        for (auto* m : { &pos, &air, &body, &pr }) { m->prepare(sr, 120); m->v = 0.5f; }
        wid.prepare(sr); power.prepare(sr); safety.prepare(sr, 80); wid.v = power.v = safety.v = out.v = 1;
    }
    // Cadena: posición/distancia > filtros > profundidad > ambiente > width > air > body > paneo > salida.
    // El paneo va al final para que Width no lo deshaga.
    void process(float& l, float& r, const Settings& s) {
        const float inL = l, inR = r;
        const float d = dep.next(s.depth);
        const float p = pos.next(s.posOn ? effectivePosition(s) : 0.5f);
        const float front = std::max(0.0f, 1 - 2 * p) * d, back = std::max(0.0f, 2 * p - 1) * d;
        const float prs = pr.next(s.stereoOn ? s.presence : 0.5f);
        const float presG = dbToGain((prs - 0.5f) * 12 + 3 * front - 5 * back) - 1;
        const float distG = dbToGain(2 * front - 2 * back) - 1;
        const float farG = dbToGain(-11 * back) - 1;
        const float airG = dbToGain((air.next(s.airOn ? s.air : 0.5f) - 0.5f) * 12) - 1;
        const float bodyG = dbToGain((body.next(s.bodyOn ? s.body : 0.5f) - 0.5f) * 10) - 1;
        const float st = sat.next(s.bodyOn ? s.sat : 0.0f);
        const float direct = dbToGain(1.0f * front - 4.0f * back);
        const float dly = back * 0.008f * sr;
        float v[2] = { l, r };
        for (int i = 0; i < 2; ++i) {
            Ch& c = ch[i]; float x = v[i];
            c.pres.tick(x); c.dist.tick(x);
            x += presG * c.pres.bp + distG * c.dist.hp;
            c.far.tick(x); x += farG * c.far.hp;
            c.delay.push(x);
            v[i] = c.delay.read(1.0f + dly) * direct;
        }
        // Ambiente: más lejos = más reverberación y menos pre-delay respecto al directo.
        ReverbSettings vs = s.verb;
        vs.preMs *= 1.0f - 0.7f * back;
        vs.hiCut *= 1.0f - 0.45f * back;
        float wl, wr;
        verb.process(v[0], v[1], wl, wr, vs);
        const float g = wet.next(s.ambOn ? s.level * std::min(1.0f, d * 2) * (0.1f + 0.9f * p * p) : 0.0f);
        v[0] += g * wl; v[1] += g * wr;
        // Width Mid/Side con protección mono (los graves no se ensanchan).
        const float mid = 0.5f * (v[0] + v[1]); float side = 0.5f * (v[0] - v[1]);
        const float w = wid.next(s.widthOn ? s.width : 1.0f), se = sep.next(s.stereoOn ? s.separation : 0.0f);
        sideLow.tick(side);
        const float hiGain = w * (1 + 0.6f * se) * (1 - 0.35f * back) * (1 - 0.1f * front);
        const float loGain = std::min(w, 1.0f) * (1 - se);
        float limit = 1.0f;
        const float k = msCoef(50, sr);
        midE = k * midE + (1 - k) * mid * mid; sideE = k * sideE + (1 - k) * side * side;
        if (s.monoSafe && hiGain > 1 && sideE > 1.0e-9f)
            limit = std::min(1.0f, std::max(1.0f, std::sqrt(midE / sideE)) / hiGain);
        side = sideLow.lp * loGain + (side - sideLow.lp) * hiGain * safety.next(limit);
        float o[2] = { mid + side, mid - side };
        // Air y Body.
        for (int i = 0; i < 2; ++i) {
            Ch& c = ch[i]; float x = o[i];
            c.air.tick(x); c.body.tick(x);
            x += airG * c.air.hp + bodyG * c.body.bp;
            if (st > 1.0e-4f) x += st * (std::tanh(x * 2.0f) * 0.55f - x);
            o[i] = x;
        }
        float x = o[0], y = o[1];
        // Paneo de potencia constante: el canal opuesto se pliega, no se pierde.
        const float pn = pan.next(s.pan), a = std::fabs(pn), th = a * kPi * 0.5f;
        if (pn < 0) { const float nx = x * (1 - a * 0.2929f) + y * a * 0.7071f; y *= std::cos(th); x = nx; }
        else        { const float ny = y * (1 - a * 0.2929f) + x * a * 0.7071f; x *= std::cos(th); y = ny; }
        const float og = out.next(dbToGain(s.outGain) * s.abGain);
        x *= og; y *= og;
        auto safe = [](float q) { const float m = std::fabs(q); return m <= 0.9f ? q : std::copysign(0.9f + 0.09f * std::tanh((m - 0.9f) / 0.09f), q); };
        const float on = power.next(s.power ? 1.0f : 0.0f);
        l = inL + on * (safe(x) - inL); r = inR + on * (safe(y) - inR);
        if (!std::isfinite(l) || !std::isfinite(r)) { prepare(sr); l = r = 0; }
    }
};
}
