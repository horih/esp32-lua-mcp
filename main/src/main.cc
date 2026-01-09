#include <esp_log.h>
#include <esp_wifi.h>
#include <nvs.h>
#include <nvs_flash.h>

#include "async_job_queue.h"
#include "lua_executor.h"
#include "mdns.h"
#include "web_server.h"

namespace {
const char kWifiSsid[] = "your ssid";
const char kWifiPass[] = "your password";
const int kMaximumRetry = 5;

const int kWifiConnectedBit = BIT0;
const int kWifiFailBit = BIT1;

const char kTag[] = "MAIN_APP";

EventGroupHandle_t g_wifi_event_group;
int g_retry_num = 0;
bool g_running = true;

AsyncJobQueue g_job_queue;
std::unique_ptr<lua_executor::LuaExecutor> g_lua_executor;
std::unique_ptr<WebServer> g_web_server;
std::unique_ptr<std::thread> g_lua_worker_thread;
}  // namespace

void EventHandler(void* arg, esp_event_base_t event_base, int32_t event_id,
                  void* event_data) {
  if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
    esp_wifi_connect();
  } else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED) {
    if (g_retry_num < kMaximumRetry) {
      esp_wifi_connect();
      g_retry_num++;
      ESP_LOGI(kTag, "retry to connect to the AP");
    } else {
      xEventGroupSetBits(g_wifi_event_group, kWifiFailBit);
    }
    ESP_LOGI(kTag, "connect to the AP fail");
  } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    ip_event_got_ip_t* event = reinterpret_cast<ip_event_got_ip_t*>(event_data);
    ESP_LOGI(kTag, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
    g_retry_num = 0;
    xEventGroupSetBits(g_wifi_event_group, kWifiConnectedBit);
  }
}

void WifiInitSta() {
  g_wifi_event_group = xEventGroupCreate();

  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_sta();

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));

  esp_event_handler_instance_t instance_any_id;
  esp_event_handler_instance_t instance_got_ip;
  ESP_ERROR_CHECK(esp_event_handler_instance_register(
      WIFI_EVENT, ESP_EVENT_ANY_ID, &EventHandler, nullptr, &instance_any_id));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(
      IP_EVENT, IP_EVENT_STA_GOT_IP, &EventHandler, nullptr, &instance_got_ip));

  wifi_config_t wifi_config = {};
  strncpy(reinterpret_cast<char*>(wifi_config.sta.ssid), kWifiSsid,
          sizeof(wifi_config.sta.ssid));
  strncpy(reinterpret_cast<char*>(wifi_config.sta.password), kWifiPass,
          sizeof(wifi_config.sta.password));

  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
  ESP_ERROR_CHECK(esp_wifi_start());

  ESP_LOGI(kTag, "wifi_init_sta finished.");

  EventBits_t bits =
      xEventGroupWaitBits(g_wifi_event_group, kWifiConnectedBit | kWifiFailBit,
                          pdFALSE, pdFALSE, portMAX_DELAY);

  if (bits & kWifiConnectedBit) {
    ESP_LOGI(kTag, "connected to ap SSID:%s", kWifiSsid);
  } else if (bits & kWifiFailBit) {
    ESP_LOGI(kTag, "failed to connect to SSID:%s", kWifiSsid);
  } else {
    ESP_LOGE(kTag, "unexpected event");
  }
}

static void InitializeMdns() {
  ESP_ERROR_CHECK(mdns_init());
  ESP_ERROR_CHECK(mdns_hostname_set("esp32s3"));
  ESP_ERROR_CHECK(mdns_instance_name_set("ESP32-S3 Lua Server"));

  mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0);
  ESP_LOGI(kTag, "mDNS service started: esp32s3.local");
}

void LuaWorkerTask() {
  ESP_LOGI(kTag, "lua worker thread started.");
  while (g_running) {
    std::string script;
    if (g_job_queue.Pop(&script, std::chrono::milliseconds(100))) {
      g_lua_executor->ExecuteScript(script);
    }
  }
  ESP_LOGI(kTag, "lua worker thread stopped.");
}

extern "C" void app_main() {
  ESP_LOGI(kTag, "starting lua script engine...");

  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
      ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  WifiInitSta();
  InitializeMdns();

  g_lua_executor = std::make_unique<lua_executor::LuaExecutor>();
  g_lua_worker_thread = std::make_unique<std::thread>(LuaWorkerTask);
  if (!g_lua_worker_thread->joinable()) {
    ESP_LOGE(kTag, "failed to start lua worker thread.");
  }

  g_web_server = std::make_unique<WebServer>(&g_job_queue);
  ESP_ERROR_CHECK(g_web_server->Start());

  while (true) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
