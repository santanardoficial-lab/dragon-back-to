#pragma once
#include "Filters.h"
namespace dt {
struct ReverbSettings { float size, decay, damp, preMs, width, early, loCut, hiCut; int type; float diffusion; };

// Reverb FDN de 8 líneas con difusores, reflexiones tempranas y pre-delay.
struct Reverb {
    float sr = 48000, damp[8] {}, gain[8] {}; int n = 0;
    Line pre, fdn[8], ap[4]; SVF hp[2], lp[2]; Smooth size, preT, width, early;
    void prepare(float s) {
        sr = s; n = 0; pre.prepare((int)(0.35f * s));
        for (int i = 0; i < 8; ++i) { fdn[i].prepare((int)(0.16f * s)); damp[i] = 0; }
        for (auto& a : ap) a.prepare((int)(0.02f * s));
        for (int i = 0; i < 2; ++i) { hp[i] = SVF(); lp[i] = SVF(); }
        for (auto* m : { &size, &preT, &width, &early }) { m->prepare(s, 80); m->v = 0.5f; }
    }
    void process(float inL, float inR, float& outL, float& outR, const ReverbSettings& p) {
        static const float base[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.3f, 73.1f };
        static const float apMs[4] = { 4.7f, 3.6f, 12.7f, 9.3f };
        const float ms = sr * 0.001f, sz = size.next(0.35f + 1.5f * p.size);
        if ((n++ & 31) == 0) {
            for (int i = 0; i < 8; ++i) gain[i] = std::pow(10.0f, -3.0f * base[i] * sz * 0.001f / std::max(0.1f, p.decay));
            for (int i = 0; i < 2; ++i) { hp[i].set(p.loCut, sr); lp[i].set(p.hiCut, sr); }
        }
        pre.push(0.5f * (inL + inR));
        const float pd = preT.next(p.preMs * ms) + 1;
        float x = pre.read(pd);
        const float er = early.next(p.early);
        const float eL = er * (0.5f * pre.read(pd + 11.3f * ms * sz) + 0.35f * pre.read(pd + 27.1f * ms * sz));
        const float eR = er * (0.5f * pre.read(pd + 17.9f * ms * sz) + 0.35f * pre.read(pd + 33.7f * ms * sz));
        const float diff = 0.25f + 0.5f * p.diffusion;
        for (int i = 0; i < 4; ++i) {
            const float d = ap[i].read(apMs[i] * ms), v = x + diff * d;
            ap[i].push(v); x = d - diff * v;
        }
        float v[8], sum = 0;
        for (int i = 0; i < 8; ++i) {
            const float y = fdn[i].read(base[i] * ms * sz);
            damp[i] = y + p.damp * 0.75f * (damp[i] - y);
            v[i] = damp[i] * gain[i]; sum += v[i];
        }
        float l = 0, r = 0;
        for (int i = 0; i < 8; ++i) {
            fdn[i].push(x * 0.35f + v[i] - 0.25f * sum + 1.0e-18f);   // matriz Householder
            ((i & 1) ? r : l) += (i & 2 ? -v[i] : v[i]);
        }
        l = 0.7f * l + eL; r = 0.7f * r + eR;
        hp[0].tick(l); lp[0].tick(hp[0].hp); hp[1].tick(r); lp[1].tick(hp[1].hp);
        const float mid = 0.5f * (lp[0].lp + lp[1].lp), side = 0.5f * (lp[0].lp - lp[1].lp) * width.next(p.width * 2);
        outL = mid + side; outR = mid - side;
    }
};
}
