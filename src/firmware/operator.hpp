#pragma once

#include "Control/adsr.h"

class Operator {
public:
    void Init(float sampleRate);
    void Reset();

    void NoteOn();
    void NoteOff();
    bool IsEnvelopeRunning() const;

    void SetAttack(float seconds);
    void SetDecay(float seconds);
    void SetSustain(float level);
    void SetRelease(float seconds);

    float GetAttack() const;
    float GetDecay() const;
    float GetSustain() const;
    float GetRelease() const;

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

    daisysp::Adsr envelope_;
    bool gate_ = false;
    float attack_ = 0.005f;
    float decay_ = 0.100f;
    float sustain_ = 0.7f;
    float release_ = 0.200f;

    float sampleRate_ = 48000.0f;
    float ratio_ = 1.0f;
    float fixedHz_ = 440.0f;
    bool useFixed_ = false;
    float level_ = 1.0f;
    float phase_ = 0.0f;
};
