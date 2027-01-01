#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "Audio.h"
#include "RadioConfig.h"
#include "RadioUI.h"
#include "WiFiPortal.h"

class WebTftApi {
public:
    static void bindUi(RadioUI& ui);
    static void registerRoutes(WebServer& server, RadioConfig& cfg);
    static void servicePending(RadioConfig& cfg, RadioUI& ui, Audio& audio, WiFiPortal& portal);
};
// END OF FILE
