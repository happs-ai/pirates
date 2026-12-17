#include "audio/Voice.h"

#ifdef PIRATES_VOICE

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "audio/AudioSystem.h"
#include "game/GameGlobals.h"
#include "render/SceneModelSetup.h"

namespace {

enum {
    VOICE_MAX_PARTS = 16,
    VOICE_FORMAT_SIZE = 1024,
    VOICE_TEXT_SIZE = 2048,
    VOICE_LEAD_IN_MS = 250,  // a breath before the line starts
    VOICE_OVERLAP_MS = 12,   // joined clips overlap by this much (AppendOverlapped)
};

struct VoicePart {
    char format[VOICE_FORMAT_SIZE];
    char text[VOICE_TEXT_SIZE];
};

VoicePart s_voiceParts[VOICE_MAX_PARTS];
int s_voicePartCount = 0;
bool s_voicePartsOverflowed = false;

bool s_voiceLoaded = false;
std::string s_voiceDir;
std::unordered_map<std::string, std::string> s_voiceManifest;

FILE* s_voiceLog = NULL;  // Assets/voice/voice.log, when Assets/voice/debug.txt exists

void VoiceLog(const char* fmt, ...) {
    if (s_voiceLog == NULL) {
        return;
    }
    va_list args;
    va_start(args, fmt);
    vfprintf(s_voiceLog, fmt, args);
    va_end(args);
    fflush(s_voiceLog);
}

std::string Escaped(const char* s) {
    std::string out;
    for (; *s != '\0'; s++) {
        if (*s == '\n') {
            out += "\\n";
        } else {
            out += *s;
        }
    }
    return out;
}

HSAMPLE s_voiceSample = NULL;
bool s_voiceBoxUp = false;  // a voiced box is open
std::string s_voiceOnceSaid;  // the clips a "once" scope played last
std::vector<unsigned char> s_voiceWav;
HSAMPLE s_replySample = NULL;  // the player's chosen reply, said on after its box closes (VoiceBoxScope::Reply)
std::vector<unsigned char> s_replyWav;

unsigned int Fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    for (; *s != '\0'; s++) {
        h ^= (unsigned char)*s;
        h *= 16777619u;
    }
    return h;
}

