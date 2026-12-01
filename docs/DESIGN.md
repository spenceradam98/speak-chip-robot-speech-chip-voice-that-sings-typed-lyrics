# Speak Chip (working name): design

Robot voice synth that sings typed words. JUCE 8 + CMake. VST3 + AU + Standalone instrument.
macOS 11+ universal (scalar C++, no `-march`) and Windows x64 (static CRT).

## Signal flow

```
lyrics --> words --> phonemes (user dict > built-in dict > letter rules) --> syllables
                                                                               |
MIDI note --> next syllable --> voice: onset consonants -> held vowel -> (note-off) off-glide + coda
                                         |
              glottal source + aspiration --> F1 -> F2 -> F3 (-> F4) --+--> chip DAC (8/4-bit, sample-and-hold) --> tone --> output
              noise --> frication band-pass -------------------------- +
```

## Words to syllables (Source/engine/Lyrics.cpp, Dictionary.cpp, LetterRules.cpp)

- **Lookup order:** the user dictionary (written by the phoneme editor), then the built-in dictionary
  (about 880 words, ARPAbet, plus derived -s, -es, -ed, -ing, -in', -ly and -er forms with the right
  S/Z/IH Z and T/D/IH D endings), then letter-to-sound rules.
- **Rules:** the NRL rule set (Elovitz et al., 1976) in ARPAbet: `left [match] right = phonemes`, with
  the classic context symbols (`#` vowels, `^` one consonant, `:` any consonants, `+` front vowel, `%` suffix...).
- **Syllables:** one per vowel. Consonants between vowels go to the next syllable as the longest legal
  English onset (`S P R`, `T R`, `B L`...); NG never starts one. Vowel-less words (hmm, shh) sustain their
  last sonorant or fricative. `{...}` spells phonemes directly, with `.` for explicit syllable breaks.
- **Digits** are sung one at a time. `+` is a melisma: the next note holds the same vowel.

## Voice (Source/engine/Voice.cpp)

- **Source:** in Clean, a KLGLOTT88-style glottal flow derivative (open quotient 0.72 down to 0.40 with Buzz)
  with a polyBLEP-corrected closure, through a spectral-tilt low-pass. In the chip modes, a short damped
  pulse per pitch period plus a square component (Buzz), and a 15-bit LFSR for the noise.
- **Filters:** Klatt cascade resonators for F1-F3 (and a fixed F4 at 3.5 kHz in Clean) carry voicing and
  aspiration; frication goes through its own band-pass in parallel. Voiced fricatives pulse with the glottis.
- **Phonemes** (Source/engine/Phonemes.cpp): formant targets after Peterson & Barney and Klatt (1980). Stops are
  a closure (silent, or a voice bar for B D G) at the place's F2 locus, a burst, and for P T K an aspiration
  through the next vowel's formants. Affricates are a closure, a burst and a fricative. HH takes the next
  vowel's formants. Diphthongs hold their first target and glide to the second at note-off.
- **Movement:** every state has its own formant and level time constants (25-30 ms for vowels, 4 ms for
  closures, under 1 ms for bursts); parameters update every ~1/6000 s.
- **Chip modes:** the voice runs at 10 kHz (8-bit) or 8 kHz (4-bit) times Chip Clock. Parameters are latched
  into frames like the LPC and formant chips: 10 ms frames interpolated, formants quantised to 24 steps per
  octave and levels to 32 (8-bit); 12.5 ms frames stepped, 6 steps per octave, 8 levels (4-bit). Levels take
  the frame's peak so short bursts survive. The summed voices go through an 8-bit or 4-bit DAC and are held
  (sample-and-hold) to the host rate, so the images of the old chips are there too; Tone tames them.
  Chip Pitch = Stepped rounds the pitch period to whole chip samples (A5 comes out as 909 Hz at 10 kHz).

## Timing (Source/engine/Engine.cpp)

- Every note-on takes the next syllable. Notes within 30 ms of each other share one (chords).
- **Fit to Notes:** the engine tracks the length of recent notes (note-on to note-off, or to the next legato
  note). A syllable's consonants (onset + coda, at their nominal lengths times Consonants) may take at most
  45% of that; if they would take more, they are shortened, down to a quarter. The vowel gets the rest.
- **Legato (mono):** a note played while another is held moves straight from the vowel through the old coda and
  the new onset into the new vowel, and the pitch glides (exponential, Glide ms). Releasing the top key glides back
  to the one still held without starting a new syllable. Glide Mode = Always glides between separate notes too.
- **Lyric cursor:** loops (Loop Lyrics) or holds on the last syllable; restarts when the host starts playing
  (Restart on Play), from the RESTART / AGAIN / NEXT LINE buttons or the keyswitches C0 / D0 / E0 (MIDI 12/14/16;
  notes below 24 never sing).

## Plugin

- Parameters come from one table (`Params.h`) that drives the engine, the host parameters, the presets and the editor.
- The editor: lyric box (re-parsed 200 ms after typing stops), a display of the word and syllable being sung and what
  is next, the words as chips coloured by where their pronunciation came from (built-in, spelling rules, yours),
  a phoneme editor (type or click the 39 phonemes, SET saves the word, RESET forgets it), 22 controls in four
  groups and a keyboard from C0 (so the keyswitches are playable).
- Saved state: parameters, preset name, theme, UI scale, the lyrics, and the user-dictionary words the lyric uses,
  so a session opens the same on a computer without your dictionary.

## Tests

`tests/EngineTests.cpp` (149 checks): parameter table; dictionary, suffixes and rules; syllable counts and onsets;
lyric syntax; F2 of IY vs AA and F1 of UW from a DFT of the sung vowel; pitch accuracy; 8-bit and 4-bit DAC level
counts and hold rate; stepped chip pitch; one syllable per note with looping; coda burst at note-off; chords share
a syllable; keyswitches; loop off; melisma; host-play restart; legato glide through the middle; pitch bend; fitted
consonants on fast vs slow notes; every preset finite and silent after release; sustain pedal; CPU (six voices,
10 s of audio in about 0.1 s). `tools/Snapshot.cpp` adds the plugin-level checks: state round trip with the lyric
and a user word, the phoneme editor, presets, and loading the built VST3 like a host.
