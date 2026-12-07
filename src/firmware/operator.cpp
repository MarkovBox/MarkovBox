#include "operator.hpp"

#include <cmath>

namespace {
constexpr float kTwoPi = 6.28318530717958647692f;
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
    EnsureTable();
    Reset();
}

void Operator::Reset()
{
    phase_ = 0.0f;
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

    phase_ += GetFrequency(baseHz) / sampleRate_;
    phase_ -= std::floor(phase_);

    return CalculateSine(phase_ * kTwoPi + phaseMod) * level_;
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
