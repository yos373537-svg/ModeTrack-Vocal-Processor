// Cadena de efectos. prepare() reserva memoria; process() no asigna nada.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

struct FxSettings {
    bool tube = false, eq = false, comp = false, chorus = false, breath = false, delay = false, reverb = false;
    float drive = 30, tubeMix = 100, low = 0, mid = 0, high = 0, thresh = -18, ratio = 3, attack = 10, release = 120, makeup = 0,
          rate = 1, depth = 30, chorusMix = 35, air = 25, time = 300, feedback = 30, delayMix = 25, size = 50, damp = 50, revMix = 20;
};

class Effects {
public:
    void prepare(double rate) {
        sr = rate;
        for (auto& d : line) d.assign((size_t)(sr * 1.6) + 4, 0.f);
        chorus.prepare({ sr, 512, 2 }); reverb.setSampleRate(sr); reset();
    }
    void reset() {
        for (auto& d : line) std::fill(d.begin(), d.end(), 0.f);
        for (auto& f : filters) for (auto& c : f) c.reset();
        for (auto& f : airFilter) f.reset();
        chorus.reset(); reverb.reset(); env = breathEnv = 0; write = 0; smoothTime = 0;
    }
    void process(float* l, float* r, int n, const FxSettings& s) {   // r puede ser nullptr
        float* ch[2] = { l, r }; const int channels = r ? 2 : 1;
        if (s.tube) {
            const float k = 1 + s.drive * 0.09f, norm = 1 / std::tanh(k * 0.5f) * 0.5f, m = s.tubeMix / 100;
            for (int c = 0; c < channels; ++c) for (int i = 0; i < n; ++i) ch[c][i] += m * (std::tanh(k * ch[c][i]) * norm - ch[c][i]);
        }
        if (s.eq) {
            const juce::IIRCoefficients co[3] = { juce::IIRCoefficients::makeLowShelf(sr, 200, 0.707, juce::Decibels::decibelsToGain(s.low)),
                juce::IIRCoefficients::makePeakFilter(sr, 2000, 0.9, juce::Decibels::decibelsToGain(s.mid)),
                juce::IIRCoefficients::makeHighShelf(sr, 7000, 0.707, juce::Decibels::decibelsToGain(s.high)) };
            for (int c = 0; c < channels; ++c) for (int b = 0; b < 3; ++b) { filters[c][b].setCoefficients(co[b]); filters[c][b].processSamples(ch[c], n); }
        }
        if (s.comp) {
            const float a = std::exp(-1.f / (float)(sr * s.attack / 1000)), rel = std::exp(-1.f / (float)(sr * s.release / 1000));
            for (int i = 0; i < n; ++i) {
                const float peak = std::max(std::abs(l[i]), r ? std::abs(r[i]) : 0.f);
                env = peak + (peak > env ? a : rel) * (env - peak);
                const float over = juce::Decibels::gainToDecibels(env) - s.thresh;
                const float g = juce::Decibels::decibelsToGain((over > 0 ? over * (1 / s.ratio - 1) : 0.f) + s.makeup);
                l[i] *= g; if (r) r[i] *= g;
            }
        }
        if (s.breath) {   // aire: ruido filtrado que sigue la envolvente de la voz
            const auto hp = juce::IIRCoefficients::makeHighPass(sr, 5000);
            for (auto& f : airFilter) f.setCoefficients(hp);
            for (int i = 0; i < n; ++i) {
                breathEnv += 0.003f * (std::abs(l[i]) - breathEnv);
                const float gain = breathEnv * s.air / 100;
                l[i] += airFilter[0].processSingleSampleRaw(random.nextFloat() * 2 - 1) * gain;
                if (r) r[i] += airFilter[1].processSingleSampleRaw(random.nextFloat() * 2 - 1) * gain;
            }
        }
        if (s.chorus) {
            chorus.setRate(s.rate); chorus.setDepth(s.depth / 100); chorus.setMix(s.chorusMix / 100); chorus.setCentreDelay(9); chorus.setFeedback(0);
            juce::dsp::AudioBlock<float> block(ch, (size_t)channels, (size_t)n);
            chorus.process(juce::dsp::ProcessContextReplacing<float>(block));
        }
        if (s.delay) {
            const int size = (int)line[0].size(); const float want = (float)(s.time / 1000 * sr);
            if (smoothTime <= 0) smoothTime = want;
            for (int i = 0; i < n; ++i) {
                smoothTime += 0.0005f * (want - smoothTime);
                double pos = write - (double)smoothTime; if (pos < 0) pos += size;
                const int p0 = (int)pos % size; const float fr = (float)(pos - (int)pos);
                for (int c = 0; c < channels; ++c) {
                    const float echo = line[c][(size_t)p0] * (1 - fr) + line[c][(size_t)((p0 + 1) % size)] * fr;
                    line[c][(size_t)write] = ch[c][i] + echo * s.feedback / 100;
                    ch[c][i] += echo * s.delayMix / 100;
                }
                write = (write + 1) % size;
            }
        }
        if (s.reverb) {
            juce::Reverb::Parameters p; p.roomSize = s.size / 100; p.damping = s.damp / 100;
            p.wetLevel = s.revMix / 100 * 0.5f; p.dryLevel = 0.5f * (1 - s.revMix / 200); p.width = 1;
            reverb.setParameters(p);
            if (r) reverb.processStereo(l, r, n); else reverb.processMono(l, n);
        }
    }
private:
    double sr = 44100;
    std::array<std::vector<float>, 2> line; int write = 0; float smoothTime = 0, env = 0, breathEnv = 0;
    juce::IIRFilter filters[2][3], airFilter[2];
    juce::dsp::Chorus<float> chorus; juce::Reverb reverb; juce::Random random { 7 };
};
