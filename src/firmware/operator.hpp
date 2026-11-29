#pragma once

class Operator {
public:
    void Init(float sampleRate);
    void Reset();

    void SetRatio(float ratio);
    void SetFixedHz(float hz);
    void SetUseFixed(bool useFixed);
    void SetLevel(float level);

    float GetRatio() const;
    float GetFixedHz() const;
    bool GetUseFixed() const;
    float GetLevel() const;
    float GetFrequency(float baseHz) const;

    // phaseMod is in radians
    float Process(float baseHz, float phaseMod = 0.0f);

    static float CalculateSine(float radians);

private:
    static const int kTableSize = 4096;
    static const int kTableMask = kTableSize - 1;

    static float table_[kTableSize + 1];
    static bool tableReady_;

    static void EnsureTable();

    float sampleRate_ = 48000.0f;
    float ratio_ = 1.0f;
    float fixedHz_ = 440.0f;
    bool useFixed_ = false;
    float level_ = 1.0f;
    float phase_ = 0.0f;
};