bool IsTokenChar(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

void LoadManifest() {
    s_voiceLoaded = true;
    char exe[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, exe, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        return;
    }
    char* slash = strrchr(exe, '\\');
    if (slash != NULL) {
        slash[1] = '\0';
    }
    s_voiceDir = std::string(exe) + "Assets\\voice\\";
    FILE* debug = fopen((s_voiceDir + "debug.txt").c_str(), "rb");
    if (debug != NULL) {
        fclose(debug);
        s_voiceLog = fopen((s_voiceDir + "voice.log").c_str(), "a");
    }
    FILE* f = fopen((s_voiceDir + "manifest.tsv").c_str(), "rb");
    if (f == NULL) {
        return;
    }
    char line[1024];
    while (fgets(line, sizeof(line), f) != NULL) {
        char* end = line + strcspn(line, "\r\n");
        *end = '\0';
        if (line[0] == '#' || line[0] == '\0') {
            continue;
        }
        char* tab = strchr(line, '\t');
        if (tab == NULL) {
            continue;
        }
        *tab = '\0';
        s_voiceManifest[line] = tab + 1;
    }
    fclose(f);
    VoiceLog("--- manifest: %d entries\n", (int)s_voiceManifest.size());
}

const std::string* Lookup(const std::string& key, int nation) {
    char suffix[16];
    sprintf(suffix, "@n%d", nation);
    std::unordered_map<std::string, std::string>::const_iterator it = s_voiceManifest.find(key + suffix);
    if (it == s_voiceManifest.end()) {
        it = s_voiceManifest.find(key);
    }
    return it == s_voiceManifest.end() ? NULL : &it->second;
}

struct ScoreContext {
    const std::string* speaker;
    int nation;
};

std::string Lower(std::string s);

// A token value scores 1 when the speaker has a clip for it.
int ScoreValue(const std::string& token, const std::string& value, void* context) {
    const ScoreContext* c = (const ScoreContext*)context;
    return Lookup(*c->speaker + "." + token + "." + Lower(value), c->nation) != NULL ? 1 : 0;
}

bool IsFiller(char c) {
    return c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == ',' || c == '.' || c == '-' || c == ':' ||
           c == '!';
}

// Text equal apart from whitespace and list punctuation: WordWrap turns spaces into line breaks, and some boxes add
// ", ", "\n- ", "." and "! " (the tavern's room) with strcat rather than through the formatter.
bool SameIgnoringSpace(const char* a, const char* b) {
    for (;;) {
        while (IsFiller(*a)) {
            a++;
        }
        while (IsFiller(*b)) {
            b++;
        }
        if (*a != *b) {
            return false;
        }
        if (*a == '\0') {
            return true;
        }
        a++;
        b++;
    }
}

struct Piece {
    bool token;
    std::string text;  // the literal, or the token's name
};

std::vector<Piece> SplitFormat(const char* format) {
    std::vector<Piece> pieces;
    std::string literal;
    for (const char* p = format; *p != '\0';) {
        if (*p == '@' && IsTokenChar(p[1])) {
            pieces.push_back(Piece{false, literal});
            literal.clear();
            const char* start = ++p;
            while (IsTokenChar(*p)) {
                p++;
            }
            pieces.push_back(Piece{true, std::string(start, p)});
        } else {
            literal += *p++;
        }
    }
    pieces.push_back(Piece{false, literal});
    return pieces;
}

// The token values, recovered by walking the text past each literal. A value can contain the literal that follows
// it ("@ANATIONALITY @SHIPTYPE" -> "a Spanish" + "Coastal Barque", split at a space), so every split is tried and
// the one whose values score best (have clips) wins. False when no split fits the text.
typedef int (*ValueScorer)(const std::string& token, const std::string& value, void* context);

void SplitValues(const std::vector<Piece>& pieces, size_t i, const char* p, std::vector<std::string>* values,
                 int score, ValueScorer scorer, void* context, int* bestScore, std::vector<std::string>* best,
                 int* budget) {
    if (--*budget < 0) {
        return;
    }
    for (; i < pieces.size() && !pieces[i].token; i++) {
        size_t len = pieces[i].text.size();
        if (strncmp(p, pieces[i].text.c_str(), len) != 0) {
            return;
        }
        p += len;
    }
    if (i == pieces.size()) {
        if (*p == '\0' && score > *bestScore) {
            *bestScore = score;
            *best = *values;
        }
        return;
    }
    const std::string& next = pieces[i + 1].text;  // a token is always followed by a literal, maybe empty
    if (next.empty()) {
        // Followed by another token or the end: try every length, longest first.
        for (size_t n = strlen(p) + 1; n-- > 0;) {
            (*values)[i] = std::string(p, n);
            SplitValues(pieces, i + 1, p + n, values, score + scorer(pieces[i].text, (*values)[i], context), scorer,
                        context, bestScore, best, budget);
        }
        return;
    }
    for (const char* end = strstr(p, next.c_str()); end != NULL; end = strstr(end + 1, next.c_str())) {
        (*values)[i] = std::string(p, end);
        SplitValues(pieces, i + 1, end, values, score + scorer(pieces[i].text, (*values)[i], context), scorer,
                    context, bestScore, best, budget);
    }
}

bool RecoverValues(const std::vector<Piece>& pieces, const char* text, std::vector<std::string>* values,
                   ValueScorer scorer, void* context) {
    std::vector<std::string> work(pieces.size());
    int bestScore = -1;
    int budget = 4096;
    SplitValues(pieces, 0, text, &work, 0, scorer, context, &bestScore, values, &budget);
    return bestScore >= 0;
}

// 0..99 in words, "fifty-eight".
std::string Under100(long n) {
    static const char* const ones[] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine",
                                       "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen",
                                       "seventeen", "eighteen", "nineteen"};
    static const char* const tens[] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty",
                                       "ninety"};
    if (n < 20) {
        return ones[n];
    }
    return std::string(tens[n / 10]) + (n % 10 != 0 ? std::string("-") + ones[n % 10] : std::string());
}

// "1558" -> one_thousand, five_hundred, fifty-eight: a number up to 999,999 in the chunks voices have clips for
// (said as one, they run together better than word by word). A chunk with no clip is said word by word.
void NumberChunks(long n, std::vector<std::string>* out) {
    if (n >= 1000) {
        long thousands = n / 1000;
        if (thousands < 100) {
            out->push_back(Under100(thousands) + "_thousand");
        } else {
            NumberChunks(thousands, out);
            out->push_back("thousand");
        }
        n %= 1000;
        if (n == 0) {
            return;
        }
    }
    if (n >= 100) {
        out->push_back(Under100(n / 100) + "_hundred");
        n %= 100;
        if (n == 0) {
            return;
        }
    }
    if (n > 0 || out->empty()) {
        out->push_back(Under100(n));
    }
}

std::string Lower(std::string s) {
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') {
            s[i] = (char)(s[i] - 'A' + 'a');
        } else if (s[i] == ' ') {
            s[i] = '_';
        }
    }
    return s;
}

struct WavPcm {
    unsigned char fmt[16];
    std::vector<unsigned char> data;
};

