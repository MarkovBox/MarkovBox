#include "fm_voice.hpp"
#include "wav_writer.hpp"

#include <cstdint>
#include <vector>

int main()
{
    const uint32_t sampleRate = 48000;
    const uint32_t frames = sampleRate * 5;

    FMVoice voice;
    voice.Init(static_cast<float>(sampleRate));
    voice.SetVolume(0.5f);

    voice.GetOperator(0).SetRatio(1.0f);
    voice.GetOperator(0).SetLevel(0.5f);
    voice.GetOperator(1).SetRatio(2.0f);
    voice.GetOperator(1).SetLevel(0.75f);
    voice.GetOperator(2).SetRatio(3.0f);
    voice.GetOperator(2).SetLevel(0.5f);
    voice.GetOperator(3).SetRatio(1.0f);
    voice.GetOperator(3).SetLevel(0.25f);
    voice.NoteOn(440.0f);

    std::vector<float> output;
    output.reserve(frames * 2);

    for(uint32_t i = 0; i < frames; ++i)
    {
        const float sample = voice.Process();
        output.push_back(sample);
        output.push_back(sample);
    }

    WriteWav("output.wav", output, sampleRate);
    return 0;
}
