#include <cstring>

#include "api_def.h"
#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip_encoder.h"
extern "C" {
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"
}

namespace {

int GpioMode(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  const char* mode_str = luaL_checkstring(L, 2);

  gpio_config_t io_conf = {};
  io_conf.pin_bit_mask = (1ULL << pin);

  if (strcmp(mode_str, "in") == 0) {
    io_conf.mode = GPIO_MODE_INPUT;
  } else if (strcmp(mode_str, "out") == 0) {
    io_conf.mode = GPIO_MODE_OUTPUT;
  } else {
    return luaL_error(L, "Invalid GPIO mode. Use 'in' or 'out'.");
  }

  io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
  io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
  io_conf.intr_type = GPIO_INTR_DISABLE;

  gpio_config(&io_conf);
  return 0;
}

int GpioWrite(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  int level = luaL_checkinteger(L, 2);
  gpio_set_level(static_cast<gpio_num_t>(pin), level);
  return 0;
}

int GpioRead(lua_State* L) {
  int pin = luaL_checkinteger(L, 1);
  int level = gpio_get_level(static_cast<gpio_num_t>(pin));
  lua_pushinteger(L, level);
  return 1;
}

int SysDelayMs(lua_State* L) {
  int ms = luaL_checkinteger(L, 1);
  vTaskDelay(pdMS_TO_TICKS(ms));
  return 0;
}

const char kLogTag[] = "LUA_LOG";
int LogInfo(lua_State* L) {
  const char* msg = luaL_checkstring(L, 1);
  ESP_LOGI(kLogTag, "%s", msg);
  return 0;
}

const char kRgbLedTag[] = "RGB_LED";
constexpr gpio_num_t kRgbLedPin = GPIO_NUM_48;
constexpr uint32_t kRmtResolutionHz = 10000000;

rmt_channel_handle_t led_chan = nullptr;
rmt_encoder_handle_t led_encoder = nullptr;
rmt_transmit_config_t tx_config = {};

int SetColor(lua_State* L) {
  uint32_t red = luaL_checkinteger(L, 1);
  uint32_t green = luaL_checkinteger(L, 2);
  uint32_t blue = luaL_checkinteger(L, 3);

  if (!led_chan || !led_encoder) {
    return luaL_error(L, "RGB LED driver not initialized.");
  }

  const uint8_t pixel_data[] = {
      static_cast<uint8_t>(green),
      static_cast<uint8_t>(blue),
      static_cast<uint8_t>(red),
  };

  ESP_ERROR_CHECK(rmt_transmit(led_chan, led_encoder, pixel_data,
                               sizeof(pixel_data), &tx_config));
  return 0;
}

void InitializeRgbLed() {
  ESP_LOGI(kRgbLedTag, "Initializing RMT for WS2812B");

  rmt_tx_channel_config_t tx_chan_config = {
      .gpio_num = kRgbLedPin,
      .clk_src = RMT_CLK_SRC_DEFAULT,
      .resolution_hz = kRmtResolutionHz,
      .mem_block_symbols = 64,
      .trans_queue_depth = 4,
  };
  ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_config, &led_chan));

  led_strip_encoder_config_t encoder_config = {
      .resolution = kRmtResolutionHz,
  };
  ESP_ERROR_CHECK(rmt_new_led_strip_encoder(&encoder_config, &led_encoder));

  ESP_ERROR_CHECK(rmt_enable(led_chan));
}
}  // namespace

void RegisterApiModules() {
  api_def::Registry& registry = api_def::Registry::GetInstance();

  registry.AddModule({
      .name = "gpio",
      .functions =
          {
              {.name = "mode",
               .description = "Set GPIO mode.",
               .parameters = {{"pin", "int", "GPIO pin number."},
                              {"mode", "string", "'in' or 'out'"}},
               .returns = "nil",
               .function = GpioMode},
              {.name = "write",
               .description = "Set GPIO output level.",
               .parameters = {{"pin", "int", "GPIO pin number."},
                              {"level", "int", "0 or 1"}},
               .returns = "nil",
               .function = GpioWrite},
              {.name = "read",
               .description = "Read GPIO level.",
               .parameters = {{"pin", "int", "GPIO pin number."}},
               .returns = "int",
               .function = GpioRead},
          },
  });

  registry.AddModule({
      .name = "sys",
      .functions =
          {
              {.name = "delay_ms",
               .description = "Blocking delay in milliseconds.",
               .parameters = {{"ms", "int", "Milliseconds to delay."}},
               .returns = "nil",
               .function = SysDelayMs},
          },
  });

  registry.AddModule({
      .name = "log",
      .functions =
          {
              {.name = "info",
               .description = "Print log message to device serial output.",
               .parameters = {{"msg", "string", "Message to log."}},
               .returns = "nil",
               .function = LogInfo},
          },
  });

  InitializeRgbLed();
  registry.AddModule({
      .name = "rgb_led",
      .functions =
          {
              {.name = "set_color",
               .description = "Set the color of the RGB LED.",
               .parameters = {{"r", "int", "Red component (0-255)."},
                              {"g", "int", "Green component (0-255)."},
                              {"b", "int", "Blue component (0-255)."}},
               .returns = "nil",
               .function = SetColor},
          },
  });
}
