#ifndef GAME_EVENTLOG_H
#define GAME_EVENTLOG_H

#include "game/GameTypes.h"

class FFont;

// What FormatLogbookEntry reports about the entry it formatted.
enum eLogbookImportance
{
    LI_News = 0,
    LI_PlayerDeed = 1,
    LI_Montalban = 2,
};

void DrawHudTextRight(const char* text, int x, int y, int colour, FFont* font);
int AddLogEvent(char eventType, int arg1, int arg2, int arg3);
void DescribeLogEvent(int eventIndex);
void FormatLogbookEntry(int arg1, int eventIndex, int arg2, int arg3, int* pImportance);
void ShowLogbookPage(int backdrop, const char* backgroundImage, int showTypes, int unhideTypes, int x);
// Sets the flags of the g_oldEventLog entry with the key (kind, location), or adds one in the first free slot (kind
// -1); false when the log is full.
bool AddOrUpdateOldEventLog(int kind, int location, int flags);
#ifdef PIRATES_RESTORED
// The index of the newest entry of this type, shown or hidden; -1 when the log has none.
int FindLatestLogEvent(int eventType);
#endif

#endif
