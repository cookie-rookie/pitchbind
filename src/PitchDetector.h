#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

class PitchDetectorYIN
{
public:
    void prepare(double sampleRate, int blockSize, int minHz = 50, int maxHz = 1200)
    {
        sr = sampleRate;
        N = blockSize;
        if (N < 256) N = 256;
        yin.assign((size_t)N / 2, 0.0f);
        cumulative.assign((size_t)N / 2, 0.0f);
        minTau = std::max(2, (int)std::floor(sr / std::max(1, maxHz)));
        maxTau = std::min(N / 2 - 1, (int)std::ceil(sr / std::max(1, minHz)));
        threshold = 0.10f;
    }

    void setThreshold(float t) { threshold = t; }

    float estimate(const float* x, int n)
    {
        if (n < N || maxTau <= minTau) return -1.0f;
        std::fill(yin.begin(), yin.end(), 0.0f);
        const int half = N / 2;
        for (int tau = 1; tau < half; ++tau)
        {
            double sum = 0.0;
            for (int i = 0; i < half; ++i)
            {
                const double d = (double)x[i] - (double)x[i + tau];
                sum += d * d;
            }
            yin[(size_t)tau] = (float)sum;
        }
        cumulative[0] = 1.0f;
        double run = 0.0;
        for (int tau = 1; tau < half; ++tau)
        {
            run += yin[(size_t)tau];
            cumulative[(size_t)tau] = (run > 0.0) ? (float)(yin[(size_t)tau] * tau / run) : 1.0f;
        }
        int tau = -1;
        for (int t = minTau; t <= maxTau; ++t)
        {
            if (cumulative[(size_t)t] < threshold)
            {
                while (t + 1 < half && cumulative[(size_t)(t + 1)] < cumulative[(size_t)t]) ++t;
                tau = t;
                break;
            }
        }
        if (tau < 1) return -1.0f;
        const int t0 = std::max(1, tau - 1);
        const int t2 = std::min(tau + 1, half - 1);
        const float s0 = cumulative[(size_t)t0], s1 = cumulative[(size_t)tau], s2 = cumulative[(size_t)t2];
        const float denom = 2.0f * (s0 - 2.0f * s1 + s2);
        const float betterTau = (denom == 0.0f) ? (float)tau : (float)tau + (s0 - s2) / denom;
        return (betterTau > 0.0f) ? (float)(sr / betterTau) : -1.0f;
    }

private:
    double sr = 48000.0;
    int    N = 1024;
    int    minTau = 2, maxTau = 512;
    float  threshold = 0.10f;
    std::vector<float> yin;
    std::vector<float> cumulative;
};
