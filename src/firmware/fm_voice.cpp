#include "fm_voice.hpp"

const FMVoice::Algorithm FMVoice::kAlgorithms[] = {
    {{1, 1, 1, 0}, {{1}, {2}, {3}, {}}, {true, false, false, false}},
    {{1, 2, 0, 0}, {{1}, {2, 3}, {}, {}}, {true, false, false, false}},
    {{1, 0, 1, 0}, {{1}, {}, {3}, {}}, {true, false, true, false}},
    {{3, 0, 0, 0}, {{1, 2, 3}, {}, {}, {}}, {true, false, false, false}},
    {{0, 0, 0, 0}, {{}, {}, {}, {}}, {true, true, true, true}},
};

void FMVoice::Init(float sampleRate) {
  sampleRate_ = sampleRate > 0.0f ? sampleRate : 48000.0f;
  baseHz_ = 440.0f;
  volume_ = 1.0f;
  active_ = false;
  gate_ = false;

  for (int i = 0; i < kOperatorCount; ++i)
    operators_[i].Init(sampleRate_);
}

void FMVoice::NoteOn(float frequencyHz) {
  baseHz_ = frequencyHz > 0.0f ? frequencyHz : 0.0f;
  gate_ = true;

  for (int i = 0; i < kOperatorCount; ++i)
    operators_[i].NoteOn();

  active_ = true;
}

void FMVoice::NoteOff() {
  gate_ = false;

  for (int i = 0; i < kOperatorCount; ++i)
    operators_[i].NoteOff();
}

void FMVoice::SetVolume(float volume) { volume_ = volume; }

float FMVoice::GetVolume() const { return volume_; }

void FMVoice::SetAlgorithm(int index) {
  if (index < 0)
    index = 0;
  if (index >= kAlgorithmCount)
    index = kAlgorithmCount - 1;
  algorithm_ = static_cast<uint8_t>(index);
}

int FMVoice::GetAlgorithm() const { return algorithm_; }

int FMVoice::GetAlgorithmCount() { return kAlgorithmCount; }

Operator &FMVoice::GetOperator(int index) {
  if (index < 0)
    index = 0;
  if (index >= kOperatorCount)
    index = kOperatorCount - 1;
  return operators_[index];
}

float FMVoice::Process() {
  if (!active_)
    return 0.0f;

  float signal = 0.0f;
  float out_signal[kOperatorCount] = {0.0f};
  float final_out = 0.0f;
  const Algorithm& alg = kAlgorithms[algorithm_];

  for (int i = kOperatorCount - 1; i >= 0; i--) {

    float phaseMod = 0.0f;
    for (int mod = 0; mod < alg.modulatorCount[i]; mod++) {
      uint8_t src = alg.modulatorSource[i][mod];
      phaseMod += out_signal[src];
    }

    signal = operators_[i].Process(baseHz_, phaseMod);
    out_signal[i] += signal;

    if (alg.isCarrier[i]) {
      final_out += signal;
    }
  }

  bool anyEnvelopeRunning = false;
  for (int i = 0; i < kOperatorCount; ++i) {
    if (operators_[i].IsEnvelopeRunning())
      anyEnvelopeRunning = true;
  }

  if (!gate_ && !anyEnvelopeRunning)
    active_ = false;

  return final_out * volume_;
}
