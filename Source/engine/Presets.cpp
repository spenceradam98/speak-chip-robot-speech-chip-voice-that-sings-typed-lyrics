#include "Presets.h"

namespace sc
{
const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = {
        { "Chip Talk", "The 8-bit speech chip, straight.", {} },
        { "Four Bit Funk", "4-bit, stepped pitch, quick glides: the crunchiest voice.",
          { { Mode, 2 }, { ChipPitch, 1 }, { Glide, 40 }, { GlideMode, 1 }, { Tone, 0.7f }, { Buzz, 0.7f } } },
        { "Glide Lead", "Clean voice, long legato glides and a slow vibrato for lead lines.",
          { { Mode, 0 }, { Glide, 180 }, { VibDepth, 30 }, { VibRate, 5 }, { VibDelay, 350 }, { Tone, 0.85f }, { Release, 200 } } },
        { "Robo Choir", "Four-voice chords from the clean voice, soft attack, dark formants.",
          { { Mode, 0 }, { Voices, 1 }, { Formant, -2 }, { Attack, 60 }, { Release, 400 }, { Breath, 0.3f }, { VibDepth, 20 }, { Output, -3 } } },
        { "Toy Box", "A slowed-down 4-bit chip with small-toy formants.",
          { { Mode, 2 }, { ChipClock, 0.75f }, { Formant, 5 }, { Tone, 0.6f } } },
        { "Deep Unit", "8-bit with big low formants, for bass-voice hooks.",
          { { Formant, -6 }, { Buzz, 0.8f }, { Glide, 60 }, { Tone, 0.65f } } },
        { "Whisper Chip", "No buzz, lots of breath: a hissing machine whisper.",
          { { Buzz, 0.0f }, { Breath, 1.0f }, { Tone, 0.9f }, { Output, 3 } } },
        { "Funk Robot", "8-bit, a full octave of bend and glides on every note.",
          { { BendRange, 12 }, { GlideMode, 1 }, { Glide, 50 }, { Consonants, 0.7f }, { Buzz, 0.65f } } },
    };
    return list;
}

std::array<float, NumParams> presetValues (const Preset& p)
{
    std::array<float, NumParams> v {};
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = d[i].def;
    for (const auto& kv : p.values) v[(size_t) kv.first] = kv.second;
    return v;
}

const std::vector<DemoLyric>& demoLyrics()
{
    static const std::vector<DemoLyric> list = {
        { "I Am A Robot", "I am a robot\nI sing for you\nmy circuits glow\nin electric blue" },
        { "Turn It Up", "turn it up\nturn it up\nlet the machine\nmove your feet" },
        { "Counting", "one two three four\nfive six seven eight\n808 + + +" },
        { "Hello World", "hello world\nthis is your computer speaking\nplease stand by" },
        { "Night Drive", "neon lights + on the street\ndigital heart + skips a beat" },
        { "Ooh Ah", "ooh + ah + ooh + ah +\nla la la la" },
    };
    return list;
}
} // namespace sc
