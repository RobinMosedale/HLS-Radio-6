#pragma once
#include <Arduino.h>
#include <time.h>

#define BBC_SVC_ID_LEN          48
#define BBC_PROG_TITLE_LEN      80
#define BBC_NEXT_TIME_LEN       8
#define BBC_CATCHUP_MAX_ITEMS   24
#define RMS_FETCH_TIMEOUT_MS    8000
#define RMS_API_HOST            "rms." "api." "bbc." "co.uk"
#define RMS_API_PATH            "/v2/broadcasts/latest?offset=0&limit=120&service="

// DATA STRUCTURE: BbcProgInfo
// PURPOSE: Holds current and next programme titles and start/end bounds for targetUtc.
struct BbcProgInfo {
    bool valid;
    uint32_t elapsedFromStartSec;
    time_t endUtc;
    char title[BBC_PROG_TITLE_LEN];
    char nextTitle[BBC_PROG_TITLE_LEN];
    char nextTime[BBC_NEXT_TIME_LEN];
};

// DATA STRUCTURE: BbcCatchUpSlot
// PURPOSE: Compact record of a past broadcast within the 6-hour HLS rewind window.
struct BbcCatchUpSlot {
    time_t startUtc;
    char title[BBC_PROG_TITLE_LEN];
};

class BbcSchedule {
public:
    static BbcProgInfo fetchProgrammeAt(const char* liveUrl, time_t targetUtc);
    static void refreshLiveCache(const char* liveUrl);
    static bool advanceOnRollover();
    static const BbcProgInfo& getCachedLive();
    static size_t getCatchUpSlots(const BbcCatchUpSlot** outSlots);
    static void clearCache();
};
// END OF FILE