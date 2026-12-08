#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

// Parameters shared by all voices (all 0..1)
struct BassParams
{
    float tone  = 0.5f;   // loop damping: dark (0) -> bright (1)
    float decay = 0.5f;   // sustain length
    float pick  = 0.5f;   // pick position: bridge (0, bright) -> neck (1, round)
    float slap  = 0.0f;   // slap / pop click + noisy attack
    float sub   = 0.3f;   // sine sub layer
    float mute  = 0.0f;   // palm mute: faster damping and release
};

// One bass string: Karplus-Strong waveguide with a triangular "plucked string"
// excitation, loop low-pass damping, sub sine layer and a slap click.
class BassVoice
{
public:
    void prepare (double sr)
    {
        sampleRate = (float) sr;
        int size = 1;
        while (size < (int) (sr / 14.0) + 8) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        active = false;
    }

    bool isActive() const   { return active; }
    bool isReleased() const { return released; }
    int  getNote() const    { return note; }
    uint32_t getAge() const { return age; }

    void setParams (const BassParams& p) { params = p; updateCoefficients(); }

    void noteOn (int midiNote, float velocity, const BassParams& p, uint32_t newAge)
    {
        note = midiNote;
        vel = velocity;
        age = newAge;
        freq = 440.0f * std::pow (2.0f, ((float) midiNote - 69.0f) / 12.0f);
        params = p;
        updateCoefficients();
        excite();
        lp = 0.0f;
        subPhase = 0.0f;
        subEnv = 1.0f;
        env = 1.0f;
        clickLp = 0.0f;
        clickEnv = 1.0f;
        velGain = 0.25f + 0.75f * std::pow (vel, 0.8f);
        released = false;
        active = true;
    }

    void noteOff() { released = true; }

    void render (float* out, int n)
    {
        const float twoPi = 6.2831853f;
        const float size = (float) (mask + 1);

        for (int i = 0; i < n; ++i)
        {
            // string loop
            float rp = (float) w - L;
            if (rp < 0.0f) rp += size;
            const int i0 = (int) rp;
            const float fr = rp - (float) i0;
            const float x0 = buf[(size_t) (i0 & mask)];
            const float x1 = buf[(size_t) ((i0 + 1) & mask)];
            const float d = x0 + fr * (x1 - x0);
            lp = (1.0f - a) * d + a * lp;
            buf[(size_t) w] = lp * g;
            w = (w + 1) & mask;

            // sub sine
            const float s = std::sin (twoPi * subPhase) * params.sub * subEnv * 0.8f;
            subPhase += freq / sampleRate;
            if (subPhase >= 1.0f) subPhase -= 1.0f;
            subEnv *= subMul;

            // slap click
            float c = 0.0f;
            if (clickEnv > 1.0e-4f)
            {
                const float nn = rnd();
                clickLp += 0.15f * (nn - clickLp);
                c = (nn - clickLp) * clickEnv * params.slap * 0.5f * velGain;
                clickEnv *= clickMul;
            }

            out[i] += (lp + s + c) * env * velGain;

            if (released)
            {
                env *= relCoef;
                if (env < 5.0e-4f) { active = false; break; }
            }
        }
    }

private:
    void updateCoefficients()
    {
        a = 0.02f + (1.0f - params.tone) * 0.75f;
        const float comp = a / (1.0f - a);
        L = std::clamp (sampleRate / freq - comp, 4.0f, (float) (mask - 4));

        const float t60 = 0.3f * std::pow (26.7f, params.decay) * (1.0f - 0.92f * params.mute);
        g = std::min (0.99995f, std::pow (10.0f, -3.0f / (t60 * freq)));
        subMul = std::exp (-6.9f / (sampleRate * t60));
        clickMul = std::exp (-1.0f / (sampleRate * 0.003f));
        const float relTime = 0.15f - 0.12f * params.mute;
        relCoef = std::exp (-1.0f / (sampleRate * relTime));
    }

    void excite()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        const int M = std::min ((int) std::ceil (L), mask - 2);

        const float pos = 0.08f + 0.40f * params.pick;
        const float peak = std::max (1.0f, pos * (float) M);
        const float noiseAmt = 0.04f + 0.45f * params.slap;
        const float smooth = std::clamp (0.15f + 0.6f * (1.0f - vel) - 0.2f * params.slap, 0.0f, 0.85f);

        float prev = 0.0f, mean = 0.0f;
        for (int i = 0; i < M; ++i)
        {
            const float fi = (float) i;
            const float tri = fi < peak ? fi / peak : ((float) M - fi) / ((float) M - peak);
            const float x = tri + noiseAmt * rnd();
            prev = (1.0f - smooth) * x + smooth * prev;
            buf[(size_t) i] = prev;
            mean += prev;
        }
        mean /= (float) M;

        float mx = 1.0e-6f;
        for (int i = 0; i < M; ++i)
        {
            buf[(size_t) i] -= mean;
            mx = std::max (mx, std::abs (buf[(size_t) i]));
        }
        for (int i = 0; i < M; ++i) buf[(size_t) i] /= mx;

        w = M & mask;
    }

    float rnd()
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) (int32_t) seed * (1.0f / 2147483648.0f);
    }

    std::vector<float> buf;
    int mask = 0, w = 0;
    float sampleRate = 44100.0f;

    BassParams params;
    bool active = false, released = false;
    int note = 0;
    uint32_t age = 0;
    float vel = 1.0f, velGain = 1.0f, freq = 55.0f;

    float L = 100.0f, a = 0.3f, g = 0.99f, lp = 0.0f;
    float subPhase = 0.0f, subEnv = 1.0f, subMul = 0.9999f;
    float clickEnv = 0.0f, clickMul = 0.99f, clickLp = 0.0f;
    float env = 1.0f, relCoef = 0.999f;
    uint32_t seed = 22222u;
};
