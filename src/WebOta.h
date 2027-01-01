#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "Audio.h"
#include "RadioUI.h"

class WebOta {
public:
    static void bind(Audio& audioRef, RadioUI& uiRef);
    static void registerRoutes(WebServer& server);
};
// END OF FILE
