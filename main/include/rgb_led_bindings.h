#ifndef MAIN_INCLUDE_RGB_LED_BINDINGS_H_
#define MAIN_INCLUDE_RGB_LED_BINDINGS_H_

extern "C" {
#include "lua.h"
}

namespace rgb_led_bindings {

void RegisterRgbLed(lua_State* L);

}

#endif
