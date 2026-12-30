#pragma once
#include <cmath>
#include <algorithm>
#include <vector>

namespace mk86
{
constexpr float kPi = 3.14159265358979323846f;

inline float dbToGain(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float g) noexcept
{
    return 20.0f * std::log10(std::max(g, 1e-6f));
}

// ============================================================
// Allocation-free RBJ Biquad Filter (Stereo)
// ============================================================
class StereoBiquad
{
public:
    void reset() noexcept
    {
        z1L = z2L = z1R = z2R = 0.0f;
    }

    void setHighPass(double sr, float freq, float q = 0.7071f) noexcept
    {
        freq = std::clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        float w0 = 2.0f * kPi * freq / static_cast<float>(sr);
        float cosw0 = std::cos(w0);
        float alpha = std::sin(w0) / (2.0f * q);
        float a0 = 1.0f + alpha;
        b0 = ((1.0f + cosw0) * 0.5f) / a0;
        b1 = (-(1.0f + cosw0)) / a0;
        b2 = ((1.0f + cosw0) * 0.5f) / a0;
        a1 = (-2.0f * cosw0) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setLowPass(double sr, float freq, float q = 0.7071f) noexcept
    {
        freq = std::clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        float w0 = 2.0f * kPi * freq / static_cast<float>(sr);
        float cosw0 = std::cos(w0);
        float alpha = std::sin(w0) / (2.0f * q);
        float a0 = 1.0f + alpha;
        b0 = ((1.0f - cosw0) * 0.5f) / a0;
        b1 = (1.0f - cosw0) / a0;
        b2 = ((1.0f - cosw0) * 0.5f) / a0;
        a1 = (-2.0f * cosw0) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setBandPass(double sr, float freq, float q = 1.0f) noexcept
    {
        freq = std::clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        float w0 = 2.0f * kPi * freq / static_cast<float>(sr);
        float cosw0 = std::cos(w0);
        float alpha = std::sin(w0) / (2.0f * q);
        float a0 = 1.0f + alpha;
        b0 = alpha / a0;
        b1 = 0.0f;
        b2 = -alpha / a0;
        a1 = (-2.0f * cosw0) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setPeak(double sr, float freq, float q, float gainDb) noexcept
    {
        freq = std::clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        float A = std::pow(10.0f, gainDb / 40.0f);
        float w0 = 2.0f * kPi * freq / static_cast<float>(sr);
        float cosw0 = std::cos(w0);
        float alpha = std::sin(w0) / (2.0f * q);
        float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * cosw0) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * cosw0) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    void setHighShelf(double sr, float freq, float gainDb, float slope = 0.7071f) noexcept
    {
        freq = std::clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        float A = std::pow(10.0f, gainDb / 40.0f);
        float w0 = 2.0f * kPi * freq / static_cast<float>(sr);
        float cosw0 = std::cos(w0);
        float alpha = std::sin(w0) / (2.0f * slope);
        float sqrtA2 = 2.0f * std::sqrt(A) * alpha;
        float a0 = (A + 1.0f) - (A - 1.0f) * cosw0 + sqrtA2;
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * cosw0 + sqrtA2)) / a0;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw0)) / a0;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * cosw0 - sqrtA2)) / a0;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cosw0)) / a0;
        a2 = ((A + 1.0f) - (A - 1.0f) * cosw0 - sqrtA2) / a0;
    }

    inline void processSample(float& l, float& r) noexcept
    {
        float outL = b0 * l + z1L;
        z1L = b1 * l - a1 * outL + z2L;
        z2L = b2 * l - a2 * outL;
        l = outL;

        float outR = b0 * r + z1R;
        z1R = b1 * r - a1 * outR + z2R;
        z2R = b2 * r - a2 * outR;
        r = outR;
    }

    inline float processMono(float x) noexcept
    {
        float outL = b0 * x + z1L;
        z1L = b1 * x - a1 * outL + z2L;
        z2L = b2 * x - a2 * outL;
        return outL;
    }

private:
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1L = 0.0f, z2L = 0.0f, z1R = 0.0f, z2R = 0.0f;
};

