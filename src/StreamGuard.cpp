#include "StreamGuard.h"
#include <WiFi.h>

#define TITLE_BUF_LEN   96
#define FULL_META_LEN   144

extern void playActiveFavourite();

static Audio* s_audio = nullptr;
static RadioUI* s_ui = nullptr;
static volatile bool s_streamDropped = false;
static volatile uint8_t s_vuL = 0;
static volatile uint8_t s_vuR = 0;
static bool s_isHls = true;
static unsigned long s_lastActivityMs = 0;
static unsigned long s_lastReconnectMs = 0;
static unsigned long s_ignoreCloseUntilMs = 0;
static char s_rateStr[META_BUF_LEN] = "";
static char s_titleStr[TITLE_BUF_LEN] = "";

// WHAT: Formats combined bitrate and ICY stream title onto RadioUI without overwriting either.
// WHEN: Called by onAudioInfo() whenever evt_bitrate or evt_streamtitle updates.
// HOW:  Joins s_rateStr and s_titleStr with " | " when both are present.
// WITH: Uses static s_rateStr, s_titleStr, and s_ui.
static void publishCombinedMeta() {
  if (!s_ui) return;
  char combined[FULL_META_LEN];
  if (s_rateStr[0] != '\0' && s_titleStr[0] != '\0') snprintf(combined, sizeof(combined), "%s | %s", s_rateStr, s_titleStr);
  else if (s_titleStr[0] != '\0') strlcpy(combined, s_titleStr, sizeof(combined));
  else if (s_rateStr[0] != '\0') strlcpy(combined, s_rateStr, sizeof(combined));
  else return;
  s_ui->setStreamMetadata(combined);
}

void StreamGuard::bind(Audio& audioRef, RadioUI& uiRef) {
  s_audio = &audioRef;
  s_ui = &uiRef;
}

void StreamGuard::onTuneStart(bool isHls) {
  s_isHls = isHls;
  s_ignoreCloseUntilMs = millis() + IGNORE_CLOSE_MS;
  s_vuL = 0;
  s_vuR = 0;
  s_rateStr[0] = '\0';
  s_titleStr[0] = '\0';
  if (s_ui) s_ui->updateVuMeter(0, 0);
  s_streamDropped = false;
  s_lastActivityMs = millis();
  s_lastReconnectMs = millis();
}

void StreamGuard::markConnected() {
  s_lastActivityMs = millis();
}

void StreamGuard::onAudioInfo(Audio::msg_t m) {
  if (m.e == Audio::evt_vu) {
    if (m.vec1.size() >= 2) {
      s_vuL = m.vec1[VU_CH_LEFT];
      s_vuR = m.vec1[VU_CH_RIGHT];
    }
    return;
  }
  if (s_audio) {
    Serial.printf("[%lu] e=%d buf=%u/%u rssi=%d msg=%s\n",
                  millis(), m.e, s_audio->inBufferFilled(), s_audio->inBufferFree(), WiFi.RSSI(), m.msg);
  }
  s_lastActivityMs = millis();
  if (!s_ui) return;
  if (m.e == Audio::evt_streamtitle && m.msg[0] != '\0') {
    strlcpy(s_titleStr, m.msg, sizeof(s_titleStr));
    publishCombinedMeta();
  } else if (m.e == Audio::evt_bitrate) {
    long bps = atol(m.msg);
    if (bps >= 1000) snprintf(s_rateStr, sizeof(s_rateStr), "%ld kbps", (bps + 500) / 1000);
    else snprintf(s_rateStr, sizeof(s_rateStr), "%s bps", m.msg);
    publishCombinedMeta();
  } else if (m.e == Audio::evt_eof && millis() > s_ignoreCloseUntilMs) s_streamDropped = true;
  else if (m.e == Audio::evt_info && millis() > s_ignoreCloseUntilMs) {
    if (strstr(m.msg, "failed") || strstr(m.msg, "timeout")) s_streamDropped = true;
  }
}

void StreamGuard::checkHealth(bool tunePending) {
  if (!s_audio || WiFi.status() != WL_CONNECTED || tunePending) return;
  unsigned long idleMs = millis() - s_lastActivityMs;
  unsigned long limitMs = (s_isHls && s_audio->isRunning()) ? STREAM_TIMEOUT_MS : STREAM_CONNECT_GRACE_MS;
  bool stalled = s_isHls ? (idleMs > limitMs) : (!s_audio->isRunning() && idleMs > limitMs);
  if ((s_streamDropped || stalled) && (millis() - s_lastReconnectMs > RECONNECT_BACKOFF_MS)) {
    if (s_ui) s_ui->setStreamMetadata("Reconnecting...");
    playActiveFavourite();
  }
}

void StreamGuard::getVuLevels(uint8_t& outL, uint8_t& outR) {
  outL = s_vuL;
  outR = s_vuR;
}
// END OF FILE
