#ifndef DISPLAY_LAYOUT_H
#define DISPLAY_LAYOUT_H

#ifndef TFT_ROTATION
  #define TFT_ROTATION 3
#endif

#ifdef ST7796_DRIVER
  #include "DisplayLayout480.h"
#else
  #include "DisplayLayout320.h"
#endif

#endif
// END OF FILE