// ============================================================
// Smooth Noise Gate
// ============================================================
class NoiseGate
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        attackCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.002));
        releaseCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.120));
        env = 0.0f;
        gain = 1.0f;
        holdCounter = 0;
    }

    void processSample(float& l, float& r, float threshDb) noexcept
    {
        if (threshDb <= -79.5f)
            return;

        float peak = std::max(std::abs(l), std::abs(r));
        float envCoeff = (peak > env) ? attackCoeff : releaseCoeff;
        env = envCoeff * env + (1.0f - envCoeff) * peak;

        float threshLin = dbToGain(threshDb);
        int holdSamples = static_cast<int>(sampleRate * 0.045);

        float targetGain = 0.0f;
        if (env >= threshLin)
        {
            holdCounter = holdSamples;
            targetGain = 1.0f;
        }
        else if (holdCounter > 0)
        {
            --holdCounter;
            targetGain = 1.0f;
        }
        else
        {
            targetGain = 0.02f; // -34 dB floor for natural decay
        }

        float smooth = (targetGain > gain) ? attackCoeff : releaseCoeff;
        gain = smooth * gain + (1.0f - smooth) * targetGain;

        l *= gain;
        r *= gain;
    }

private:
    double sampleRate = 44100.0;
    float attackCoeff = 0.99f, releaseCoeff = 0.999f;
    float env = 0.0f, gain = 1.0f;
    int holdCounter = 0;
};

// ============================================================
// Stereo-Linked Vocal Compressor with Gain Reduction Output
// ============================================================
class VocalCompressor
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        envDb = -96.0f;
        lastGrDb = 0.0f;
    }

    void processSample(float& l, float& r, float amount01) noexcept
    {
        if (amount01 <= 0.001f)
        {
            lastGrDb = 0.0f;
            return;
        }

        float threshDb = -6.0f - amount01 * 26.0f;   // -6 dB down to -32 dB
        float ratio = 2.5f + amount01 * 9.5f;        // 2.5:1 up to 12:1
        float attackSec = 0.004f;
        float releaseSec = 0.065f;

        float atk = std::exp(-1.0f / static_cast<float>(sampleRate * attackSec));
        float rel = std::exp(-1.0f / static_cast<float>(sampleRate * releaseSec));

        float peak = std::max(std::abs(l), std::abs(r));
        float inDb = gainToDb(peak);

        float coeff = (inDb > envDb) ? atk : rel;
        envDb = coeff * envDb + (1.0f - coeff) * inDb;

        float grDb = 0.0f;
        if (envDb > threshDb)
        {
            float over = envDb - threshDb;
            grDb = over * (1.0f - 1.0f / ratio);
        }

        lastGrDb = grDb;
        float makeupDb = amount01 * 11.5f;
        float totalGain = dbToGain(makeupDb - grDb);

        l *= totalGain;
        r *= totalGain;
    }

    float getLastGrDb() const noexcept { return lastGrDb; }

private:
    double sampleRate = 44100.0;
    float envDb = -96.0f;
    float lastGrDb = 0.0f;
};

// ============================================================
// Dynamic De-Esser (Split-Band Sidechain)
// ============================================================
class DeEsser
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        detectBp.reset();
        detectBp.setBandPass(sr, 6800.0f, 1.8f);
        duckFilter.reset();
        duckFilter.setPeak(sr, 6800.0f, 1.3f, 0.0f);
        atk = std::exp(-1.0f / static_cast<float>(sr * 0.0015));
        rel = std::exp(-1.0f / static_cast<float>(sr * 0.045));
        env = 0.0f;
        updateCounter = 0;
    }

    void processSample(float& l, float& r, float amount01) noexcept
    {
        if (amount01 <= 0.001f)
            return;

        float mono = 0.5f * (l + r);
        float sib = std::abs(detectBp.processMono(mono));
        float c = (sib > env) ? atk : rel;
        env = c * env + (1.0f - c) * sib;

        if (++updateCounter >= 8)
        {
            updateCounter = 0;
            float envDb = gainToDb(env);
            float threshDb = -16.0f - amount01 * 22.0f;
            float reductionDb = 0.0f;
            if (envDb > threshDb)
                reductionDb = std::clamp((envDb - threshDb) * (0.4f + amount01 * 0.5f), 0.0f, 14.0f);
            duckFilter.setPeak(sampleRate, 6800.0f, 1.3f, -reductionDb);
        }

        duckFilter.processSample(l, r);
    }

