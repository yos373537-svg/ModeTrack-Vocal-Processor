// Motor vocal en C++ puro (sin JUCE). Sin asignaciones de memoria en process().
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mt {

constexpr int kHarmonies = 4;
constexpr double kPi = 3.14159265358979323846;

struct Harmony { bool on = false; float semitones = 0, pan = 0, formant = 0, gain = 0.6f; };

struct Params {
    int key = 0;            // 0 = C
    int scale = 1;          // 0 mayor, 1 menor natural, 2 menor armónica, 3 cromática
    int inputType = 0;      // Male, Female, Alto, Tenor, Custom
    float retuneMs = 15, flex = 0.2f, humanize = 0.3f, formant = 0;  // formant: semitonos
    float shiftCents = 0;   // desplazamiento fino posterior a la corrección
    float transpose = 0, detune = 0, mix = 1, harmonyMix = 1;
    bool enabled = true, bypass = false;
    std::array<Harmony, kHarmonies> harmony;
};

inline bool inScale(int midiNote, int key, int scale) {
    static const int masks[4] = { 0xAB5, 0x5AD, 0x9AD, 0xFFF };
    return (masks[scale] >> (((midiNote - key) % 12 + 12) % 12)) & 1;
}

inline int nearestNote(float midi, int key, int scale) {
    int best = (int)std::lround(midi); float dist = 100;
    for (int n = (int)midi - 3; n <= (int)midi + 4; ++n)
        if (inScale(n, key, scale) && std::abs(midi - n) < dist) { dist = std::abs(midi - n); best = n; }
    return best;
}

class VocalEngine {
public:
    void prepare(double sampleRate) {
        sr = sampleRate;
        maxP = (int)std::ceil(sr / 80.0);
        latency = 3 * maxP;
        dec = std::max(1, (int)std::lround(sr / 22050.0));
        int size = 1; while (size < latency + 8 * maxP) size <<= 1;
        mask = size - 1;
        in.assign(size, 0.f);
        for (auto& v : voices) { v.acc.assign(size, 0.f); v.wsum.assign(size, 0.f); }
        decBuf.assign(4096, 0.f); frame.assign(2048, 0.f); diff.assign(2048, 0.f);
        reset();
    }
    void reset() {
        std::fill(in.begin(), in.end(), 0.f);
        for (auto& v : voices) { std::fill(v.acc.begin(), v.acc.end(), 0.f); std::fill(v.wsum.begin(), v.wsum.end(), 0.f); v.next = 0; v.gain = 0; }
        std::fill(decBuf.begin(), decBuf.end(), 0.f);
        marks.fill({}); hist.fill(0.f); chroma.fill(0.f);
        n = 0; markCount = 0; lastMark = 0; decPos = 0; decCount = 0; decSum = 0; hopCount = 0;
        f0 = 0; corr = 0; target = -1000; noteTime = 0; detectedKey = 0; detectedMinor = false; lastT = 0;
    }
    int getLatency() const { return latency; }

    // lectura para la interfaz (el procesador la copia a atómicos)
    float detectedHz() const { return f0; }
    float targetMidi() const { return (float)target; }
    int autoKey() const { return detectedKey; }
    bool autoMinor() const { return detectedMinor; }

    void process(float* left, float* right, int numSamples, const Params& p) {
        for (int i = 0; i < numSamples; ++i) {
            const float x = right != nullptr ? 0.5f * (left[i] + right[i]) : left[i];
            in[n & mask] = x;
            decSum += x;
            if (++decCount == dec) {
                decBuf[decPos & 4095] = decSum / dec; ++decPos; decCount = 0; decSum = 0;
                if (++hopCount >= 128) { hopCount = 0; detect(p); }
            }
            placeMarks();
            synthesise(0, p);
            for (int h = 0; h < kHarmonies; ++h) synthesise(h + 1, p);

            const float dry = n >= latency ? in[(n - latency) & mask] : 0.f;
            const float lead = pull(voices[0]);
            const float wetMix = p.bypass ? 0.f : (p.enabled ? p.mix : 0.f);
            smoothMix += 0.002f * (wetMix - smoothMix);
            float l = dry + smoothMix * (lead - dry), r = l;
            for (int h = 0; h < kHarmonies; ++h) {
                auto& v = voices[h + 1];
                const auto& hp = p.harmony[h];
                v.gain += 0.002f * (((hp.on && !p.bypass) ? hp.gain * p.harmonyMix : 0.f) - v.gain);
                const float s = pull(v) * v.gain;
                const float a = (hp.pan + 1.f) * 0.25f * (float)kPi;
                l += s * std::cos(a); r += s * std::sin(a);
            }
            if (right != nullptr) { left[i] = l; right[i] = r; }
            else left[i] = 0.5f * (l + r);
            ++n;
        }
    }

private:
    struct Voice { std::vector<float> acc, wsum; double next = 0; float gain = 0; };
    struct Mark { int64_t pos = 0; float period = 0; };

    float pull(Voice& v) {
        const auto k = n & mask;
        const float out = v.acc[k] / std::max(1.f, v.wsum[k]);
        v.acc[k] = 0; v.wsum[k] = 0;
        return out;
    }

    // Periodo vigente en un instante de la entrada (0 = sin tono)
    float periodAt(int64_t t) const {
        const int64_t hop = 128 * dec;
        int64_t back = (n - t - maxP) / hop;   // compensa el centro de la ventana de análisis
        back = std::clamp<int64_t>(back, 0, (int64_t)hist.size() - 1);
        return hist[(size_t)((histPos - 1 - back) & 63)];
    }

    void detect(const Params& p) {   // YIN
        static const float lo[5] = { 80, 150, 130, 110, 80 }, hi[5] = { 400, 900, 750, 600, 1100 };
        const double dsr = sr / dec;
        const int type = std::clamp(p.inputType, 0, 4);
        const int tauMin = std::max(2, (int)(dsr / hi[type])), tauMax = std::min(1000, (int)(dsr / lo[type]) + 2);
        const int W = std::min(1000, (int)(dsr / 80.0 * 1.5));
        const int len = W + tauMax;
        float energy = 0;
        for (int i = 0; i < len; ++i) { frame[i] = decBuf[(decPos - len + i) & 4095]; energy += frame[i] * frame[i]; }
        float found = 0;
        if (energy / len > 1e-6f) {
            float run = 0; diff[0] = 1;
            for (int tau = 1; tau <= tauMax; ++tau) {
                float d = 0;
                for (int i = 0; i < W; ++i) { const float e = frame[i] - frame[i + tau]; d += e * e; }
                run += d;
                diff[tau] = run > 0 ? d * tau / run : 1.f;
            }
            for (int tau = tauMin; tau < tauMax; ++tau) {
                if (diff[tau] < 0.15f) {
                    while (tau + 1 < tauMax && diff[tau + 1] < diff[tau]) ++tau;
                    const float a = diff[tau - 1], b = diff[tau], c = diff[tau + 1];
                    const float den = a - 2 * b + c;
                    const float t = tau + (std::abs(den) > 1e-9f ? 0.5f * (a - c) / den : 0.f);
                    found = (float)(dsr / t);
                    break;
                }
            }
        }
        f0 = found;
        hist[(size_t)(histPos++ & 63)] = found > 0 ? std::min((float)maxP, (float)(sr / found)) : 0.f;
        if (found > 0) updateKey(69.f + 12.f * std::log2(found / 440.f));
    }

    void updateKey(float midi) {   // perfiles de Krumhansl sobre un histograma con memoria
        static const float maj[12] = { 6.35f,2.23f,3.48f,2.33f,4.38f,4.09f,2.52f,5.19f,2.39f,3.66f,2.29f,2.88f };
        static const float minr[12] = { 6.33f,2.68f,3.52f,5.38f,2.60f,3.53f,2.54f,4.75f,3.98f,2.69f,3.34f,3.17f };
        for (auto& c : chroma) c *= 0.999f;
        chroma[(size_t)(((int)std::lround(midi) % 12 + 12) % 12)] += 1.f;
        float mean = 0; for (float c : chroma) mean += c / 12.f;
        float best = -1e9f;
        for (int m = 0; m < 2; ++m) {
            const float* pr = m ? minr : maj;
            float pm = 0; for (int i = 0; i < 12; ++i) pm += pr[i] / 12.f;
            float pn = 0; for (int i = 0; i < 12; ++i) pn += (pr[i] - pm) * (pr[i] - pm);
            for (int k = 0; k < 12; ++k) {
                float s = 0; for (int i = 0; i < 12; ++i) s += (chroma[(size_t)((i + k) % 12)] - mean) * (pr[i] - pm);
                s /= std::sqrt(pn);
                if (s > best) { best = s; detectedKey = k; detectedMinor = m == 1; }
            }
        }
    }

    void placeMarks() {
        for (;;) {
            float T = periodAt(lastMark);
            const bool voiced = T > 0;
            if (!voiced) T = (float)(sr * 0.005);
            const int r = voiced ? (int)(T * 0.2f) : 0;
            int64_t guess = lastMark + (int64_t)std::lround(T);
            if (guess + r + (int)(T * 0.5f) >= n) return;   // la correlación nunca lee muestras futuras
            int64_t best = guess;
            if (voiced) {   // alinea con el periodo anterior por correlación
                float bestScore = -1e30f;
                const int half = (int)(T * 0.5f);
                for (int o = -r; o <= r; ++o) {
                    float s = 0;
                    for (int j = -half; j < half; j += 2) s += in[(lastMark + j) & mask] * in[(guess + o + j) & mask];
                    if (s > bestScore) { bestScore = s; best = guess + o; }
                }
            }
            lastMark = best;
            marks[(size_t)(markCount++ & 127)] = { best, voiced ? T : 0.f };
        }
    }

    float leadRatio(const Params& p, float T, float dt) {
        const float midi = 69.f + 12.f * std::log2((float)(sr / T) / 440.f);
        const float ref = p.detune / 100.f;
        const float sung = midi - ref;
        int cand = nearestNote(sung, p.key, p.scale);
        // histéresis: evita saltar entre dos notas cuando la voz está en el límite
        if (target > -999 && inScale(target, p.key, p.scale) && std::abs(sung - target) < std::abs(sung - cand) + 0.15f) cand = target;
        if (cand != target) { target = cand; noteTime = 0; }
        noteTime += dt;
        float wanted = target - sung;
        const float window = 0.5f - 0.4f * p.flex;
        if (p.flex > 0 && std::abs(wanted) > window) wanted *= std::max(0.f, 1.f - (std::abs(wanted) - window) * 3.f * p.flex);
        float tau = p.retuneMs / 1000.f;
        if (noteTime > 0.2f) tau += p.humanize * 0.15f;
        corr += (wanted - corr) * (tau <= 0.0005f ? 1.f : 1.f - std::exp(-dt / tau));
        return corr + ref + p.transpose + p.shiftCents / 100.f;
    }

    void synthesise(int index, const Params& p) {
        auto& v = voices[(size_t)index];
        // el grano se genera justo antes de que la salida llegue a él
        const double reach = 1.3 * maxP;
        while (v.next + latency - reach <= (double)n) {
            const int64_t ts = (int64_t)std::llround(v.next);
            Mark m;
            for (int i = 0; i < std::min<int64_t>(markCount, 128); ++i) {
                const auto& c = marks[(size_t)((markCount - 1 - i) & 127)];
                if (i == 0 || std::abs(c.pos - ts) <= std::abs(m.pos - ts)) m = c;
                else if (c.pos < ts) break;
            }
            const bool voiced = m.period > 0;
            const float T = voiced ? m.period : (float)(sr * 0.005);
            float semis = 0, formant = 0;
            if (voiced) {
                if (index == 0) {
                    semis = leadRatio(p, T, lastT / (float)sr);
                    leadSemis = semis; formant = p.formant; lastT = T / std::pow(2.f, semis / 12.f);
                } else {
                    const auto& h = p.harmony[(size_t)index - 1];
                    semis = leadSemis + h.semitones; formant = p.formant + h.formant;
                }
            } else if (index == 0) { corr = 0; target = -1000; leadSemis = 0; }
            const float ratio = std::clamp(std::pow(2.f, semis / 12.f), 0.25f, 4.f);
            const float f = voiced ? std::pow(2.f, std::clamp(formant, -4.f, 4.f) / 12.f) : 1.f;
            const float halfOut = T / f;
            const double outCentre = v.next + latency;   // posición fraccionaria: sin jitter de tono
            const double centre = voiced ? (double)m.pos : v.next;
            for (int64_t k = (int64_t)std::ceil(outCentre - halfOut); k <= (int64_t)std::floor(outCentre + halfOut); ++k) {
                if (k < n) continue;
                const double j = (double)k - outCentre;
                const float w = 0.5f + 0.5f * (float)std::cos(kPi * j / halfOut);
                const double src = centre + j * f;
                const int64_t s0 = (int64_t)std::floor(src);
                const float fr = (float)(src - s0);
                const float s = in[s0 & mask] * (1 - fr) + in[(s0 + 1) & mask] * fr;
                v.acc[k & mask] += s * w;
                v.wsum[k & mask] += w;
            }
            v.next += voiced ? std::max(16.f, T / ratio) : T;
        }
    }

    double sr = 44100; int maxP = 552, latency = 1656, dec = 2; int64_t mask = 0, n = 0;
    std::vector<float> in, decBuf, frame, diff;
    std::array<Voice, kHarmonies + 1> voices;
    std::array<Mark, 128> marks; std::array<float, 64> hist {}; std::array<float, 12> chroma {};
    int64_t markCount = 0, lastMark = 0, decPos = 0, histPos = 0;
    int decCount = 0, hopCount = 0, target = -1000, detectedKey = 0;
    float decSum = 0, f0 = 0, corr = 0, noteTime = 0, smoothMix = 1, leadSemis = 0, lastT = 0;
    bool detectedMinor = false;
};
}
