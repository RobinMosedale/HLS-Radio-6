#include "BbcRewind.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "StreamGuard.h"

#define SEQ_TAG_LEN         22
#define SCHEME_SEP_LEN      3
#define MS_PER_SEC          1000UL
#define HTTP_STATUS_OK      200

extern void playActiveFavourite();

static WiFiServer s_loopServer(REWIND_HTTP_PORT);
static RewindState s_state = {false, 0, 0, 0, "", "", ""};
static volatile bool s_pending = false;
static volatile bool s_reqProgStart = false;
static volatile uint32_t s_reqOffsetSec = 0;
static volatile int32_t s_reqDeltaSec = 0;
static bool s_taskStarted = false;

static void rewindServerTask(void* param) {
    (void)param;
    s_loopServer.begin();
    for (;;) {
        WiFiClient client = s_loopServer.accept();
        if (client) {
            unsigned long deadline = millis() + REWIND_CLIENT_WAIT_MS;
            while (client.connected() && !client.available() && millis() < deadline) vTaskDelay(1);
            while (client.available()) client.read();
            uint32_t curSeq = s_state.baseSeq + ((millis() - s_state.anchorMs) / REWIND_SEG_DURATION_MS);
            String body = "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:" + String(REWIND_TARGET_DUR_SEC) + "\n#EXT-X-MEDIA-SEQUENCE:" + String(curSeq) + "\n";
            for (int i = 0; i < REWIND_WINDOW_SEGS; i++) {
                body += "#EXTINF:6.400,\nhttp://" + String(s_state.host) + String(s_state.pathPrefix) + String(curSeq + i) + ".ts\n";
            }
            client.print("HTTP/1.1 200 OK\r\nContent-Type: application/vnd.apple.mpegurl\r\nConnection: close\r\nContent-Length: " + String(body.length()) + "\r\n\r\n" + body);
            client.flush();
            client.stop();
        }
        vTaskDelay(pdMS_TO_TICKS(REWIND_TASK_DELAY_MS));
    }
}

static bool anchorFromLiveManifest(const char* liveUrl, uint32_t offsetSec) {
    HTTPClient http;
    http.setTimeout(REWIND_FETCH_TIMEOUT_MS);
    if (!http.begin(liveUrl)) return false;
    int code = http.GET();
    String payload = (code == HTTP_STATUS_OK) ? http.getString() : "";
    http.end();
    int seqPos = payload.indexOf("#EXT-X-MEDIA-SEQUENCE:");
    int tsPos = payload.indexOf(".ts");
    if (seqPos < 0 || tsPos < 0) return false;
    uint32_t liveSeq = (uint32_t)payload.substring(seqPos + SEQ_TAG_LEN).toInt();
    int lineStart = payload.lastIndexOf('\n', tsPos) + 1;
    int dashPos = payload.lastIndexOf('-', tsPos);
    String tsPrefix = payload.substring(lineStart, dashPos + 1);
    String urlStr(liveUrl);
    int hostStart = urlStr.indexOf("://") + SCHEME_SEP_LEN;
    int pathStart = urlStr.indexOf('/', hostStart);
    String host = urlStr.substring(hostStart, pathStart);
    if (!tsPrefix.startsWith("/")) tsPrefix = urlStr.substring(pathStart, urlStr.lastIndexOf('/') + 1) + tsPrefix;
    uint32_t backSegs = (offsetSec * MS_PER_SEC) / REWIND_SEG_DURATION_MS;
    if (liveSeq <= backSegs) return false;
    s_state.baseSeq = liveSeq - backSegs;
    s_state.anchorMs = millis();
    s_state.offsetSec = offsetSec;
    strlcpy(s_state.host, host.c_str(), sizeof(s_state.host));
    strlcpy(s_state.pathPrefix, tsPrefix.c_str(), sizeof(s_state.pathPrefix));
    s_state.active = true;
    return true;
}

void BbcRewind::trigger(bool isProg, uint32_t sec, int32_t deltaSec) {
    s_reqProgStart = isProg;
    s_reqOffsetSec = (sec > REWIND_MAX_OFFSET_SEC) ? REWIND_MAX_OFFSET_SEC : sec;
    s_reqDeltaSec = deltaSec;
    s_pending = true;
}

void BbcRewind::registerRoutes(WebServer& server, RadioConfig& cfg) {
    (void)cfg;
    server.on("/api/rewind", HTTP_POST, [&server]() {
        bool isProg = (server.hasArg("mode") && server.arg("mode") == "prog");
        uint32_t sec = server.hasArg("sec") ? (uint32_t)server.arg("sec").toInt() : 0;
        int32_t delta = server.hasArg("delta") ? (int32_t)server.arg("delta").toInt() : 0;
        trigger(isProg, sec, delta);
        server.send(HTTP_STATUS_OK, "application/json", "{\"ok\":true}");
    });
    server.on("/api/rewind", HTTP_GET, [&server]() {
        server.send(HTTP_STATUS_OK, "application/json", "{\"active\":" + String(s_state.active ? "true" : "false") + ",\"sec\":" + String(s_state.offsetSec) + ",\"title\":\"" + String(s_state.progTitle) + "\"}");
    });
}

void BbcRewind::servicePending(RadioConfig& cfg, Audio& audio, RadioUI& ui) {
    if (!s_pending) return;
    s_pending = false;
    const FavStation& st = cfg.getFavourite(cfg.getActiveFavIndex());
    if (!strstr(st.url, ".norewind.m3u8")) { ui.drawCurrentScreen(); return; }
    StreamGuard::onTuneStart(true);
    audio.stopSong();
    time_t nowUtc = time(nullptr);
    int32_t offset = (s_reqDeltaSec != 0) ? ((int32_t)s_state.offsetSec + s_reqDeltaSec) : (int32_t)s_reqOffsetSec;
    if (s_reqProgStart) {
        time_t cursorUtc = nowUtc - (time_t)s_state.offsetSec;
        BbcProgInfo prog = BbcSchedule::fetchProgrammeAt(st.url, cursorUtc);
        if (!prog.valid) { reset(); playActiveFavourite(); ui.drawCurrentScreen(); return; }
        offset = (int32_t)(prog.elapsedFromStartSec + REWIND_PROG_PAD_SEC);
        strlcpy(s_state.progTitle, prog.title, sizeof(s_state.progTitle));
    } else if (offset > 0) {
        BbcProgInfo prog = BbcSchedule::fetchProgrammeAt(st.url, nowUtc - (time_t)offset);
        if (prog.valid) strlcpy(s_state.progTitle, prog.title, sizeof(s_state.progTitle));
    }
    if (offset <= 0) { reset(); playActiveFavourite(); ui.drawCurrentScreen(); return; }
    if (offset > REWIND_MAX_OFFSET_SEC) offset = REWIND_MAX_OFFSET_SEC;
    if (!s_taskStarted) {
        xTaskCreatePinnedToCore(rewindServerTask, "RewindHttp", REWIND_TASK_STACK, nullptr, REWIND_TASK_PRIO, nullptr, REWIND_TASK_CORE);
        s_taskStarted = true;
    }
    if (anchorFromLiveManifest(st.url, (uint32_t)offset)) {
        audio.connecttohost(REWIND_LOCAL_URL);
        StreamGuard::markConnected();
    }
    ui.drawCurrentScreen();
}

const RewindState& BbcRewind::getState() { return s_state; }
bool BbcRewind::isBusy() { return s_pending; }
void BbcRewind::reset() { s_state.active = false; s_state.offsetSec = 0; *s_state.progTitle = '\0'; }
// END OF FILE