// A .wav in memory: its fmt and data chunks. PCM only (format tag 1).
static bool ParseWav(const unsigned char* p, size_t size, WavPcm* out) {
    if (size < 12 || memcmp(p, "RIFF", 4) != 0 || memcmp(p + 8, "WAVE", 4) != 0) {
        return false;
    }
    bool haveFmt = false;
    size_t at = 12;
    while (at + 8 <= size) {
        unsigned int chunk = p[at + 4] | (p[at + 5] << 8) | (p[at + 6] << 16) | ((unsigned int)p[at + 7] << 24);
        const unsigned char* body = p + at + 8;
        size_t left = size - at - 8;
        if (memcmp(p + at, "fmt ", 4) == 0 && chunk >= 16 && chunk <= left) {
            memcpy(out->fmt, body, 16);
            haveFmt = true;
        } else if (memcmp(p + at, "data", 4) == 0) {
            if (chunk > left) {
                chunk = (unsigned int)left;  // a stream's writer may leave the size unset
            }
            out->data.assign(body, body + chunk);
            return haveFmt && out->fmt[0] == 1 && out->fmt[1] == 0;
        }
        at += 8 + (size_t)chunk + (chunk & 1);
    }
    return false;
}

// A clip: a .wav, or an .ogg (Ogg Vorbis, about a sixth of the size: the voice pack's), decoded by Miles' own codec
// (miles9\mss64ogg.asi, which the build copies beside the exe).
bool ReadWav(const std::string& path, WavPcm* out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (f == NULL) {
        return false;
    }
    std::vector<unsigned char> file;
    if (fseek(f, 0, SEEK_END) == 0) {
        long size = ftell(f);
        if (size > 0 && fseek(f, 0, SEEK_SET) == 0) {
            file.resize((size_t)size);
            if (fread(file.data(), 1, file.size(), f) != file.size()) {
                file.clear();
            }
        }
    }
    fclose(f);
    if (file.empty()) {
        return false;
    }
    if (path.size() > 4 && _stricmp(path.c_str() + path.size() - 4, ".ogg") == 0) {
        void* wav = NULL;
        U32 wavSize = 0;
        if (AIL_decompress_ASI(file.data(), (U32)file.size(), ".ogg", &wav, &wavSize, NULL) == 0 || wav == NULL) {
            return false;
        }
        bool ok = ParseWav((const unsigned char*)wav, wavSize, out);
        AIL_mem_free_lock(wav);
        return ok;
    }
    return ParseWav(file.data(), file.size(), out);
}

// Appends a clip's PCM to pcm, its first VOICE_OVERLAP_MS mixed into the end of what is there: a clip cut out of a
// sentence (tools/voice_engines.py cut_spans) is faded at a cut through sound, so two such cuts make a crossfade;
// clips said alone start and end in silence, which the mix leaves as it is. 16-bit PCM only, else just appended.
void AppendOverlapped(std::vector<unsigned char>* pcm, const WavPcm& clip, size_t lead) {
    unsigned int rate = clip.fmt[4] | (clip.fmt[5] << 8) | (clip.fmt[6] << 16) | ((unsigned int)clip.fmt[7] << 24);
    unsigned int align = clip.fmt[12] | (clip.fmt[13] << 8);
    unsigned int bits = clip.fmt[14] | (clip.fmt[15] << 8);
    size_t overlap = (size_t)rate * VOICE_OVERLAP_MS / 1000 * align;
    if (bits != 16 || overlap > clip.data.size() || overlap > pcm->size() - lead) {
        overlap = 0;
    }
    unsigned char* tail = pcm->data() + pcm->size() - overlap;
    for (size_t i = 0; i + 1 < overlap; i += 2) {
        int s = (short)(tail[i] | (tail[i + 1] << 8)) + (short)(clip.data[i] | (clip.data[i + 1] << 8));
        s = s < -32768 ? -32768 : (s > 32767 ? 32767 : s);
        tail[i] = (unsigned char)(s & 0xff);
        tail[i + 1] = (unsigned char)((s >> 8) & 0xff);
    }
    pcm->insert(pcm->end(), clip.data.begin() + overlap, clip.data.end());
}

void Put32(std::vector<unsigned char>* v, unsigned int x) {
    for (int i = 0; i < 4; i++) {
        v->push_back((unsigned char)(x >> (8 * i)));
    }
}

void StopVoice() {
    if (s_voiceSample != NULL) {
        AIL_end_sample(s_voiceSample);
        AIL_release_sample_handle(s_voiceSample);
        s_voiceSample = NULL;
    }
    s_voiceWav.clear();
}

void StopReply() {
    if (s_replySample != NULL) {
        AIL_end_sample(s_replySample);
        AIL_release_sample_handle(s_replySample);
        s_replySample = NULL;
    }
    s_replyWav.clear();
}