private:
    double sampleRate = 44100.0;
    StereoBiquad detectBp, duckFilter;
    float atk = 0.9f, rel = 0.99f, env = 0.0f;
    int updateCounter = 0;
};

// ============================================================
// 3-Band OTT-Style Hyper-Compressor ("Сжатость")
// ============================================================
class HyperOTT
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        lpLow.reset(); hpLow.reset();
        lpHigh.reset(); hpHigh.reset();
        lpLow.setLowPass(sr, 260.0f, 0.7071f);
        hpLow.setHighPass(sr, 260.0f, 0.7071f);
        lpHigh.setLowPass(sr, 2600.0f, 0.7071f);
        hpHigh.setHighPass(sr, 2600.0f, 0.7071f);

        atk = std::exp(-1.0f / static_cast<float>(sr * 0.005));
        rel = std::exp(-1.0f / static_cast<float>(sr * 0.080));
        envLow = envMid = envHigh = -60.0f;
    }

    void processSample(float& l, float& r, float mix01) noexcept
    {
        if (mix01 <= 0.001f)
            return;

        float dryL = l, dryR = r;

        float lowL = l, lowR = r;
        lpLow.processSample(lowL, lowR);

        float restL = l, restR = r;
        hpLow.processSample(restL, restR);

        float midL = restL, midR = restR;
        lpHigh.processSample(midL, midR);

        float highL = restL, highR = restR;
        hpHigh.processSample(highL, highR);

        compressBand(lowL, lowR, envLow, -24.0f, -42.0f, 3.0f);
        compressBand(midL, midR, envMid, -22.0f, -40.0f, 4.0f);
        compressBand(highL, highR, envHigh, -24.0f, -44.0f, 5.5f);

        float wetL = (lowL + midL + highL) * 0.85f;
        float wetR = (lowR + midR + highR) * 0.85f;

        l = dryL * (1.0f - mix01) + wetL * mix01;
        r = dryR * (1.0f - mix01) + wetR * mix01;
    }

private:
    void compressBand(float& l, float& r, float& envDb, float downThresh, float upThresh, float makeupDb) noexcept
    {
        float peak = std::max(std::abs(l), std::abs(r));
        float inDb = gainToDb(peak);
        float c = (inDb > envDb) ? atk : rel;
        envDb = c * envDb + (1.0f - c) * inDb;

        float deltaDb = 0.0f;
        if (envDb > downThresh)
            deltaDb = -(envDb - downThresh) * 0.78f; // downward squash
        else if (envDb < upThresh && envDb > -65.0f)
            deltaDb = std::min((upThresh - envDb) * 0.45f, 10.0f); // upward lift

        float g = dbToGain(deltaDb + makeupDb);
        l *= g;
        r *= g;
    }

    double sampleRate = 44100.0;
    StereoBiquad lpLow, hpLow, lpHigh, hpHigh;
    float atk = 0.99f, rel = 0.999f;
    float envLow = -60.0f, envMid = -60.0f, envHigh = -60.0f;
};

// ============================================================
// Stereo Micro-Widener (Chorus / Haas)
// ============================================================
class StereoWidener
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        int maxBuf = static_cast<int>(sr * 0.05) + 64;
        bufL.assign(static_cast<size_t>(maxBuf), 0.0f);
        bufR.assign(static_cast<size_t>(maxBuf), 0.0f);
        writePos = 0;
        phase = 0.0f;
    }

    void processSample(float& l, float& r, float width01) noexcept
    {
        if (width01 <= 0.001f || bufL.empty())
            return;

        size_t N = bufL.size();
        bufL[writePos] = l;
        bufR[writePos] = r;

        phase += 2.0f * kPi * 0.65f / static_cast<float>(sampleRate);
        if (phase > 2.0f * kPi) phase -= 2.0f * kPi;

        float modL = 0.009f + 0.003f * std::sin(phase);
        float modR = 0.013f + 0.003f * std::cos(phase);

        float delL = readFrac(bufL, modL * static_cast<float>(sampleRate));
        float delR = readFrac(bufR, modR * static_cast<float>(sampleRate));

        writePos = (writePos + 1) % N;

        float mix = width01 * 0.55f;
        l = l * (1.0f - mix * 0.4f) + delL * mix;
        r = r * (1.0f - mix * 0.4f) + delR * mix;
    }

