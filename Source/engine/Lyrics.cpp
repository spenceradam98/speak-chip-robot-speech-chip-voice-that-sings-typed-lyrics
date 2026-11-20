#include "Lyrics.h"

#include <algorithm>
#include <cctype>

namespace sc
{
int Lyric::firstSyllableOfLine (int line) const
{
    for (size_t i = 0; i < syllables.size(); ++i)
        if (syllables[i].line >= line) return (int) i;
    return -1;
}

std::string upperKey (const std::string& word)
{
    std::string k;
    for (char c : word)
        if (std::isalpha ((unsigned char) c) || c == '\'') k += (char) std::toupper ((unsigned char) c);
    while (! k.empty() && k.front() == '\'') k.erase (k.begin());
    while (! k.empty() && k.back() == '\'' && (k.size() < 3 || k.compare (k.size() - 3, 3, "IN'") != 0)) k.pop_back();
    return k;
}

std::vector<Ph> pronounce (const std::string& word, const UserDictionary& user, Source* source)
{
    const auto key = upperKey (word);
    if (key.empty()) { if (source) *source = Source::Rules; return {}; }
    if (auto it = user.find (key); it != user.end() && ! it->second.empty())
    {
        if (source) *source = Source::User;
        return it->second;
    }
    if (auto* d = builtinLookup (key))
    {
        if (source) *source = Source::Dictionary;
        return *d;
    }
    if (source) *source = Source::Rules;
    auto ph = letterToSound (key);
    if (ph.empty()) ph = { AH };
    return ph;
}

namespace
{
// consonant pairs that can start an English syllable
bool legalOnset2 (Ph a, Ph b)
{
    if (a == S && (b == P || b == T || b == K || b == M || b == N || b == L || b == W || b == F)) return true;
    if ((b == R || b == L) && (a == P || a == B || a == K || a == G || a == F)) return true;
    if (b == R && (a == T || a == D || a == TH || a == SH)) return true;
    if (b == W && (a == T || a == D || a == K || a == G || a == S || a == TH)) return true;
    if (b == Y && (a == P || a == B || a == K || a == F || a == M || a == V || a == HH)) return true;
    return false;
}
bool legalOnset3 (Ph a, Ph b, Ph c)
{
    return a == S && (b == P || b == T || b == K) && (c == R || c == L || c == W || c == Y);
}
} // namespace

std::vector<Syllable> syllabify (const std::vector<Ph>& ph, const std::vector<int>* breaks)
{
    std::vector<Syllable> out;
    if (ph.empty()) return out;
    const int n = (int) ph.size();

    if (breaks != nullptr && ! breaks->empty())
    {
        // explicit pieces: syllabify each one as a single syllable
        std::vector<int> cuts = *breaks;
        cuts.insert (cuts.begin(), 0);
        cuts.push_back (n);
        for (size_t i = 0; i + 1 < cuts.size(); ++i)
        {
            std::vector<Ph> piece (ph.begin() + cuts[i], ph.begin() + cuts[i + 1]);
            if (piece.empty()) continue;
            auto s = syllabify (piece, nullptr);
            // merge to one syllable: the first nucleus wins, everything else goes to onset/coda
            Syllable m;
            int nuc = -1;
            for (int k = 0; k < (int) piece.size(); ++k) if (isVowel (piece[(size_t) k])) { nuc = k; break; }
            if (nuc < 0) { m = s.empty() ? Syllable{} : s.front(); if (s.empty()) m.nucleus = piece.front(); }
            else
            {
                m.onset.assign (piece.begin(), piece.begin() + nuc);
                m.nucleus = piece[(size_t) nuc];
                m.coda.assign (piece.begin() + nuc + 1, piece.end());
            }
            out.push_back (m);
        }
        return out;
    }

    std::vector<int> nuclei;
    for (int i = 0; i < n; ++i) if (isVowel (ph[(size_t) i])) nuclei.push_back (i);
    if (nuclei.empty())
    {
        // no vowel (hmm, shh, psst): the last sonorant or fricative sustains
        int nuc = -1;
        for (int i = n - 1; i >= 0; --i) if (canBeNucleus (ph[(size_t) i])) { nuc = i; break; }
        Syllable s;
        if (nuc < 0)
        {
            s.onset = ph;
            s.nucleus = AH;
        }
        else
        {
            s.onset.assign (ph.begin(), ph.begin() + nuc);
            s.nucleus = ph[(size_t) nuc];
            s.coda.assign (ph.begin() + nuc + 1, ph.end());
        }
        out.push_back (s);
        return out;
    }

    // where each syllable starts: the onset of syllable k begins somewhere between nuclei k-1 and k
    std::vector<int> start (nuclei.size(), 0);
    for (size_t k = 1; k < nuclei.size(); ++k)
    {
        const int a = nuclei[k - 1] + 1, b = nuclei[k];   // consonants in [a, b)
        const int m = b - a;
        int onsetLen = 0;
        if (m >= 1) onsetLen = 1;
        if (m >= 2 && legalOnset2 (ph[(size_t) b - 2], ph[(size_t) b - 1])) onsetLen = 2;
        if (m >= 3 && onsetLen == 2 && legalOnset3 (ph[(size_t) b - 3], ph[(size_t) b - 2], ph[(size_t) b - 1])) onsetLen = 3;
        // NG never starts a syllable
        if (onsetLen >= 1 && ph[(size_t) (b - onsetLen)] == NG) --onsetLen;
        start[k] = b - onsetLen;
    }
    for (size_t k = 0; k < nuclei.size(); ++k)
    {
        Syllable s;
        const int from = start[k];
        const int to = k + 1 < nuclei.size() ? start[k + 1] : n;
        s.onset.assign (ph.begin() + from, ph.begin() + nuclei[k]);
        s.nucleus = ph[(size_t) nuclei[k]];
        s.coda.assign (ph.begin() + nuclei[k] + 1, ph.begin() + to);
        out.push_back (s);
    }
    return out;
}

std::shared_ptr<Lyric> parseLyric (const std::string& text, const UserDictionary& user)
{
    auto lyric = std::make_shared<Lyric>();
    lyric->text = text;
    int line = 0;
    bool lineHasWords = false;
    size_t i = 0;
    const size_t n = text.size();
    auto addSyllables = [&] (Word& w, std::vector<Syllable> syl) {
        w.firstSyllable = (int) lyric->syllables.size();
        w.numSyllables = (int) syl.size();
        for (auto& s : syl) { s.word = (int) lyric->words.size(); s.line = line; lyric->syllables.push_back (std::move (s)); }
        lyric->words.push_back (std::move (w));
        lineHasWords = true;
    };
    while (i < n)
    {
        const char c = text[i];
        if (c == '\n') { if (lineHasWords) ++line; lineHasWords = false; ++i; continue; }
        if (std::isspace ((unsigned char) c)) { ++i; continue; }
        if (c == '{')
        {
            const size_t close = text.find ('}', i);
            const size_t e = close == std::string::npos ? n : close;
            const std::string inner = text.substr (i + 1, e - i - 1);
            std::vector<Ph> ph;
            std::vector<int> breaks;
            std::string tok;
            auto flush = [&] { if (tok.empty()) return; if (tok == ".") { if (! ph.empty()) breaks.push_back ((int) ph.size()); } else if (int p = phFromName (tok); p >= 0) ph.push_back ((Ph) p); tok.clear(); };
            for (char ch : inner)
            {
                if (std::isspace ((unsigned char) ch)) flush();
                else if (ch == '.') { flush(); tok = "."; flush(); }
                else tok += ch;
            }
            flush();
            Word w;
            w.text = "{" + inner + "}";
            w.source = Source::Explicit;
            w.line = line;
            w.phonemes = ph;
            w.charStart = (int) i; w.charEnd = (int) std::min (n, e + 1);
            i = std::min (n, e + 1);
            if (ph.empty()) continue;
            addSyllables (w, syllabify (ph, breaks.empty() ? nullptr : &breaks));
            continue;
        }
        // a word runs to the next space or brace
        size_t e = i;
        while (e < n && ! std::isspace ((unsigned char) text[e]) && text[e] != '{') ++e;
        const std::string raw = text.substr (i, e - i);
        if (raw == "+" || raw == "~" || raw == "-")
        {
            if (! lyric->syllables.empty())
            {
                Word w; w.text = raw; w.line = line; w.source = Source::Explicit; w.charStart = (int) i; w.charEnd = (int) e;
                Syllable s; s.melisma = true; s.nucleus = lyric->syllables.back().nucleus;
                if (lyric->syllables.back().melisma) s.nucleus = lyric->syllables.back().nucleus;
                addSyllables (w, { s });
            }
            i = e;
            continue;
        }
        // split hyphenated words into parts that are looked up separately ("hip-hop")
        size_t p = i;
        while (p < e)
        {
            size_t q = p;
            while (q < e && text[q] != '-') ++q;
            const std::string part = text.substr (p, q - p);
            Word w;
            w.text.clear();
            for (char ch : part) if (std::isalnum ((unsigned char) ch) || ch == '\'') w.text += ch;
            w.key = upperKey (part);
            w.line = line;
            w.charStart = (int) p; w.charEnd = (int) q;
            if (w.key.empty())
            {
                // digits are sung one at a time ("808" = eight oh eight)
                static const char* digits[] = { "OH", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE" };
                for (char ch : part)
                {
                    if (! std::isdigit ((unsigned char) ch)) continue;
                    Word d = w;
                    d.text = std::string (1, ch);
                    d.key = digits[ch - '0'];
                    d.phonemes = pronounce (d.key, user, &d.source);
                    addSyllables (d, syllabify (d.phonemes));
                }
            }
            else
            {
                w.phonemes = pronounce (w.key, user, &w.source);
                auto syl = syllabify (w.phonemes);
                addSyllables (w, std::move (syl));
            }
            p = q + 1;
        }
        i = e;
    }
    lyric->numLines = lyric->words.empty() ? 0 : lyric->words.back().line + 1;
    return lyric;
}
} // namespace sc
