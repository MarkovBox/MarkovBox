#include "daisy_seed.h"
#include "fm_voice.hpp"
#include "hid/switch.h"
#include <cmath>

using namespace daisy;

namespace {
constexpr float kAttackMax = 10.0f;
constexpr float kDecayMax = 10.0f;
constexpr float kReleaseMax = 10.0f;
constexpr uint16_t kPotDeadband = 100;
constexpr uint16_t kNumPots = 6;
}

DaisySeed hw;
FMVoice voice;
Switch operator_button;
Switch note_button;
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
  adc_cfg[4].InitSingle(seed::A4);
  adc_cfg[5].InitSingle(seed::A5);
  hw.adc.Init(adc_cfg, kNumPots);
  hw.adc.Start();

  note_button.Init(seed::D21);
  operator_button.Init(seed::D22);

  led0.Init(seed::D13, GPIO::Mode::OUTPUT);
  led1.Init(seed::D14, GPIO::Mode::OUTPUT);

  hw.StartAudio(AudioCallback);

  int selected_operator = 0;
  uint16_t last_raw[kNumPots];
  for (int i = 0; i < kNumPots; ++i)
    last_raw[i] = hw.adc.Get(i);

  voice.GetOperator(0).SetRatio(1.0);
  voice.GetOperator(0).SetLevel(0.5);

  voice.GetOperator(1).SetRatio(2.0);
  voice.GetOperator(1).SetLevel(0.75);

  voice.GetOperator(2).SetRatio(3.0);
  voice.GetOperator(2).SetLevel(0.5);

  voice.GetOperator(3).SetRatio(1.0);
  voice.GetOperator(3).SetLevel(0.25);

  while (1) {
    note_button.Debounce();
    operator_button.Debounce();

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
      case 4:
        op.SetRatio(0.5f +n*9.5f);
        break;
      case 5:
        op.SetLevel(n);
        break;
      }
    }

    System::Delay(1);
  }
}