// What is left of the player's reply: the next voice waits for it.
int ReplyLeftMs() {
    if (s_replySample == NULL || AIL_sample_status(s_replySample) == SMP_DONE) {
        return 0;
    }
    S32 total = 0;
    S32 current = 0;
    AIL_sample_ms_position(s_replySample, &total, &current);
    return total > current ? (int)(total - current) : 0;
}

}  // namespace

bool g_bCharacterVocals = true;

static const char* s_sceneSpeaker = NULL;  // VoiceSpeakerScope's
static bool s_voiceFree = false;          // the voice playing is VoiceSay's or VoiceCaption's, not a box's
static std::string s_captionPending;      // a caption's key, said when the one before it ends

VoiceSpeakerScope::VoiceSpeakerScope(const char* speaker) : m_previous(s_sceneSpeaker) {
    s_sceneSpeaker = speaker;
}

VoiceSpeakerScope::~VoiceSpeakerScope() {
    s_sceneSpeaker = m_previous;
}

bool VoiceIsSpeaking() {
    return s_voiceBoxUp || (s_voiceFree && s_voiceSample != NULL && AIL_sample_status(s_voiceSample) != SMP_DONE)
           || ReplyLeftMs() > 0;
}

// The texts made last that have a voiced line, newest last: a text kept and shown later (a duel's lines, made before
// the duel and shown by it: duel/DuelIntro, quest/Missions HandleMissionOutcome) is found here by what it says.
static std::vector<std::vector<VoicePart> > s_remembered;
enum { VOICE_REMEMBERED = 8 };

static bool HasSpeaker(const VoicePart* parts, int count) {
    if (!g_bCharacterVocals) {
        return false;
    }
    if (!s_voiceLoaded) {
        LoadManifest();
    }
    for (int i = 0; i < count; i++) {
        char hex[16];
        sprintf(hex, "spk.%08x", Fnv1a(parts[i].format));
        if (s_voiceManifest.find(hex) != s_voiceManifest.end()) {
            return true;
        }
    }
    return false;
}

bool VoiceHasLine() {
    return !s_voicePartsOverflowed && HasSpeaker(s_voiceParts, s_voicePartCount);
}

static void Remember(const VoicePart* parts, int count) {
    if (count == 0 || !HasSpeaker(parts, count)) {
        return;
    }
    if (!s_remembered.empty() && (int)s_remembered.back().size() == count) {
        bool same = true;
        for (int i = 0; i < count && same; i++) {
            same = strcmp(s_remembered.back()[i].format, parts[i].format) == 0
                   && strcmp(s_remembered.back()[i].text, parts[i].text) == 0;
        }
        if (same) {
            return;
        }
    }
    if (s_remembered.size() >= VOICE_REMEMBERED) {
        s_remembered.erase(s_remembered.begin());
    }
    s_remembered.push_back(std::vector<VoicePart>(parts, parts + count));
}

static std::string Joined(const VoicePart* parts, int count) {
    std::string joined;
    for (int i = 0; i < count; i++) {
        joined += parts[i].text;
    }
    return joined;
}

// The parts that make up text: those recorded last, else the newest remembered. NULL when none do.
static const VoicePart* FindParts(const VoicePart* recorded, int recordedCount, const char* text, int* count) {
    if (recordedCount != 0 && SameIgnoringSpace(Joined(recorded, recordedCount).c_str(), text)) {
        *count = recordedCount;
        return recorded;
    }
    for (size_t i = s_remembered.size(); i-- > 0;) {
        const std::vector<VoicePart>& parts = s_remembered[i];
        if (SameIgnoringSpace(Joined(parts.data(), (int)parts.size()).c_str(), text)) {
            VoiceLog("  the text made earlier: %s\n", Escaped(text).c_str());
            *count = (int)parts.size();
            return parts.data();
        }
    }
    return NULL;
}

void VoiceRecordText(const char* output, const char* format, const char* text, bool append) {
    if (output != g_strBuffer || format == NULL || text == NULL) {
        return;
    }
    if (!append) {
        if (!s_voicePartsOverflowed) {
            Remember(s_voiceParts, s_voicePartCount);
        }
        s_voicePartCount = 0;
        s_voicePartsOverflowed = false;
    }
    if (s_voicePartCount >= VOICE_MAX_PARTS) {
        s_voicePartsOverflowed = true;
        return;
    }
    VoicePart& part = s_voiceParts[s_voicePartCount++];
    strncpy(part.format, format, VOICE_FORMAT_SIZE - 1);
    part.format[VOICE_FORMAT_SIZE - 1] = '\0';
    strncpy(part.text, text, VOICE_TEXT_SIZE - 1);
    part.text[VOICE_TEXT_SIZE - 1] = '\0';
}

