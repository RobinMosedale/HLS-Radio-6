#include "BbcSchedule.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define HTTP_STATUS_OK      200
#define ISO_MIN_LEN         20
#define SEC_PER_MIN         60L
#define SEC_PER_HOUR        3600L
#define SEC_PER_DAY         86400L
#define TIME_SYNC_MIN_EPOCH 1700000000L
#define RMS_BUF_MAX_BYTES   524288
#define RMS_READ_STALL_MS   2500
#define RMS_RETRY_DELAY_MS  250
#define CATCHUP_WINDOW_SEC  21300L

static BbcProgInfo s_liveCache = {false, 0, 0, "", "", ""};
static BbcCatchUpSlot s_cuSlots[BBC_CATCHUP_MAX_ITEMS];
static size_t s_cuCount = 0;

static bool extractServiceId(const char* liveUrl, char* outId, size_t maxLen) {
    const char* end = strstr(liveUrl, ".isml/");
    if (!end) return false;
    const char* start = end;
    while (start > liveUrl && *(start - 1) != '/') start--;
    size_t len = (size_t)(end - start);
    if (len == 15 && strncmp(start, "bbc_local_radio", 15) == 0 && start > liveUrl + 1) {
        end = start - 1;
        start = end;
        while (start > liveUrl && *(start - 1) != '/') start--;
        len = (size_t)(end - start);
    }
    if (len == 0 || len >= maxLen) return false;
    memcpy(outId, start, len);
    outId[len] = '\0';
    return true;
}

static bool parseIsoUtc(const char* iso, time_t& outEpoch) {
    if (!iso || strlen(iso) < ISO_MIN_LEN) return false;
    int y = 0, m = 0, d = 0, hr = 0, mn = 0, sc = 0;
    if (sscanf(iso, "%d-%d-%dT%d:%d:%d", &y, &m, &d, &hr, &mn, &sc) != 6) return false;
    y -= (m <= 2);
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long days = era * 146097L + (long)doe - 719468L;
    outEpoch = (time_t)(days * SEC_PER_DAY + hr * SEC_PER_HOUR + mn * SEC_PER_MIN + sc);
    return (outEpoch > TIME_SYNC_MIN_EPOCH);
}

static BbcProgInfo queryRmsSchedule(const char* liveUrl, time_t targetUtc, bool saveCatchUp) {
    BbcProgInfo info = {false, 0, 0, "", "", ""};
    time_t nowUtc = time(nullptr);
    char svcId[BBC_SVC_ID_LEN];
    if (!(nowUtc >= TIME_SYNC_MIN_EPOCH) || !(targetUtc >= TIME_SYNC_MIN_EPOCH) || !extractServiceId(liveUrl, svcId, sizeof(svcId))) return info;

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(RMS_FETCH_TIMEOUT_MS);
    String rmsUrl = String("https://") + RMS_API_HOST + RMS_API_PATH + svcId;
    if (!http.begin(client, rmsUrl)) return info;
    http.addHeader("Accept-Encoding", "identity");
    int code = http.GET();
    char* buf = (code == HTTP_STATUS_OK) ? (char*)ps_malloc(RMS_BUF_MAX_BYTES) : nullptr;
    if (!buf) { http.end(); return info; }

    Stream* stream = http.getStreamPtr();
    size_t total = 0;
    unsigned long lastRead = millis();
    while ((http.connected() || stream->available()) && total + 1 < RMS_BUF_MAX_BYTES) {
        if (stream->available()) { total += stream->readBytes(buf + total, RMS_BUF_MAX_BYTES - 1 - total); lastRead = millis(); }
        else if (millis() - lastRead > RMS_READ_STALL_MS) break;
        else delay(2);
    }
    buf[total] = '\0';
    http.end();

    JsonDocument filter;
    JsonObject itemFilter = filter["data"].add<JsonObject>();
    itemFilter["start"] = true;
    itemFilter["end"] = true;
    itemFilter["programme"]["titles"]["primary"] = true;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, buf, total, DeserializationOption::Filter(filter));
    free(buf);
    if (err) return info;

    if (saveCatchUp) s_cuCount = 0;
    time_t minCuStart = nowUtc - CATCHUP_WINDOW_SEC;
    JsonArray arr = doc["data"].as<JsonArray>();
    for (size_t i = 0; i < arr.size(); i++) {
        JsonObject el = arr[i];
        time_t startUtc = 0, endUtc = 0;
        if (!parseIsoUtc(el["start"], startUtc) || !parseIsoUtc(el["end"], endUtc)) continue;
        const char* tit = el["programme"]["titles"]["primary"] | "BBC Programme";

        if (saveCatchUp && startUtc >= minCuStart && startUtc <= nowUtc) {
            if (s_cuCount >= BBC_CATCHUP_MAX_ITEMS) {
                memmove(s_cuSlots, s_cuSlots + 1, (BBC_CATCHUP_MAX_ITEMS - 1) * sizeof(BbcCatchUpSlot));
                s_cuCount = BBC_CATCHUP_MAX_ITEMS - 1;
            }
            s_cuSlots[s_cuCount].startUtc = startUtc;
            strlcpy(s_cuSlots[s_cuCount].title, tit, sizeof(s_cuSlots[s_cuCount].title));
            s_cuCount++;
        }

        if (!info.valid && targetUtc >= startUtc && targetUtc < endUtc && nowUtc >= startUtc) {
            info.elapsedFromStartSec = (uint32_t)(nowUtc - startUtc);
            info.endUtc = endUtc;
            strlcpy(info.title, tit, sizeof(info.title));
            if (i + 1 < arr.size()) {
                JsonObject nxt = arr[i + 1];
                const char* nStart = nxt["start"] | "";
                strlcpy(info.nextTitle, nxt["programme"]["titles"]["primary"] | "", sizeof(info.nextTitle));
                if (strlen(nStart) >= 16) snprintf(info.nextTime, sizeof(info.nextTime), "%.5s", nStart + 11);
            }
            info.valid = true;
        }
    }
    return info;
}

BbcProgInfo BbcSchedule::fetchProgrammeAt(const char* liveUrl, time_t targetUtc) {
    return queryRmsSchedule(liveUrl, targetUtc, false);
}

void BbcSchedule::refreshLiveCache(const char* liveUrl) {
    clearCache();
    if (!liveUrl || !strstr(liveUrl, ".norewind.m3u8")) return;
    for (int attempt = 0; attempt < 2 && !s_liveCache.valid; attempt++) {
        if (attempt > 0) delay(RMS_RETRY_DELAY_MS);
        s_liveCache = queryRmsSchedule(liveUrl, time(nullptr), true);
    }
}

bool BbcSchedule::advanceOnRollover() {
    if (!s_liveCache.valid || s_liveCache.endUtc <= 0 || time(nullptr) < s_liveCache.endUtc) return false;
    if (strlen(s_liveCache.nextTitle) > 0) strlcpy(s_liveCache.title, s_liveCache.nextTitle, sizeof(s_liveCache.title));
    else s_liveCache.valid = false;
    *s_liveCache.nextTitle = '\0';
    *s_liveCache.nextTime = '\0';
    s_liveCache.endUtc = 0;
    return true;
}

const BbcProgInfo& BbcSchedule::getCachedLive() { return s_liveCache; }
size_t BbcSchedule::getCatchUpSlots(const BbcCatchUpSlot** outSlots) {
    if (outSlots) *outSlots = s_cuSlots;
    return s_cuCount;
}
void BbcSchedule::clearCache() {
    s_liveCache = {false, 0, 0, "", "", ""};
    s_cuCount = 0;
}
// END OF FILE