private:
    float readFrac(const std::vector<float>& buf, float delaySamples) const noexcept
    {
        size_t N = buf.size();
        float rp = static_cast<float>(writePos) - delaySamples;
        while (rp < 0.0f) rp += static_cast<float>(N);
        size_t i0 = static_cast<size_t>(rp) % N;
        size_t i1 = (i0 + 1) % N;
        float frac = rp - std::floor(rp);
        return buf[i0] * (1.0f - frac) + buf[i1] * frac;
    }

    double sampleRate = 44100.0;
    std::vector<float> bufL, bufR;
    size_t writePos = 0;
    float phase = 0.0f;
};

// ============================================================
// Tempo-Synced Ducking Ping-Pong / Stereo Delay
// ============================================================
class DuckingDelay
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        int maxSamples = static_cast<int>(sr * 2.5) + 64;
        bufL.assign(static_cast<size_t>(maxSamples), 0.0f);
        bufR.assign(static_cast<size_t>(maxSamples), 0.0f);
        writePos = 0;
        hp.reset(); lp.reset();
        hp.setHighPass(sr, 420.0f, 0.7071f);
        lp.setLowPass(sr, 4200.0f, 0.7071f);
        duckEnv = 0.0f;
        duckAtk = std::exp(-1.0f / static_cast<float>(sr * 0.010));
        duckRel = std::exp(-1.0f / static_cast<float>(sr * 0.180));
    }

    void processSample(float& l, float& r, float mix01, float bpm, int divIndex, bool pingPong) noexcept
    {
        if (mix01 <= 0.001f || bufL.empty())
            return;

        // divIndex: 0=1/4, 1=1/8, 2=1/8D, 3=1/16
        static constexpr float mults[4] = { 1.0f, 0.5f, 0.75f, 0.25f };
        float mult = mults[std::clamp(divIndex, 0, 3)];
        float beatSec = 60.0f / std::clamp(bpm, 60.0f, 220.0f);
        int delaySamples = std::clamp(static_cast<int>(beatSec * mult * sampleRate),
                                      1, static_cast<int>(bufL.size()) - 2);

        size_t N = bufL.size();
        size_t readPos = (writePos + N - static_cast<size_t>(delaySamples)) % N;

        float dL = bufL[readPos];
        float dR = bufR[readPos];

        float filtL = dL, filtR = dR;
        hp.processSample(filtL, filtR);
        lp.processSample(filtL, filtR);

        float fb = 0.36f;
        if (pingPong)
        {
            float monoIn = 0.5f * (l + r);
            bufL[writePos] = monoIn + filtR * fb;
            bufR[writePos] = filtL * fb;
        }
        else
        {
            bufL[writePos] = l + filtL * fb;
            bufR[writePos] = r + filtR * fb;
        }
        writePos = (writePos + 1) % N;

        // Vocal sidechain ducking
        float dryPeak = std::max(std::abs(l), std::abs(r));
        float c = (dryPeak > duckEnv) ? duckAtk : duckRel;
        duckEnv = c * duckEnv + (1.0f - c) * dryPeak;
        float duckGain = 1.0f / (1.0f + duckEnv * 6.0f);

        l += filtL * mix01 * 0.75f * duckGain;
        r += filtR * mix01 * 0.75f * duckGain;
    }

private:
    double sampleRate = 44100.0;
    std::vector<float> bufL, bufR;
    size_t writePos = 0;
    StereoBiquad hp, lp;
    float duckEnv = 0.0f, duckAtk = 0.99f, duckRel = 0.999f;
};
} // namespace mk86