// Says parts[0..count): their clips joined into one sample, after leadInMs of silence. nation: the voice's nation,
// -1 for the town's. True when it plays.
// The captain's voice ages with his face (hibachirat, 2026-12-16): his lines are played this much slower (pitch and pace
// together, as a slowed tape) for each head after the young one (PlayerHeadAge: yng, mid, old, fail, eld), so in the
// Original retirement setting, with the game's three heads, he stops at old's.
static int CaptainSlowPercent() {
    static const char* const heads[5] = {"yng", "mid", "old", "fail", "eld"};
    static const int slow[5] = {0, 5, 8, 11, 14};
    const char* head = PlayerHeadAge(g_player.aging, false);
    for (int i = 0; i < 5; i++) {
        if (strcmp(head, heads[i]) == 0) {
            return slow[i];
        }
    }
    return 0;
}

static bool SpeakParts(const VoicePart* parts, int count, bool once, int nation, int leadInMs) {
    if (!g_bCharacterVocals) {
        return false;
    }
    if (!s_voiceLoaded) {
        LoadManifest();
    }
    if (s_voiceManifest.empty() || !g_audioSystem.m_initialised || g_audioSystem.m_driver == NULL) {
        return false;
    }
    VoiceLog("box: %d parts\n  buffer: %s\n", count, Escaped(Joined(parts, count).c_str()).c_str());
    if (nation < 0) {
        nation = g_lastCityVisited >= 0 && g_lastCityVisited < CITY_COUNT ? (int)g_cityStats[g_lastCityVisited].nation : -1;
    }

    std::vector<std::string> files;
    std::string boxSpeaker;  // the first speaker named in the box; shared lines ("*") are said in that voice
    bool onlyCaptain = true;  // every line said is the player's: he ages (CaptainSlowPercent)
    for (int i = 0; i < count; i++) {
        char hex[16];
        sprintf(hex, "%08x", Fnv1a(parts[i].format));
        const std::string* named = Lookup(std::string("spk.") + hex, nation);
        VoiceLog("  part %d fmt %s nation %d [%s] -> [%s] speaker %s\n", i, hex, nation,
            Escaped(parts[i].format).c_str(), Escaped(parts[i].text).c_str(),
            named != NULL ? named->c_str() : "(none)");
        if (named == NULL) {
            continue;
        }
        std::string speakerName = *named;
        std::string prefix;
        if (speakerName == "*") {
            // The scene's speaker, else the box's first named one (never the narrator).
            if (s_sceneSpeaker != NULL) {
                speakerName = s_sceneSpeaker;
            } else if (!boxSpeaker.empty()) {
                speakerName = boxSpeaker;
            } else {
                continue;
            }
            prefix = speakerName + "/";
        } else if (boxSpeaker.empty() && speakerName != "narrator") {
            boxSpeaker = speakerName;
        }
        const std::string* speaker = &speakerName;
        if (speakerName != "player") {
            onlyCaptain = false;
        }
        std::vector<Piece> pieces = SplitFormat(parts[i].format);
        std::vector<std::string> values(pieces.size());
        ScoreContext scoring = {&speakerName, nation};
        if (!RecoverValues(pieces, parts[i].text, &values, ScoreValue, &scoring)) {
            VoiceLog("    token values not recovered\n");
            continue;
        }
        for (size_t k = 0; k < pieces.size(); k++) {
            if (pieces[k].token) {
                VoiceLog("    @%s = [%s]\n", pieces[k].text.c_str(), values[k].c_str());
            }
        }
        // A whole-line clip for these token values reads better than stitched pieces; the player's typed name is
        // never spoken, so it is not part of the key.
        std::string whole = prefix + hex + "~";
        bool firstValue = true;
        for (size_t k = 0; k < pieces.size(); k++) {
            if (pieces[k].token && pieces[k].text != "PCNAME") {
                whole += (firstValue ? "" : "|") + Lower(values[k]);
                firstValue = false;
            }
        }
        const std::string* wholeFile = Lookup(whole, nation);
        VoiceLog("    whole %s -> %s\n", whole.c_str(), wholeFile != NULL ? wholeFile->c_str() : "(none)");
        if (wholeFile != NULL) {
            files.push_back(*wholeFile);
            continue;
        }
        for (size_t k = 0; k < pieces.size(); k++) {
            char index[16];
            sprintf(index, ".%d", (int)k);
            // "~m": more of the sentence follows this token's value, so its clip cut from within a line
            // (<key>~m) is said if there is one; the plain clip was said alone and ends as a sentence does.
            const char* mid = "";
            if (pieces[k].token) {
                // "-": a token the spoken line leaves out, though the speaker has clips for it.
                const std::string* marker = Lookup(prefix + hex + index, nation);
                if (marker != NULL && *marker == "-") {
                    VoiceLog("    piece @%s silent\n", pieces[k].text.c_str());
                    continue;
                }
                if (marker != NULL && *marker == "~m") {
                    mid = "~m";
                }
            }
            std::string key = pieces[k].token ? *speaker + "." + pieces[k].text + "." + Lower(values[k])
                                              : prefix + hex + index;
            const std::string* file = *mid ? Lookup(key + mid, nation) : NULL;
            if (file != NULL) {
                key += mid;
            } else {
                file = Lookup(key, nation);
            }
            VoiceLog("    piece %s -> %s\n", key.c_str(), file != NULL ? file->c_str() : "(none)");
            if (file != NULL) {
                files.push_back(*file);
            } else if (pieces[k].token && pieces[k].text == "NUM") {
                // A number with no clip of its own is said word by word.
                std::string digits;
                for (size_t c = 0; c < values[k].size(); c++) {
                    if (values[k][c] >= '0' && values[k][c] <= '9') {
                        digits += values[k][c];
                    }
                }
                if (!digits.empty() && digits.size() <= 6) {
                    std::vector<std::string> chunks;
                    NumberChunks(atol(digits.c_str()), &chunks);
                    for (size_t c = 0; c < chunks.size(); c++) {
                        const std::string* chunkFile = *mid ? Lookup(*speaker + ".WORD." + chunks[c] + mid, nation) : NULL;
                        if (chunkFile == NULL) {
                            chunkFile = Lookup(*speaker + ".WORD." + chunks[c], nation);
                        }
                        VoiceLog("      %s%s -> %s\n", chunks[c].c_str(), mid, chunkFile != NULL ? chunkFile->c_str() : "(none)");
                        if (chunkFile != NULL) {
                            files.push_back(*chunkFile);
                            continue;
                        }
                        // Word by word: "fifty-eight" -> fifty, eight.
                        const std::string& chunk = chunks[c];
                        for (size_t start = 0; start < chunk.size();) {
                            size_t end = chunk.find_first_of("_-", start);
                            if (end == std::string::npos) {
                                end = chunk.size();
                            }
                            const std::string* wordFile =
                                Lookup(*speaker + ".WORD." + chunk.substr(start, end - start), nation);
                            if (wordFile != NULL) {
                                files.push_back(*wordFile);
                            }
                            start = end + 1;
                        }
                    }
                }
            }
        }
    }
    if (files.empty()) {
        return false;
    }
    if (once) {
        // Compared by what would be said, so a change elsewhere in the text ("Your inquiries here are completed.")
        // does not repeat it.
        std::string said;
        for (size_t i = 0; i < files.size(); i++) {
            said += files[i] + "|";
        }
        if (said == s_voiceOnceSaid) {
            VoiceLog("  said already\n");
            return false;
        }
        s_voiceOnceSaid = said;
    }

    // Join the clips into one in-memory .wav, after a lead-in of silence.
    WavPcm first;
    std::vector<unsigned char> pcm;
    size_t leadBytes = 0;
    for (size_t i = 0; i < files.size(); i++) {
        WavPcm clip;
        if (!ReadWav(s_voiceDir + files[i], &clip)) {
            VoiceLog("  unreadable clip %s\n", files[i].c_str());
            continue;
        }
        VoiceLog("  clip %s: %u bytes of sound\n", files[i].c_str(), (unsigned int)clip.data.size());
        if (pcm.empty() && first.data.empty()) {
            first.data.swap(clip.data);
            memcpy(first.fmt, clip.fmt, 16);
            unsigned int rate = first.fmt[4] | (first.fmt[5] << 8) | (first.fmt[6] << 16) | ((unsigned int)first.fmt[7] << 24);
            unsigned int align = first.fmt[12] | (first.fmt[13] << 8);
            pcm.assign((size_t)rate * (VOICE_LEAD_IN_MS + leadInMs + ReplyLeftMs()) / 1000 * align, 0);
            leadBytes = pcm.size();
            pcm.insert(pcm.end(), first.data.begin(), first.data.end());
        } else if (memcmp(clip.fmt, first.fmt, 16) == 0) {
            AppendOverlapped(&pcm, clip, leadBytes);
        } else {
            VoiceLog("  clip %s is in another format, skipped\n", files[i].c_str());
        }
    }
    if (pcm.empty()) {
        return false;
    }
    StopVoice();
    s_voiceWav.reserve(44 + pcm.size());
    s_voiceWav.insert(s_voiceWav.end(), (const unsigned char*)"RIFF", (const unsigned char*)"RIFF" + 4);
    Put32(&s_voiceWav, (unsigned int)(36 + pcm.size()));
    s_voiceWav.insert(s_voiceWav.end(), (const unsigned char*)"WAVEfmt ", (const unsigned char*)"WAVEfmt " + 8);
    Put32(&s_voiceWav, 16);
    s_voiceWav.insert(s_voiceWav.end(), first.fmt, first.fmt + 16);
    s_voiceWav.insert(s_voiceWav.end(), (const unsigned char*)"data", (const unsigned char*)"data" + 4);
    Put32(&s_voiceWav, (unsigned int)pcm.size());
    s_voiceWav.insert(s_voiceWav.end(), pcm.begin(), pcm.end());

    s_voiceSample = AIL_allocate_sample_handle(g_audioSystem.m_driver->m_digitalDriver);
    if (s_voiceSample == NULL) {
        s_voiceWav.clear();
        return false;
    }
    if (AIL_set_named_sample_file(s_voiceSample, ".wav", s_voiceWav.data(), (U32)s_voiceWav.size(), 0) == 0) {
        StopVoice();
        return false;
    }
    VolumeChannel* channel = g_audioSystem.GetChannel(VC_Sound);
    float volume = channel != NULL ? channel->GetVolume() : 1.0f;
    AIL_set_sample_volume_pan(s_voiceSample, volume < 0.0f ? 0.0f : (volume > 1.0f ? 1.0f : volume), 0.5f);
    if (onlyCaptain) {
        int slow = CaptainSlowPercent();
        if (slow > 0) {
            unsigned int rate = first.fmt[4] | (first.fmt[5] << 8) | (first.fmt[6] << 16) | ((unsigned int)first.fmt[7] << 24);
            AIL_set_sample_playback_rate(s_voiceSample, (S32)(rate * (100 - slow) / 100));
            VoiceLog("  the captain aged: %s head, %d%% slower\n", PlayerHeadAge(g_player.aging, false), slow);
        }
    }
    AIL_start_sample(s_voiceSample);
    s_voiceFree = false;
    return true;
}

