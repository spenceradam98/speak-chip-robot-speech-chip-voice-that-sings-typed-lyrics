// Factory presets (parameter sets) and demo lyrics. Lyrics are kept apart from presets so
// changing the sound never throws away what you typed.
#pragma once

#include "Params.h"
#include <array>
#include <utility>
#include <vector>

namespace sc
{
struct Preset
{
    const char* name;
    const char* description;
    std::vector<std::pair<int, float>> values;   // parameters that differ from the defaults
};

const std::vector<Preset>& factoryPresets();
std::array<float, NumParams> presetValues (const Preset&);

struct DemoLyric { const char* name; const char* text; };
const std::vector<DemoLyric>& demoLyrics();
} // namespace sc
