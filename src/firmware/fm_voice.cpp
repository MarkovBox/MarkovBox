#include "fm_voice.hpp"

void FMVoice::Init(float sampleRate)
{
    sampleRate_ = sampleRate > 0.0f ? sampleRate : 48000.0f;
    baseHz_ = 440.0f;
    volume_ = 1.0f;
    active_ = false;
    gate_ = false;

    for(int i = 0; i < kOperatorCount; ++i)
        operators_[i].Init(sampleRate_);
}

void FMVoice::NoteOn(float frequencyHz)
{
    baseHz_ = frequencyHz > 0.0f ? frequencyHz : 0.0f;
    gate_ = true;

    for(int i = 0; i < kOperatorCount; ++i)
        operators_[i].NoteOn();

    active_ = true;
}

void FMVoice::NoteOff()
{
    gate_ = false;

    for(int i = 0; i < kOperatorCount; ++i)
        operators_[i].NoteOff();
}

void FMVoice::SetVolume(float volume)
{
    volume_ = volume;
}

float FMVoice::GetVolume() const
{
    return volume_;
}

Operator& FMVoice::GetOperator(int index)
{
    if(index < 0)
       index = 0;
    if(index >= kOperatorCount)
        index = kOperatorCount - 1;
    return operators_[index];
}

float FMVoice::Process()
{
    if(!active_)
        return 0.0f;

    // Temporary chain Op4 -> Op3 -> Op2 -> Op1
    float phaseMod = 0.0f;
    float signal = 0.0f;

    for(int i = kOperatorCount - 1; i >= 0; --i)
    {
        signal = operators_[i].Process(baseHz_, phaseMod);
        phaseMod = signal;
    }

    bool anyEnvelopeRunning = false;
    for(int i = 0; i < kOperatorCount; ++i)
    {
        if(operators_[i].IsEnvelopeRunning())
            anyEnvelopeRunning = true;
    }

    if(!gate_ && !anyEnvelopeRunning)
        active_ = false;

    return signal * volume_;
}