// The parts that make up text (g_strBuffer for a box), and takes the recorded parts: a text made once is said once,
// unless it is found again among the remembered ones. NULL when none do.
static const VoicePart* TakeParts(const char* text, int* count) {
    static VoicePart taken[VOICE_MAX_PARTS];
    int recorded = s_voicePartsOverflowed ? 0 : s_voicePartCount;
    memcpy(taken, s_voiceParts, recorded * sizeof(VoicePart));
    Remember(taken, recorded);
    s_voicePartCount = 0;
    s_voicePartsOverflowed = false;
    const VoicePart* parts = FindParts(taken, recorded, text, count);
    if (parts == NULL && recorded != 0 && s_voiceLog != NULL) {
        VoiceLog("box: the parts do not make up the text\n  text: %s\n  parts: %s\n", Escaped(text).c_str(),
                 Escaped(Joined(taken, recorded).c_str()).c_str());
    }
    return parts;
}

VoiceBoxScope::VoiceBoxScope(bool once) : m_playing(false) {
    int count = 0;
    const VoicePart* parts = TakeParts(g_strBuffer, &count);
    if (parts != NULL && SpeakParts(parts, count, once, -1, 0)) {
        m_playing = true;
        s_voiceBoxUp = true;
    }
}

bool VoiceSay(int nation, int delayMs) {
    int count = 0;
    const VoicePart* parts = TakeParts(g_strBuffer, &count);
    if (parts == NULL || !SpeakParts(parts, count, false, nation, delayMs)) {
        return false;
    }
    s_voiceFree = true;
    return true;
}

