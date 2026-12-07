#include "wav_writer.hpp"
#include <algorithm>
#include <fstream>

void WriteWav(const char* path, const std::vector<float>& samples, uint32_t sampleRate)
{
    const uint32_t dataSize = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
    const uint32_t fileSize = 36 + dataSize;
    const uint32_t formatSize = 16;
    const uint16_t pcm = 1;
    const uint16_t channels = 2;
    const uint32_t bitsPerSample = 16;
    const uint32_t byteRate = (sampleRate * channels * bitsPerSample) / 8;
    const uint32_t blockAlign = (channels * bitsPerSample) / 8;

    std::ofstream out(path, std::ios::binary);

    // RIFF header
    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&fileSize), 4);
    out.write("WAVE", 4);

    // Format chunk
    out.write("fmt ", 4);
    out.write(reinterpret_cast<const char*>(&formatSize), 4);
    out.write(reinterpret_cast<const char*>(&pcm), 2);
    out.write(reinterpret_cast<const char*>(&channels), 2);
    out.write(reinterpret_cast<const char*>(&sampleRate), 4);
    out.write(reinterpret_cast<const char*>(&byteRate), 4);
    out.write(reinterpret_cast<const char*>(&blockAlign), 2);
    out.write(reinterpret_cast<const char*>(&bitsPerSample), 2);

    // Data chunk
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&dataSize), 4);

    for(float sample : samples)
    {
        const float clipped = std::min(1.0f, std::max(sample, -1.0f));
        const int16_t pcmSample = static_cast<int16_t>(clipped * 32767.0f);
        out.write(reinterpret_cast<const char*>(&pcmSample), 2);
    }
}
