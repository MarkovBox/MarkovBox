#pragma once

#include <cstdint>
#include <vector>

void WriteWav(const char* path,
              const std::vector<float>& samples,
              uint32_t sampleRate);