static std::string s_drawnSaid;  // the text VoiceSayDrawn said last

void VoiceSayDrawn(const char* text) {
    if (text == NULL || *text == '\0') {
        return;
    }
    if (s_voiceFree && s_drawnSaid == text && s_voiceSample != NULL && AIL_sample_status(s_voiceSample) != SMP_DONE) {
        return;  // still saying it
    }
    if (!s_voiceLoaded) {
        LoadManifest();
    }
    int count = 0;
    const VoicePart* parts = FindParts(s_voiceParts, s_voicePartsOverflowed ? 0 : s_voicePartCount, text, &count);
    if (parts != NULL && SpeakParts(parts, count, false, -1, 0)) {
        s_voiceFree = true;
        s_drawnSaid = text;
    }
}

void VoiceAudioShutdown() {
    StopVoice();
    StopReply();
    s_voiceFree = false;
    s_captionPending.clear();
}

void VoiceHush() {
    if (s_voiceFree) {
        StopVoice();
        s_voiceFree = false;
    }
    s_captionPending.clear();
}

// The text's letters and digits, lower case, after prefix: a caption's or a reply's key, whatever became of its
// apostrophes and line breaks. digits false: a reply's, which leaves out the numbers a choice shows ("Attack the town.
// (40 pirates vs. 60 soldiers)"); they are not said.
static std::string LettersKey(const char* prefix, const char* text, bool digits = true) {
    std::string key = prefix;
    for (const char* p = text; *p != '\0'; p++) {
        char c = *p;
        if (c >= 'A' && c <= 'Z') {
            key += (char)(c - 'A' + 'a');
        } else if ((c >= 'a' && c <= 'z') || (digits && c >= '0' && c <= '9')) {
            key += c;
        }
    }
    return key;
}

