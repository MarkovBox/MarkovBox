#pragma once

#include "operator.hpp"
#include <cstdint>

class FMVoice {
public:
  void Init(float sampleRate);
  void NoteOn(float frequencyHz);
  void NoteOff();

  void SetVolume(float volume);
  float GetVolume() const;

  Operator &GetOperator(int index);

  void SetAlgorithm(int index);
  int GetAlgorithm() const;
  static int GetAlgorithmCount();

  float Process();

private:
  static const int kOperatorCount = 4;
  static const int kModCount = 3;
  static const int kAlgorithmCount = 5;

  struct Algorithm {
		uint8_t modulatorCount[kOperatorCount];
		uint8_t modulatorSource[kOperatorCount][kModCount];
		bool isCarrier[kOperatorCount];
  };

  static const Algorithm kAlgorithms[];

  Operator operators_[kOperatorCount];
  uint8_t algorithm_ = 3;
  float sampleRate_ = 48000.0f;
  float baseHz_ = 440.0f;
  float volume_ = 1.0f;
  bool active_ = false;
  bool gate_ = false;
};
