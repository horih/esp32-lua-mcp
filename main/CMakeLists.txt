idf_component_register(SRCS "src/main.cc" "src/lua_bindings.cc" "src/lua_executor.cc" "src/web_server.cc" "src/api_registry.cc"
                    INCLUDE_DIRS "include"
                    REQUIRES "lua" "esp_http_server" "esp_netif" "esp_event" "nvs_flash" "esp_wifi" "esp_driver_gpio" "esp_timer" "driver" "hal" "led_strip" "json" "mdns")

idf_component_set_property(${COMPONENT_NAME} CXX_STANDARD 20)