static bool VoicePlaying() {
    return s_voiceSample != NULL && AIL_sample_status(s_voiceSample) != SMP_DONE;
}

// Says the line keyed by key (LettersKey's): a part of its own, its format and text the key.
static bool SayKeyed(const std::string& key) {
    static VoicePart part;
    strncpy(part.format, key.c_str(), VOICE_FORMAT_SIZE - 1);
    part.format[VOICE_FORMAT_SIZE - 1] = '\0';
    strncpy(part.text, key.c_str(), VOICE_TEXT_SIZE - 1);
    part.text[VOICE_TEXT_SIZE - 1] = '\0';
    return SpeakParts(&part, 1, false, -1, 0);
}

static void SayCaption(const std::string& key) {
    s_voicePartCount = 0;  // the box text recorded before is not this
    s_voicePartsOverflowed = false;
    if (SayKeyed(key)) {
        s_voiceFree = true;
    }
}

void VoiceCaption(const char* text) {
    if (!s_voiceLoaded) {
        LoadManifest();
    }
    std::string key = LettersKey("caption:", text);
    if (s_voiceFree && VoicePlaying()) {
        s_captionPending = key;  // after the one being said
        return;
    }
    SayCaption(key);
}

void VoiceCaptionTick() {
    if (!s_captionPending.empty() && !VoicePlaying()) {
        std::string key = s_captionPending;
        s_captionPending.clear();
        SayCaption(key);
    }
}

static bool HasKeyedLine(const std::string& key) {
    char hex[16];
    sprintf(hex, "spk.%08x", Fnv1a(key.c_str()));
    return s_voiceManifest.find(hex) != s_voiceManifest.end();
}

bool VoiceSayOneOf(const char* key) {
    if (key == NULL || !g_bCharacterVocals) {
        return false;
    }
    if (!s_voiceLoaded) {
        LoadManifest();
    }
    std::string chosen = key;
    if (!HasKeyedLine(chosen)) {
        int count = 0;
        char name[VOICE_FORMAT_SIZE];
        for (;;) {
            snprintf(name, sizeof(name), "%s%d", key, count + 1);
            if (!HasKeyedLine(name)) {
                break;
            }
            count++;
        }
        if (count == 0) {
            VoiceLog("say one of %s: (none)\n", key);
            return false;
        }
        // its own generator: the game's rand() draws stay as they were
        static unsigned int s_pick = GetTickCount();
        s_pick = s_pick * 1103515245u + 12345u;
        snprintf(name, sizeof(name), "%s%d", key, (int)((s_pick >> 16) % (unsigned int)count) + 1);
        chosen = name;
    }
    VoiceLog("say one of %s: %s\n", key, chosen.c_str());
    if (!SayKeyed(chosen)) {
        return false;
    }
    s_voiceFree = true;
    return true;
}

void VoiceBoxScope::Reply(const char* choice) {
    if (choice == NULL || !g_bCharacterVocals) {
        return;
    }
    if (!s_voiceLoaded) {
        LoadManifest();
    }
    std::string key = LettersKey("reply:", choice, false);
    char hex[16];
    sprintf(hex, "spk.%08x", Fnv1a(key.c_str()));
    if (s_voiceManifest.find(hex) == s_voiceManifest.end()) {
        VoiceLog("reply (none) %s: %s\n", key.c_str(), Escaped(choice).c_str());  // a menu's line, a trade
        return;
    }
    VoiceLog("reply: %s\n", Escaped(choice).c_str());
    StopReply();
    if (!SayKeyed(key)) {
        return;
    }
    // It goes on after the box: off the box's sample, which the scope stops, onto the reply's. Swapping the vectors
    // keeps the buffer the sample plays from where it is.
    s_replySample = s_voiceSample;
    s_voiceSample = NULL;
    s_replyWav.swap(s_voiceWav);
    s_voiceWav.clear();
    if (m_playing) {
        m_playing = false;
        s_voiceBoxUp = false;
    }
}

VoiceBoxScope::~VoiceBoxScope() {
    if (m_playing) {
        StopVoice();
        s_voiceBoxUp = false;
    }
}

#endif
