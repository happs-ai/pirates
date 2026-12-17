#ifndef AUDIO_VOICE_H
#define AUDIO_VOICE_H

// PIRATES_VOICE is hibachirat's mod as a whole (voices, the player's ageing heads and health, enlarged pictures, cheats),
// built on upstream's modern build and only with it: the project defines it in the PIRATES_MODERN configuration, never
// in the matching build.
#if defined(PIRATES_VOICE) && !defined(PIRATES_MODERN)
#error PIRATES_VOICE (hibachirat-pirates) builds on PIRATES_MODERN
#endif

// Spoken dialogue (hibachirat-pirates, not the original's). Built only with PIRATES_VOICE.
//
// Every dialog box's text is made by g_textFormatter (core/TextFormat) and shown by ShowMessageBox
// (ui/MessageBox). The formatter reports each format string and what it became; when a box opens, the box's
// formats are looked up in Assets/voice/manifest.tsv and the clips found are joined and played on a sample of
// their own, after the stock vocals, until the box closes. Lines with no clips stay silent.
//
// manifest.tsv, one "key<TAB>file" per line (file relative to Assets/voice/; '#' starts a comment):
//   spk.<fmt>          the speaker of a format: a voice name, e.g. "governor" (no clip; required to voice it),
//                      or "*" for a line several characters say (the logbook's events): it takes the voice of the
//                      box's first named speaker, and its line keys are prefixed "<speaker>/"
//   <fmt>~<v1>|<v2>    a whole-line clip for these token values (lowercased, spaces as _, @PCNAME left out);
//                      tried before the pieces
//   <fmt>.<n>          the clip for the format's n-th piece (pieces: the text between @TOKENs, and the tokens);
//                      "-" for a token piece the line does not say (its value clip is skipped); "~m" for one
//                      the sentence goes on after: its value's "~m" clip (and number chunks') is said if there is one
//   <spk>.<TOKEN>.<v>  the clip for a token's value in that voice, v lowercased, e.g. governor.RANK.captain;
//                      <spk>.<TOKEN>.<v>~m: the same cut out of a line, said on (not as the sentence's end)
//   <spk>.WORD.<w>     numbers, for an @NUM with no clip, in chunks: 0..99 ("fifty-eight"), "<1..9>_hundred",
//                      "<1..99>_thousand"; a missing chunk is said by its words ("fifty", "eight", "hundred");
//                      <spk>.WORD.<w>~m as above
// <fmt> is the FNV-1a 32 of the format string as 8 lower-case hex digits (a movie subtitle's: see VoiceCaption).
// Any key may be followed by "@n<nation>" (eNation of the town last visited), which is tried first. Clips are PCM
// .wav, all in one format.

#ifdef PIRATES_VOICE

// Config.ini [HibachiratMod] CharacterVocals, the Audio page's Character Vocals: true (the default), the characters speak;
// false, nothing of ours is said and the game's own vocals (its invented language) play as in the original.
extern bool g_bCharacterVocals;

// core/TextFormat: a format string was expanded into the formatter's output.
void VoiceRecordText(const char* output, const char* format, const char* text, bool append);

// audio/SoundNames: true while a voiced box is up, so the speaker's stock vocal is not played over it.
bool VoiceIsSpeaking();
// True when the text made since the last box has a voiced line, so a box about to show it will speak: the caller
// skips a stock vocal it would start first (town/TownLeaders PlayLeaderMusic: the abbot's, the chief's, the haven's).
bool VoiceHasLine();

// ui/MessageBox: plays the box's voice for as long as the scope lasts. once: a text shown again and again (the
// tavern's room, town/TownGossip ChooseTavernPerson) is not said twice in a row.
// While one lives, a box with shared lines ("*") and no named speaker says them in this voice: the scene's speaker,
// for a line several characters say through one function (quest/Missions.cpp CreateRaymondoQuest, quest/VillainQuests
// GetVillainQuestInfo: the daughter after a dance, the barmaid, the traveller). Scopes nest.
class VoiceSpeakerScope {
public:
    explicit VoiceSpeakerScope(const char* speaker);
    ~VoiceSpeakerScope();

private:
    const char* m_previous;
};

class VoiceBoxScope {
public:
    explicit VoiceBoxScope(bool once = false);
    ~VoiceBoxScope();
    // The player chose this line of the box: said in the player's voice if the manifest has it (keyed by
    // "reply:" + its letters in lower case, as a caption is but without digits: a line showing a token's value has a
    // key for each value), on after the box closes; the next voice waits for it.
    void Reply(const char* choice);

private:
    bool m_playing;
};

// Text the game draws itself, not in a box (menu/IntroScene's captions): says the text last made into g_strBuffer,
// in the voice of the given nation (-1: the town's), after delayMs (the caption shows up later than its shot), until
// it ends, VoiceHush, or another voice. True when it plays.
bool VoiceSay(int nation, int delayMs);
// A line keyed by name, not shown anywhere (lines.json "format": the key): key itself if the manifest has it, else
// one of key1, key2, ... at random. In the voice of the town's nation, until it ends, VoiceHush or another voice.
// dance/Dance.cpp: the daughter's cheer when she is delighted ("dance:delighted"), in place of her stock one; the
// console's "voice". True when it plays.
bool VoiceSayOneOf(const char* key);
// audio/AudioManager Shutdown, before Miles closes (a career's start, a loaded game, the main menu, the end): stops
// and releases every sample of ours. Miles frees them with its driver; a handle kept past that (the player's last
// reply) crashed the next voice, which asks how much of the reply is left.
void VoiceAudioShutdown();
// Stops what VoiceSay, VoiceSayDrawn or VoiceCaption are saying (a box's voice is left alone).
void VoiceHush();
// A text made earlier and drawn now (a duel's challenge, duel/DuelIntro PlayDuelIntro's caption): said if it is one
// of the last texts made with a voiced line; not again while it is still being said. Boxes find theirs the same way
// (the duel's victory and defeat lines).
void VoiceSayDrawn(const char* text);

// A movie's subtitle as it comes up (platform/MovieAndGamepad): said by its manifest entry, keyed by
// "caption:" + its letters and digits in lower case (spk.<fnv of that> etc.); a subtitle that comes up while the one
// before is still being said waits for it. VoiceCaptionTick, every frame, starts it.
void VoiceCaption(const char* text);
void VoiceCaptionTick();

#endif

#endif
