#include "../Source/DSP/Engine.h"
#include <cstdio>
#include <cstdlib>
struct Result { float peak, rms, hf, diff, mono; };
static Result run(double sr, const dt::Settings& s) {
    dt::Engine e; e.prepare(sr); srand(1);
    double rms = 0, hf = 0, mono = 0; float peak = 0, diff = 0, prev = 0; const int n = (int) sr * 4;
    for (int i = 0; i < n; ++i) {
        const float a = 0.3f * (rand() / (float) RAND_MAX - 0.5f), b = 0.3f * (rand() / (float) RAND_MAX - 0.5f);
        const float m = (float)(0.3 * std::sin(2 * dt::kPi * 440 * i / sr));
        float l = m + a, r = m + b; const float il = l;
        e.process(l, r, s);
        if (!std::isfinite(l + r)) return { 99, 0, 0, 0, 0 };
        peak = std::max(peak, std::max(std::fabs(l), std::fabs(r)));
        if (i > sr) { rms += l * l + r * r; hf += (l - prev) * (l - prev); mono += (l + r) * (l + r) / 4; diff = std::max(diff, std::fabs(l - il)); }
        prev = l;
    }
    return { peak, (float) rms, (float)(hf / rms), diff, (float) mono };
}
int main() {
    int fails = 0;
    auto check = [&](bool ok, const char* what) { printf("%s: %s\n", ok ? "OK " : "MAL", what); if (!ok) ++fails; };
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 }) {
        printf("-- %.0f Hz\n", sr);
        dt::Settings s; s.depth = 0; check(run(sr, s).diff < 2.0e-3f, "depth 0 deja el sonido original");
        dt::Settings f; f.depth = 1; f.position = 0;
        dt::Settings b = f; b.position = 1;
        check(run(sr, b).hf < 0.8f * run(sr, f).hf, "atras tiene menos agudos que frente");
        dt::Settings h; h.depth = 0; h.pan = -1; h.ambOn = false;
        { dt::Engine e; e.prepare(sr); float l = 0, r = 0; for (int i = 0; i < sr; ++i) { l = r = 0.3f; e.process(l, r, h); } check(std::fabs(r) < 1.0e-3f && l > 0.35f, "paneo a la izquierda"); }
        dt::Settings m; m.depth = 0; m.width = 0; { auto x = run(sr, m); check(std::fabs(x.rms - 2 * x.mono) < 0.01f * x.rms, "width 0 es mono"); }
        dt::Settings o; o.depth = 1; o.position = 1; o.air = o.body = o.presence = o.separation = 1; o.sat = 1; o.width = 2;
        o.posOn = o.widthOn = o.airOn = o.bodyOn = o.stereoOn = o.ambOn = false;
        check(run(sr, o).diff < 2.0e-3f, "secciones apagadas dejan el sonido original");
        dt::Settings x; x.depth = x.position = x.air = x.body = x.sat = x.presence = x.separation = x.level = 1; x.width = 2; x.outGain = 12; x.verb.decay = 10;
        check(run(sr, x).peak <= 0.991f, "extremos estables y sin clipping");
    }
    printf("fallos=%d\n", fails); return fails != 0;
}
