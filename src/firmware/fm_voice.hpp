#pragma once

#include "operator.hpp"

class FMVoice {
public:
    void Init(float sampleRate);
    void NoteOn(float frequencyHz);
    void NoteOff();

    void SetVolume(float volume);
    float GetVolume() const;

    Operator& GetOperator(int index);

    float Process();

private:
    static const int kOperatorCount = 4;

    Operator operators_[kOperatorCount];
    float sampleRate_ = 48000.0f;
    float baseHz_ = 440.0f;
    float volume_ = 1.0f;
    bool active_ = false;
    bool gate_ = false;
};
