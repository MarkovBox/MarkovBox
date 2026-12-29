#include "operator.hpp"

#include <cmath>

namespace {
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kDefaultAttack = 0.005f;
constexpr float kDefaultDecay = 0.100f;
constexpr float kDefaultSustain = 0.7f;
constexpr float kDefaultRelease = 0.200f;
}

float Operator::table_[Operator::kTableSize + 1];
bool Operator::tableReady_ = false;

void Operator::Init(float sampleRate)
{
    sampleRate_ = sampleRate > 0.0f ? sampleRate : 48000.0f;
    ratio_ = 1.0f;
    fixedHz_ = 440.0f;
    useFixed_ = false;
    level_ = 1.0f;

    attack_ = kDefaultAttack;
    decay_ = kDefaultDecay;
    sustain_ = kDefaultSustain;
    release_ = kDefaultRelease;

    envelope_.Init(sampleRate_, 1);
    envelope_.SetAttackTime(attack_);
    envelope_.SetDecayTime(decay_);
    envelope_.SetSustainLevel(sustain_);
    envelope_.SetReleaseTime(release_);
    gate_ = false;

    EnsureTable();
    Reset();
}

void Operator::Reset()
{
    phase_ = 0.0f;
}

void Operator::NoteOn()
{
    gate_ = true;
    Reset();
    envelope_.Retrigger(false);
}

void Operator::NoteOff()
{
    gate_ = false;
}

bool Operator::IsEnvelopeRunning() const
{
    return gate_ || envelope_.IsRunning();
}

void Operator::SetAttack(float seconds)
{
    attack_ = seconds > 0.0f ? seconds : 0.0f;
    envelope_.SetAttackTime(attack_);
}

void Operator::SetDecay(float seconds)
{
    decay_ = seconds > 0.0f ? seconds : 0.0f;
    envelope_.SetDecayTime(decay_);
}

void Operator::SetSustain(float level)
{
    if(level < 0.0f)
        level = 0.0f;
    if(level > 1.0f)
        level = 1.0f;
    sustain_ = level;
    envelope_.SetSustainLevel(sustain_);
}

void Operator::SetRelease(float seconds)
{
    release_ = seconds > 0.0f ? seconds : 0.0f;
    envelope_.SetReleaseTime(release_);
}

float Operator::GetAttack() const
{
    return attack_;
}

float Operator::GetDecay() const
{
    return decay_;
}

float Operator::GetSustain() const
{
    return sustain_;
}

float Operator::GetRelease() const
{
    return release_;
}

void Operator::SetRatio(float ratio)
{
    ratio_ = ratio;
}

void Operator::SetFixedHz(float hz)
{
    fixedHz_ = hz;
}

void Operator::SetUseFixed(bool useFixed)
{
    useFixed_ = useFixed;
}

void Operator::SetLevel(float level)
{
    level_ = level;
}

float Operator::GetRatio() const
{
    return ratio_;
}

float Operator::GetFixedHz() const
{
    return fixedHz_;
}

bool Operator::GetUseFixed() const
{
    return useFixed_;
}

float Operator::GetLevel() const
{
    return level_;
}

float Operator::GetFrequency(float baseHz) const
{
    return useFixed_ ? fixedHz_ : baseHz * ratio_;
}

float Operator::Process(float baseHz, float phaseMod)
{
    EnsureTable();

    float env = envelope_.Process(gate_);
    phase_ += GetFrequency(baseHz) / sampleRate_;
    phase_ -= std::floor(phase_);

    return CalculateSine(phase_ * kTwoPi + phaseMod) * level_ * env;
}

float Operator::CalculateSine(float radians)
{
    EnsureTable();

    const float scale = static_cast<float>(kTableSize) / kTwoPi;
    const float scaled = radians * scale;
    const int index = static_cast<int>(std::floor(scaled));
    const float fraction = scaled - static_cast<float>(index);
    const unsigned int position = static_cast<unsigned int>(index) & static_cast<unsigned int>(kTableMask);

    // linear interpolation
    const float y0 = table_[position];
    const float y1 = table_[position + 1];

    return y0 + fraction * (y1 - y0);
}

void Operator::EnsureTable()
{
    if(tableReady_)
        return;

    const float interval = kTwoPi / static_cast<float>(kTableSize);
    for(int i = 0; i <= kTableSize; ++i)
        table_[i] = std::sin(static_cast<float>(i) * interval);

    tableReady_ = true;
}
