#include "../Source/dsp/VocalEngine.h"
#include <cstdio>
#include <tuple>
#include <chrono>
using namespace mt;
static int fails = 0;
static void check(bool ok, const char* name, double value) { std::printf("%s %-42s %.2f\n", ok ? "OK   " : "FALLA", name, value); fails += !ok; }

static std::vector<float> voice(double hz, double sr, int len) {   // diente de sierra + 2 formantes
    std::vector<float> out(len); double ph = 0, y1[2]{}, y2[2]{};
    const double F[2] = { 700, 1200 };
    for (int i = 0; i < len; ++i) {
        ph += hz / sr; ph -= std::floor(ph);
        double x = 2 * ph - 1, sum = 0;
        for (int k = 0; k < 2; ++k) {
            const double r = std::exp(-kPi * 120 / sr), c = 2 * r * std::cos(2 * kPi * F[k] / sr);
            const double y = (1 - r) * x + c * y1[k] - r * r * y2[k]; y2[k] = y1[k]; y1[k] = y; sum += y;
        }
        out[i] = (float)(0.6 * sum);
    }
    return out;
}
// medidor independiente: autocorrelación normalizada cerca de la frecuencia esperada
static double measure(const std::vector<float>& x, double sr, double expected) {
    const int start = (int)x.size() / 2, W = 8192;
    auto score = [&](int lag) { double a = 0, b = 0, c = 0; for (int i = start; i < start + W; ++i) { a += x[i] * x[i + lag]; b += x[i] * x[i]; c += x[i + lag] * x[i + lag]; } return a / std::sqrt(b * c + 1e-20); };
    int lo = (int)(sr / expected * 0.8), hi = (int)(sr / expected * 1.2), best = lo; double bs = -2;
    for (int l = lo; l <= hi; ++l) { double s = score(l); if (s > bs) { bs = s; best = l; } }
    double a = score(best - 1), c = score(best + 1);
    return sr / (best + 0.5 * (a - c) / (a - 2 * bs + c));
}
static double cents(double a, double b) { return 1200 * std::log2(a / b); }
static std::vector<float> run(std::vector<float> x, double sr, const Params& p, int block, VocalEngine& e) {
    e.prepare(sr); std::vector<float> r = x;
    for (size_t i = 0; i < x.size(); i += block) e.process(&x[i], &r[i], (int)std::min<size_t>(block, x.size() - i), p);
    return x;
}
static double midiHz(double m) { return 440 * std::pow(2.0, (m - 69) / 12); }

int main() {
    VocalEngine e;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (auto [midi, type] : { std::pair{45, 0}, {57, 0}, {60, 3}, {69, 1}, {76, 1} }) {
            Params p; p.scale = 3; p.retuneMs = 0; p.flex = 0; p.humanize = 0; p.inputType = type;
            auto y = run(voice(midiHz(midi + 0.35), sr, (int)sr * 2), sr, p, 256, e);
            char name[64]; std::snprintf(name, 64, "corrige midi %d a %.0f Hz (error cents)", midi, sr);
            double err = cents(measure(y, sr, midiHz(midi)), midiHz(midi)); check(std::abs(err) < 8, name, err);
        }
    // escalas y tonalidades: 61.3 (C#) en C mayor -> D; en A mayor -> C#
    for (auto [key, scale, want] : { std::tuple{0, 0, 62}, {9, 0, 61}, {0, 1, 62} }) {
        Params p; p.key = key; p.scale = scale; p.retuneMs = 0; p.flex = 0; p.humanize = 0;
        auto y = run(voice(midiHz(61.3), 48000, 96000), 48000, p, 512, e);
        double err = cents(measure(y, 48000, midiHz(want)), midiHz(want)); check(std::abs(err) < 8, "escala/tonalidad (error cents)", err);
    }
    for (float semis : { -12.f, -5.f, 7.f, 12.f }) {
        Params p; p.mix = 1; p.scale = 3; p.harmony[0] = { true, semis, 1.f, 0, 1.f }; p.enabled = true;
        VocalEngine h; h.prepare(48000); auto l = voice(midiHz(57), 48000, 96000), r = l, clean = l;
        h.process(l.data(), r.data(), (int)l.size(), p);
        VocalEngine d; d.prepare(48000); auto pl = clean, pr = clean; Params q = p; q.harmony[0].on = false;
        d.process(pl.data(), pr.data(), (int)pl.size(), q);
        for (size_t i = 0; i < r.size(); ++i) r[i] -= pr[i];
        double want = midiHz(57 + semis), err = cents(measure(r, 48000, want), want); check(std::abs(err) < 15, "armonia aislada (error cents)", err);
    }
    { Params p; p.bypass = true; VocalEngine b; auto x = voice(220, 48000, 96000); auto y = run(x, 48000, p, 64, b);
      double m = 0; for (size_t i = 48000; i < y.size(); ++i) m = std::max(m, (double)std::abs(y[i] - x[i - b.getLatency()])); check(m < 1e-3, "bypass = senal retrasada (max dif)", m); }
    { Params p; auto x = voice(233, 48000, 96000); auto a = run(x, 48000, p, 32, e); auto b = run(x, 48000, p, 1024, e);
      double m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::max(m, (double)std::abs(a[i] - b[i])); check(m < 1e-5, "independiente del tamano de bloque", m); }
    { Params p; for (int i = 0; i < 4; ++i) p.harmony[i] = { true, (float)(i * 3 - 6), 0, 0, 0.5f };
      auto x = voice(220, 48000, 480000); auto t0 = std::chrono::steady_clock::now(); auto y = run(x, 48000, p, 128, e);
      double pct = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 10.0 * 100; check(pct < 25, "CPU % de un nucleo (5 voces)", pct);
      bool finite = true; for (float s : y) finite &= std::isfinite(s) && std::abs(s) < 4; check(finite, "salida estable", 0); }
    std::printf("fallos: %d  latencia a 48k: %d muestras\n", fails, (e.prepare(48000), e.getLatency()));
    return fails != 0;
}
