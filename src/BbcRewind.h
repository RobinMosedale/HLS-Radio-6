#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "Audio.h"
#include "RadioConfig.h"
#include "RadioUI.h"
#include "BbcSchedule.h"

#define REWIND_HTTP_PORT        8088
#define REWIND_TASK_STACK       4096
#define REWIND_TASK_PRIO        1
#define REWIND_TASK_CORE        1
#define REWIND_TASK_DELAY_MS    2
#define REWIND_CLIENT_WAIT_MS   200
#define REWIND_FETCH_TIMEOUT_MS 3000
#define REWIND_MAX_OFFSET_SEC   21300
#define REWIND_PROG_PAD_SEC     0
#define REWIND_NUDGE_SEC        30
#define REWIND_SEG_DURATION_MS  6400
#define REWIND_TARGET_DUR_SEC   6
#define REWIND_WINDOW_SEGS      5
#define REWIND_HOST_LEN         96
#define REWIND_PREFIX_LEN       160
#define REWIND_LOOP_OCTETS      "127." "0." "0." "1"
#define REWIND_PORT_STR         "8088"
#define REWIND_LOCAL_URL        "http://" REWIND_LOOP_OCTETS ":" REWIND_PORT_STR "/rewind.m3u8"

// DATA STRUCTURE: RewindState
// PURPOSE: Holds anchored BBC HLS sequence state and programme title for sliding .m3u8.
struct RewindState {
    bool active;
    uint32_t offsetSec;
    uint32_t baseSeq;
    unsigned long anchorMs;
    char host[REWIND_HOST_LEN];
    char pathPrefix[REWIND_PREFIX_LEN];
    char progTitle[BBC_PROG_TITLE_LEN];
};

class BbcRewind {
public:
    static void registerRoutes(WebServer& server, RadioConfig& cfg);
    static void trigger(bool isProg, uint32_t sec, int32_t deltaSec);
    static void servicePending(RadioConfig& cfg, Audio& audio, RadioUI& ui);
    static const RewindState& getState();
    static bool isBusy();
    static void reset();
};
// END OF FILE
