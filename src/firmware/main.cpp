#include "daisy_seed.h"
#include "fm_voice.hpp"
#include "hid/encoder.h"
#include "hid/switch.h"
#include <cmath>

using namespace daisy;

namespace {
constexpr float kAttackMax = 10.0f;
constexpr float kDecayMax = 10.0f;
constexpr float kReleaseMax = 10.0f;
constexpr uint16_t kPotDeadband = 100;
constexpr uint16_t kNumPots = 4;

const float kFmRatios[] = {0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f,  3.5f,
                           4.0f, 5.0f, 6.0f, 7.0f, 1.414f, 2.718f, 3.141f};
constexpr int kNumRatios = 14;
const float kFmLevels[] = {0.0f, 0.1f, 0.25f, 0.5f, 0.75f, 1.0f,
                           1.5f, 2.0f, 2.5f, 3.0f, 4.0f};
constexpr int kNumLevels = 11;

constexpr int kNumOperators = 4;
}

DaisySeed hw;
FMVoice voice;
Switch operator_button;
Switch note_button;
Encoder ratio_encoder;
Encoder level_encoder;
GPIO led0, led1;

void AudioCallback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out,
                   size_t size) {
  for (size_t i = 0; i < size; i++) {
    float sig = voice.Process();
    out[0][i] = sig;
    out[1][i] = sig;
  }
}

int main(void) {
  hw.Init();
  hw.SetAudioBlockSize(4);

  voice.Init(hw.AudioSampleRate());
  voice.SetVolume(1);

  // Attack, Decay, Sustain, Release
  AdcChannelConfig adc_cfg[kNumPots];
  adc_cfg[0].InitSingle(seed::A0);
  adc_cfg[1].InitSingle(seed::A1);
  adc_cfg[2].InitSingle(seed::A2);
  adc_cfg[3].InitSingle(seed::A3);
  hw.adc.Init(adc_cfg, kNumPots);
  hw.adc.Start();

  note_button.Init(seed::D21);
  operator_button.Init(seed::D22);

  ratio_encoder.Init(seed::D23, seed::D24, Pin());
  level_encoder.Init(seed::D25, seed::D26, Pin());

  led0.Init(seed::D13, GPIO::Mode::OUTPUT);
  led1.Init(seed::D14, GPIO::Mode::OUTPUT);

  hw.StartAudio(AudioCallback);

  int selected_operator = 0;
  int ratio_index[kNumOperators] = {1, 3, 5, 1};
  int level_index[kNumOperators] = {3, 4, 3, 2};
  uint16_t last_raw[kNumPots];
  for (int i = 0; i < kNumPots; ++i)
    last_raw[i] = hw.adc.Get(i);

  for (int i = 0; i < kNumOperators; ++i) {
    voice.GetOperator(i).SetRatio(kFmRatios[ratio_index[i]]);
    voice.GetOperator(i).SetLevel(kFmLevels[level_index[i]]);
  }

  while (1) {
    note_button.Debounce();
    operator_button.Debounce();
    ratio_encoder.Debounce();
    level_encoder.Debounce();

    if (operator_button.RisingEdge()) {
      selected_operator = (selected_operator + 1) % 4;
      for (int i = 0; i < kNumPots; ++i)
        last_raw[i] = hw.adc.Get(i);

      // binary led
      bool led0_state = selected_operator % 2;
      bool led1_state = selected_operator / 2;
      led0.Write(led0_state);
      led1.Write(led1_state);
    }

    hw.SetLed(note_button.Pressed());
    if (note_button.RisingEdge())
      voice.NoteOn(480.0f);
    else if (note_button.FallingEdge())
      voice.NoteOff();

    Operator &op = voice.GetOperator(selected_operator);

    int ratio_step = ratio_encoder.Increment();
    if (ratio_step != 0) {
      int idx = ratio_index[selected_operator] + ratio_step;
      idx = idx < 0 ? 0 : idx;
      idx = idx > kNumRatios ? kNumRatios - 1 : idx;
      ratio_index[selected_operator] = idx;
      op.SetRatio(kFmRatios[idx]);
    }

    int level_step = ratio_encoder.Increment();
    if (ratio_step != 0) {
      int idx = level_index[selected_operator] + level_step;
      idx = idx < 0 ? 0 : idx;
      idx = idx > kNumRatios ? kNumRatios - 1 : idx;
      level_index[selected_operator] = idx;
      op.SetRatio(kFmRatios[idx]);
    }

    for (int i = 0; i < kNumPots; ++i) {
      uint16_t raw = hw.adc.Get(i);
      int diff = static_cast<int>(raw) - static_cast<int>(last_raw[i]);
      if (diff < 0)
        diff = -diff;
      if (diff <= kPotDeadband)
        continue;

      last_raw[i] = raw;

      float n = static_cast<float>(raw) / 65535.0f;
      float curve = n * n * n * n;

      switch (i) {
      case 0:
        op.SetAttack(0.001f + curve * (kAttackMax - 0.001f));
        break;
      case 1:
        op.SetDecay(0.001f + curve * (kDecayMax - 0.001f));
        break;
      case 2:
        op.SetSustain(n);
        break;
      case 3:
        op.SetRelease(0.001f + curve * (kReleaseMax - 0.001f));
        break;
      }
    }

    System::Delay(1);
  }
}
