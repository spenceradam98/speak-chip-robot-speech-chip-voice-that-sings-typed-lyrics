// Text to syllables. Each word is looked up in the user dictionary, then the built-in
// dictionary, then spelled out by letter-to-sound rules. Its phonemes are split into
// syllables (one vowel each, consonants shared by maximal onset), and every note sung
// takes the next syllable.
//
// Lyric syntax:
//   words separated by spaces; punctuation is ignored; each line of text is a line
//   {HH EH . L OW}   explicit phonemes, '.' marks syllable breaks (else automatic)
//   +                melisma: the next note keeps singing the previous vowel
#pragma once

#include "Phonemes.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace sc
{
enum class Source : uint8_t { User, Dictionary, Rules, Explicit };

struct Syllable
{
    std::vector<Ph> onset;
    Ph nucleus = AH;
    std::vector<Ph> coda;
    int word = -1;
    int line = 0;
    bool melisma = false;   // a '+': hold the previous vowel, no new consonants
};

struct Word
{
    std::string text;       // as typed (without punctuation)
    std::string key;        // upper-case lookup key ("" for explicit and '+')
    std::vector<Ph> phonemes;
    Source source = Source::Rules;
    int line = 0;
    int firstSyllable = 0, numSyllables = 0;
    int charStart = 0, charEnd = 0;   // byte range in the lyric text
};

struct Lyric
{
    std::string text;
    std::vector<Word> words;
    std::vector<Syllable> syllables;
    int numLines = 0;
    int firstSyllableOfLine (int line) const;   // -1 if the line has none
};

using UserDictionary = std::map<std::string, std::vector<Ph>>;   // upper-case word -> phonemes

// The built-in dictionary (about 900 words). Empty vector if absent.
const std::vector<Ph>* builtinLookup (const std::string& upperWord);
int builtinSize();

// Letter-to-sound rules (after Elovitz et al., NRL 1976), for words not in a dictionary.
std::vector<Ph> letterToSound (const std::string& upperWord);

// The pronunciation the lyric would use for one word, and where it came from.
std::vector<Ph> pronounce (const std::string& word, const UserDictionary&, Source* source = nullptr);

// Splits a word's phonemes into syllables. breaks (optional) are explicit split points
// (phoneme indices where a new syllable starts).
std::vector<Syllable> syllabify (const std::vector<Ph>&, const std::vector<int>* breaks = nullptr);

std::shared_ptr<Lyric> parseLyric (const std::string& text, const UserDictionary&);

std::string upperKey (const std::string& word);   // letters and apostrophes, upper case
} // namespace sc
