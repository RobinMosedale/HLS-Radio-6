#pragma once
#include <Arduino.h>
#include "Audio.h"
#include "RadioUI.h"

#define VU_CH_LEFT              0
#define VU_CH_RIGHT             1
#define META_BUF_LEN            48
#define STREAM_CONNECT_GRACE_MS 18000
#define STREAM_TIMEOUT_MS       15000
#define RECONNECT_BACKOFF_MS    6000
#define IGNORE_CLOSE_MS         4000

class StreamGuard {
public:
  // WHAT: Binds Audio and RadioUI references for asynchronous audio events and watchdog.
  // WHEN: Called once in setup() before Audio::audio_info_callback is assigned.
  // HOW:  Stores pointers to global audio and ui instances.
  // WITH: audioRef (Audio instance), uiRef (RadioUI instance).
  static void bind(Audio& audioRef, RadioUI& uiRef);

  // WHAT: Resets stream health timers and HLS classification at the start of each tune.
  // WHEN: Called inside executePendingTune() in main.cpp right before connecting.
  // HOW:  Sets isHls flag, clears drop flags, and arms IGNORE_CLOSE_MS grace window.
  // WITH: isHls (true if target URL contains ".m3u8").
  static void onTuneStart(bool isHls);

  // WHAT: Updates activity timestamp right after audio.connecttohost() / connecttoFS().
  // WHEN: Called at the end of executePendingTune() in main.cpp.
  // HOW:  Records current millis() in s_lastActivityMs.
  // WITH: No parameters.
  static void markConnected();

  // WHAT: Handles asynchronous ESP32-audioI2S callbacks without blocking on SPI writes.
  // WHEN: Assigned to Audio::audio_info_callback in setup().
  // HOW:  Caches stereo VU levels in volatile bytes and updates metadata/EOF drop flags.
  // WITH: m (Audio::msg_t event structure).
  static void onAudioInfo(Audio::msg_t m);

  // WHAT: Checks stream health on HEALTH_CHECK_MS intervals and triggers reconnects.
  // WHEN: Called inside loop() during the HEALTH_CHECK_MS (503 ms) minor frame.
  // HOW:  Applies HLS segment timeout vs. standard EOF-only watchdog and calls playActiveFavourite().
  // WITH: tunePending (true if a tune is already queued).
  static void checkHealth(bool tunePending);

  // WHAT: Returns latest cached left/right VU levels (0..255) for UI rendering.
  // WHEN: Called inside loop() during the VU_UPDATE_MS (41 ms) minor frame.
  // HOW:  Reads volatile stereo VU bytes cached by onAudioInfo().
  // WITH: outL, outR (output references for left and right VU values).
  static void getVuLevels(uint8_t& outL, uint8_t& outR);
};
