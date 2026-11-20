// Letter-to-sound rules for words the dictionaries don't have. The rule format and most
// of the rules follow Elovitz, Johnson, McHugh and Shore, "Automatic translation of English
// text to phonetics by means of letter-to-sound rules" (NRL Report 7948, 1976), the rule set
// the speech chips of the early 1980s used, rewritten for ARPAbet.
//
// A rule is  left [match] right = phonemes.  The first rule for the current letter whose
// match and both contexts fit wins; the match is consumed and the phonemes appended.
// Context symbols:
//   ' '  word boundary          '#'  one or more vowels       '.'  a voiced consonant
//   '^'  one consonant          ':'  zero or more consonants  '+'  E, I or Y
//   '%'  suffix ER E ES ED ING ELY (right context only)       '&'  a sibilant (S C G Z X J CH SH)
//   '@'  T S R D L Z N J TH CH SH (consonants that make a following U short)
#include "Lyrics.h"

#include <cstring>

namespace sc
{
namespace
{
struct Rule { const char* left; const char* match; const char* right; const char* out; };

const char* const A = "";   // anything
const char* const W = " ";  // word boundary

const Rule rulesA[] = {
    { A, "A", W, "AH" },
    { W, "ARE", W, "AA R" },
    { W, "AR", "O", "AH R" },
    { A, "AR", "#", "EH R" },
    { "^", "AS", "#", "EY S" },
    { A, "A", "WA", "AH" },
    { A, "AW", A, "AO" },
    { " :", "ANY", A, "EH N IY" },
    { A, "A", "^+#", "EY" },
    { "#:", "ALLY", A, "AH L IY" },
    { W, "AL", "#", "AH L" },
    { A, "AGAIN", A, "AH G EH N" },
    { "#:", "AG", "E", "IH JH" },
    { A, "A", "^+:#", "AE" },
    { " :", "A", "^+ ", "EY" },
    { A, "A", "^%", "EY" },
    { W, "ARR", A, "AH R" },
    { A, "ARR", A, "AE R" },
    { " :", "AR", W, "AA R" },
    { A, "AR", W, "ER" },
    { A, "AR", A, "AA R" },
    { A, "AIR", A, "EH R" },
    { A, "AI", A, "EY" },
    { A, "AY", A, "EY" },
    { A, "AU", A, "AO" },
    { "#:", "AL", W, "AH L" },
    { "#:", "ALS", W, "AH L Z" },
    { A, "ALK", A, "AO K" },
    { A, "AL", "^", "AO L" },
    { " :", "ABLE", A, "EY B AH L" },
    { A, "ABLE", A, "AH B AH L" },
    { A, "ANG", "+", "EY N JH" },
    { A, "A", A, "AE" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesB[] = {
    { W, "BE", "^#", "B IH" },
    { A, "BEING", A, "B IY IH NG" },
    { W, "BOTH", W, "B OW TH" },
    { W, "BUS", "#", "B IH Z" },
    { A, "BUIL", A, "B IH L" },
    { A, "BB", A, "B" },
    { A, "B", A, "B" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesC[] = {
    { W, "CH", "^", "K" },
    { "^E", "CH", A, "K" },
    { A, "CH", A, "CH" },
    { " S", "CI", "#", "S AY" },
    { A, "CI", "A", "SH" },
    { A, "CI", "O", "SH" },
    { A, "CI", "EN", "SH" },
    { A, "C", "+", "S" },
    { A, "CK", A, "K" },
    { A, "COM", "%", "K AH M" },
    { A, "CC", "+", "K S" },
    { A, "CC", A, "K" },
    { A, "C", A, "K" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesD[] = {
    { "#:", "DED", W, "D IH D" },
    { ".E", "D", W, "D" },
    { "#:^E", "D", W, "T" },
    { W, "DE", "^#", "D IH" },
    { W, "DO", W, "D UW" },
    { W, "DOES", A, "D AH Z" },
    { W, "DOING", A, "D UW IH NG" },
    { W, "DOW", A, "D AW" },
    { A, "DU", "A", "JH UW" },
    { A, "DD", A, "D" },
    { A, "D", A, "D" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesE[] = {
    { "#:", "E", W, "" },
    { "':^", "E", W, "" },
    { " :", "E", W, "IY" },
    { "#", "ED", W, "D" },
    { "#:", "E", "D ", "" },
    { A, "EV", "ER", "EH V" },
    { A, "E", "^%", "IY" },
    { A, "ERI", "#", "IY R IY" },
    { A, "ERI", A, "EH R IH" },
    { "#:", "ER", "#", "ER" },
    { A, "ER", "#", "EH R" },
    { A, "ER", A, "ER" },
    { W, "EVEN", A, "IY V EH N" },
    { "#:", "E", "W", "" },
    { "@", "EW", A, "UW" },
    { A, "EW", A, "Y UW" },
    { A, "E", "O", "IY" },
    { "#:&", "ES", W, "IH Z" },
    { "#:", "E", "S ", "" },
    { "#:", "ELY", W, "L IY" },
    { "#:", "EMENT", A, "M EH N T" },
    { A, "EFUL", A, "F UH L" },
    { A, "EE", A, "IY" },
    { A, "EARN", A, "ER N" },
    { W, "EAR", "^", "ER" },
    { A, "EAD", A, "EH D" },
    { "#:", "EA", W, "IY AH" },
    { A, "EA", "SU", "EH" },
    { A, "EA", A, "IY" },
    { A, "EIGH", A, "EY" },
    { A, "EI", A, "IY" },
    { W, "EYE", A, "AY" },
    { A, "EY", A, "IY" },
    { A, "EU", A, "Y UW" },
    { A, "E", A, "EH" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesF[] = {
    { A, "FUL", A, "F UH L" },
    { A, "FF", A, "F" },
    { A, "F", A, "F" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesG[] = {
    { A, "GIV", A, "G IH V" },
    { W, "G", "I^", "G" },
    { A, "GE", "T", "G EH" },
    { "SU", "GGES", A, "G JH EH S" },
    { A, "GG", A, "G" },
    { " B#", "G", A, "G" },
    { A, "G", "+", "JH" },
    { A, "GREAT", A, "G R EY T" },
    { "#", "GH", A, "" },
    { A, "G", A, "G" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesH[] = {
    { W, "HAV", A, "HH AE V" },
    { W, "HERE", A, "HH IY R" },
    { W, "HOUR", A, "AW ER" },
    { A, "HOW", A, "HH AW" },
    { A, "H", "#", "HH" },
    { A, "H", A, "" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesI[] = {
    { W, "IN", A, "IH N" },
    { W, "I", W, "AY" },
    { A, "IN", "D", "AY N" },
    { A, "IER", A, "IY ER" },
    { "#:R", "IED", A, "IY D" },
    { A, "IED", W, "AY D" },
    { A, "IEN", A, "IY EH N" },
    { A, "IE", "T", "AY EH" },
    { " :", "I", "%", "AY" },
    { A, "I", "%", "IY" },
    { A, "IE", A, "IY" },
    { A, "I", "^+:#", "IH" },
    { A, "IR", "#", "AY R" },
    { A, "IZ", "%", "AY Z" },
    { A, "IS", "%", "AY Z" },
    { A, "I", "D%", "AY" },
    { "+^", "I", "^+", "IH" },
    { A, "I", "T%", "AY" },
    { "#:^", "I", "^+", "IH" },
    { A, "I", "^+", "AY" },
    { A, "IR", A, "ER" },
    { A, "IGH", A, "AY" },
    { A, "ILD", A, "AY L D" },
    { A, "IGN", W, "AY N" },
    { A, "IGN", "^", "AY N" },
    { A, "IGN", "%", "AY N" },
    { A, "IQUE", A, "IY K" },
    { A, "I", A, "IH" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesJ[] = {
    { A, "J", A, "JH" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesK[] = {
    { W, "K", "N", "" },
    { A, "K", A, "K" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesL[] = {
    { A, "LO", "C#", "L OW" },
    { "L", "L", A, "" },
    { "#:^", "L", "%", "AH L" },
    { A, "LEAD", A, "L IY D" },
    { A, "L", A, "L" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesM[] = {
    { A, "MOV", A, "M UW V" },
    { A, "MM", A, "M" },
    { A, "M", A, "M" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesN[] = {
    { "E", "NG", "+", "N JH" },
    { A, "NG", "R", "NG G" },
    { A, "NG", "#", "NG G" },
    { A, "NGL", "%", "NG G AH L" },
    { A, "NG", A, "NG" },
    { A, "NK", A, "NG K" },
    { W, "NOW", W, "N AW" },
    { A, "NN", A, "N" },
    { A, "N", A, "N" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesO[] = {
    { A, "OF", W, "AH V" },
    { A, "OROUGH", A, "ER OW" },
    { "#:", "OR", W, "ER" },
    { "#:", "ORS", W, "ER Z" },
    { A, "OR", A, "AO R" },
    { W, "ONE", A, "W AH N" },
    { A, "OW", A, "OW" },
    { W, "OVER", A, "OW V ER" },
    { A, "OV", A, "AH V" },
    { A, "O", "^%", "OW" },
    { A, "O", "^EN", "OW" },
    { A, "O", "^I#", "OW" },
    { A, "OL", "D", "OW L" },
    { A, "OUGHT", A, "AO T" },
    { A, "OUGH", A, "AH F" },
    { W, "OU", A, "AW" },
    { "H", "OU", "S#", "AW" },
    { A, "OUS", A, "AH S" },
    { A, "OUR", A, "AO R" },
    { A, "OULD", A, "UH D" },
    { "^", "OU", "^L", "AH" },
    { A, "OUP", A, "UW P" },
    { A, "OU", A, "AW" },
    { A, "OY", A, "OY" },
    { A, "OING", A, "OW IH NG" },
    { A, "OI", A, "OY" },
    { A, "OOR", A, "AO R" },
    { A, "OOK", A, "UH K" },
    { A, "OOD", A, "UH D" },
    { A, "OO", A, "UW" },
    { A, "O", "E", "OW" },
    { A, "O", W, "OW" },
    { A, "OA", A, "OW" },
    { W, "ONLY", A, "OW N L IY" },
    { W, "ONCE", A, "W AH N S" },
    { A, "ON'T", A, "OW N T" },
    { "C", "O", "N", "AA" },
    { A, "O", "NG", "AO" },
    { " :^", "O", "N", "AH" },
    { "I", "ON", A, "AH N" },
    { "#:", "ON", W, "AH N" },
    { "#^", "ON", A, "AH N" },
    { A, "O", "ST ", "OW" },
    { A, "OF", "^", "AO F" },
    { A, "OTHER", A, "AH DH ER" },
    { A, "OSS", W, "AO S" },
    { "#:^", "OM", A, "AH M" },
    { A, "O", A, "AA" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesP[] = {
    { A, "PH", A, "F" },
    { A, "PEOP", A, "P IY P" },
    { A, "POW", A, "P AW" },
    { A, "PUT", W, "P UH T" },
    { A, "PP", A, "P" },
    { A, "P", A, "P" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesQ[] = {
    { A, "QUAR", A, "K W AO R" },
    { A, "QU", A, "K W" },
    { A, "Q", A, "K" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesR[] = {
    { W, "RE", "^#", "R IY" },
    { A, "RR", A, "R" },
    { A, "R", A, "R" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesS[] = {
    { A, "SH", A, "SH" },
    { "#", "SION", A, "ZH AH N" },
    { A, "SOME", A, "S AH M" },
    { "#", "SUR", "#", "ZH ER" },
    { A, "SUR", "#", "SH ER" },
    { "#", "SU", "#", "ZH UW" },
    { "#", "SSU", "#", "SH UW" },
    { "#", "SED", W, "Z D" },
    { "#", "S", "#", "Z" },
    { A, "SAID", A, "S EH D" },
    { "^", "SION", A, "SH AH N" },
    { A, "S", "S", "" },
    { ".", "S", W, "Z" },
    { "#:.E", "S", W, "Z" },
    { "#:^##", "S", W, "Z" },
    { "#:^#", "S", W, "S" },
    { "U", "S", W, "S" },
    { " :#", "S", W, "Z" },
    { W, "SCH", A, "S K" },
    { A, "S", "C+", "" },
    { "#", "SM", A, "Z M" },
    { "#", "SN", "'", "Z AH N" },
    { A, "S", A, "S" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesT[] = {
    { A, "TCH", A, "CH" },
    { W, "THE", W, "DH AH" },
    { A, "TO", W, "T UW" },
    { A, "THAT", W, "DH AE T" },
    { W, "THIS", W, "DH IH S" },
    { W, "THEY", A, "DH EY" },
    { W, "THERE", A, "DH EH R" },
    { A, "THER", A, "DH ER" },
    { A, "THEIR", A, "DH EH R" },
    { W, "THAN", W, "DH AE N" },
    { W, "THEM", W, "DH EH M" },
    { A, "THESE", W, "DH IY Z" },
    { W, "THEN", A, "DH EH N" },
    { A, "THROUGH", A, "TH R UW" },
    { A, "THOSE", A, "DH OW Z" },
    { A, "THOUGH", W, "DH OW" },
    { W, "THUS", A, "DH AH S" },
    { A, "TH", A, "TH" },
    { "#:", "TED", W, "T IH D" },
    { "S", "TI", "#N", "CH" },
    { A, "TI", "O", "SH" },
    { A, "TI", "A", "SH" },
    { A, "TIEN", A, "SH AH N" },
    { A, "TUR", "#", "CH ER" },
    { A, "TU", "A", "CH UW" },
    { W, "TWO", A, "T UW" },
    { A, "TT", A, "T" },
    { A, "T", A, "T" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesU[] = {
    { W, "UN", "I", "Y UW N" },
    { W, "UN", A, "AH N" },
    { W, "UPON", A, "AH P AO N" },
    { "@", "UR", "#", "UH R" },
    { A, "UR", "#", "Y UH R" },
    { A, "UR", A, "ER" },
    { A, "U", "^ ", "AH" },
    { A, "U", "^^", "AH" },
    { A, "UY", A, "AY" },
    { " G", "U", "#", "" },
    { "G", "U", "%", "" },
    { "G", "U", "#", "W" },
    { "#N", "U", A, "Y UW" },
    { "@", "U", A, "UW" },
    { A, "U", A, "Y UW" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesV[] = {
    { A, "VIEW", A, "V Y UW" },
    { A, "V", A, "V" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesW[] = {
    { W, "WERE", A, "W ER" },
    { A, "WA", "S", "W AA" },
    { A, "WA", "T", "W AA" },
    { A, "WHERE", A, "W EH R" },
    { A, "WHAT", A, "W AH T" },
    { A, "WHOL", A, "HH OW L" },
    { A, "WHO", A, "HH UW" },
    { A, "WH", A, "W" },
    { A, "WAR", A, "W AO R" },
    { A, "WOR", "^", "W ER" },
    { A, "WR", A, "R" },
    { A, "W", A, "W" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesX[] = {
    { W, "X", A, "Z" },
    { A, "X", A, "K S" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesY[] = {
    { A, "YOUNG", A, "Y AH NG" },
    { W, "YOU", A, "Y UW" },
    { W, "YES", A, "Y EH S" },
    { W, "Y", A, "Y" },
    { "#:^", "Y", W, "IY" },
    { "#:^", "Y", "I", "IY" },
    { " :", "Y", W, "AY" },
    { " :", "Y", "#", "AY" },
    { " :", "Y", "^+:#", "IH" },
    { " :", "Y", "^#", "AY" },
    { A, "Y", A, "IH" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule rulesZ[] = {
    { A, "ZZ", A, "Z" },
    { A, "Z", A, "Z" },
    { nullptr, nullptr, nullptr, nullptr } };

const Rule* const ruleTable[26] = { rulesA, rulesB, rulesC, rulesD, rulesE, rulesF, rulesG, rulesH, rulesI, rulesJ, rulesK, rulesL, rulesM,
                                    rulesN, rulesO, rulesP, rulesQ, rulesR, rulesS, rulesT, rulesU, rulesV, rulesW, rulesX, rulesY, rulesZ };

bool isVowelCh (char c) { return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U' || c == 'Y'; }
bool isLetter (char c) { return c >= 'A' && c <= 'Z'; }
bool isConsonant (char c) { return isLetter (c) && ! isVowelCh (c); }
bool isVoiced (char c) { return std::strchr ("BDGJLMNRVWZ", c) != nullptr && c != 0; }
bool isFront (char c) { return c == 'E' || c == 'I' || c == 'Y'; }
bool isLongU (char c) { return std::strchr ("TSRDLZNJ", c) != nullptr && c != 0; }

// word is padded with a space at each end; positions index into it
bool leftMatch (const char* ctx, const std::string& w, int pos)   // pos = index of the char just left of the match
{
    if (*ctx == 0) return true;
    for (int i = (int) std::strlen (ctx) - 1; i >= 0; --i)
    {
        const char c = ctx[i];
        if (pos < 0) return false;
        if (isLetter (c) || c == '\'') { if (w[(size_t) pos] != c) return false; --pos; continue; }
        switch (c)
        {
            case ' ': if (isLetter (w[(size_t) pos])) return false; --pos; break;
            case '#': if (! isVowelCh (w[(size_t) pos])) return false; while (pos >= 0 && isVowelCh (w[(size_t) pos])) --pos; break;
            case ':': while (pos >= 0 && isConsonant (w[(size_t) pos])) --pos; break;
            case '^': if (! isConsonant (w[(size_t) pos])) return false; --pos; break;
            case '.': if (! isVoiced (w[(size_t) pos])) return false; --pos; break;
            case '+': if (! isFront (w[(size_t) pos])) return false; --pos; break;
            case '&':
                if (pos >= 1 && w[(size_t) pos] == 'H' && (w[(size_t) pos - 1] == 'C' || w[(size_t) pos - 1] == 'S')) { pos -= 2; break; }
                if (std::strchr ("SCGZXJ", w[(size_t) pos]) == nullptr || w[(size_t) pos] == 0) return false;
                --pos; break;
            case '@':
                if (pos >= 1 && w[(size_t) pos] == 'H' && std::strchr ("TCS", w[(size_t) pos - 1]) != nullptr && w[(size_t) pos - 1] != 0) { pos -= 2; break; }
                if (! isLongU (w[(size_t) pos])) return false;
                --pos; break;
            default: return false;
        }
    }
    return true;
}

bool rightMatch (const char* ctx, const std::string& w, int pos)   // pos = index of the char just right of the match
{
    const int n = (int) w.size();
    for (const char* p = ctx; *p; ++p)
    {
        const char c = *p;
        if (pos >= n) return false;
        if (isLetter (c) || c == '\'') { if (w[(size_t) pos] != c) return false; ++pos; continue; }
        switch (c)
        {
            case ' ': if (isLetter (w[(size_t) pos])) return false; ++pos; break;
            case '#': if (! isVowelCh (w[(size_t) pos])) return false; while (pos < n && isVowelCh (w[(size_t) pos])) ++pos; break;
            case ':': while (pos < n && isConsonant (w[(size_t) pos])) ++pos; break;
            case '^': if (! isConsonant (w[(size_t) pos])) return false; ++pos; break;
            case '.': if (! isVoiced (w[(size_t) pos])) return false; ++pos; break;
            case '+': if (! isFront (w[(size_t) pos])) return false; ++pos; break;
            case '&':
                if (pos + 1 < n && w[(size_t) pos + 1] == 'H' && (w[(size_t) pos] == 'C' || w[(size_t) pos] == 'S')) { pos += 2; break; }
                if (std::strchr ("SCGZXJ", w[(size_t) pos]) == nullptr || w[(size_t) pos] == 0) return false;
                ++pos; break;
            case '@':
                if (pos + 1 < n && w[(size_t) pos + 1] == 'H' && std::strchr ("TCS", w[(size_t) pos]) != nullptr && w[(size_t) pos] != 0) { pos += 2; break; }
                if (! isLongU (w[(size_t) pos])) return false;
                ++pos; break;
            case '%':
            {
                // ER, E, ES, ED, ING, ELY (followed by a boundary)
                auto at = [&] (const char* s) { const int k = (int) std::strlen (s); return pos + k <= n && w.compare ((size_t) pos, (size_t) k, s) == 0; };
                if (at ("ING")) { pos += 3; break; }
                if (at ("ELY")) { pos += 3; break; }
                if (at ("ER") || at ("ES") || at ("ED")) { pos += 2; break; }
                if (at ("E")) { ++pos; break; }
                return false;
            }
            default: return false;
        }
    }
    return true;
}
} // namespace

std::vector<Ph> letterToSound (const std::string& upperWord)
{
    std::string w = " ";
    for (char c : upperWord) if (isLetter (c) || c == '\'') w += c;
    w += ' ';
    std::vector<Ph> out;
    int pos = 1;
    const int end = (int) w.size() - 1;
    while (pos < end)
    {
        const char c = w[(size_t) pos];
        if (! isLetter (c)) { ++pos; continue; }
        bool matched = false;
        for (const Rule* r = ruleTable[c - 'A']; r->match != nullptr; ++r)
        {
            const int len = (int) std::strlen (r->match);
            if (w.compare ((size_t) pos, (size_t) len, r->match) != 0) continue;
            if (! leftMatch (r->left, w, pos - 1)) continue;
            if (! rightMatch (r->right, w, pos + len)) continue;
            auto ph = parsePhonemes (r->out);
            out.insert (out.end(), ph.begin(), ph.end());
            pos += len;
            matched = true;
            break;
        }
        if (! matched) ++pos;   // every table ends with a catch-all, so this is only for safety
    }
    return out;
}
} // namespace sc
