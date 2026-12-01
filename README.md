# Speak Chip (working name)

A robot voice synth that sings the words you type, like an old speech chip. Type lyrics, play
notes, and each note sings the next syllable: the consonants before the vowel play at the start
of the note, the vowel holds for as long as you hold the key, and the consonants after it play
when you let go. Consonants shrink to fit fast notes, and legato notes glide from one syllable
into the next.

- **Three voice modes:** Clean (full rate), 8-bit (10 kHz, 8-bit DAC, interpolated 10 ms frames)
  and 4-bit (8 kHz, 4-bit DAC, stepped 12.5 ms frames, coarse formants). Chip Clock slows or
  speeds the chip, and Chip Pitch can lock the pitch to whole-sample periods like the old chips.
- **Words:** a built-in dictionary of about 880 words, letter-to-sound rules for everything else,
  and a phoneme editor. Click any word to see how it is said and change it; your versions go into
  a user dictionary that every session shares, and the words a song needs are saved with the session.
- **Playing:** mono with legato glides (or glides on every note), poly chords where every note of a
  chord sings the same syllable, pitch bend up to 24 semitones, mod-wheel vibrato, sustain pedal.
  Keyswitches: C0 (MIDI 12) back to the start, D0 (14) sing the last syllable again, E0 (16) next line.
- 8 factory presets, user presets, 6 demo lyrics and four UI themes. See `docs/DESIGN.md`.

![Themes](docs/screenshots/themes.png)

Demo: `docs/demo.mp3` (one riff on "I am a robot" in Chip Talk, Four Bit Funk, Glide Lead and Deep Unit).

## Lyric syntax

```
I am a robot          each line is a line; each note sings the next syllable
{HH EH . L OW}        phonemes spelled out (ARPAbet); '.' splits syllables
go + +                '+' holds the last vowel for another note (a melisma)
808                   digits are sung one by one ("eight oh eight")
```

## Build

CI (`.github/workflows/build.yml`) builds universal macOS (11+) VST3 + AU + standalone and Windows x64 VST3 + standalone. It runs the engine tests and makes a `.pkg` and a `Setup.exe`, and on a `v*` tag publishes both to a GitHub Release.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release            # fetches JUCE 8.0.4
# or: cmake -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build                                # engine tests
```

macOS builds target macOS 11+ universal (Intel + Apple Silicon). No AVX2 or other `-march` flags are used: the DSP is scalar C++. Windows builds use the static runtime.

Layout: `Source/engine` is plain C++ with no JUCE (phonemes, dictionary, letter-to-sound rules, syllables, the formant voice, the engine, presets), with tests in `tests/`. `Source/plugin` is the JUCE wrapper, the editor and the themes. `tools/Snapshot.cpp` (`-DSPEAKCHIP_BUILD_SNAPSHOT=ON`) renders the screenshots and the demo and smoke-tests the processor and the built VST3.

User presets are `.scpreset` files and the user dictionary is `user-dictionary.txt` (one `WORD PHONEMES` line per word), both in `~/Library/Application Support/Speak Chip` (macOS) or `%APPDATA%\Speak Chip` (Windows).
