#include "web_server.h"

#include <vector>

#include "api_def.h"
#include "cJSON.h"
#include "esp_log.h"

namespace {
const char kTag[] = "WEB_SERVER";
}  // namespace

AsyncJobQueue* WebServer::s_job_queue_ = nullptr;

esp_err_t WebServer::RunPostHandler(httpd_req_t* req) {
  if (!s_job_queue_) {
    ESP_LOGE(kTag, "AsyncJobQueue not initialized for web server handler.");
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                        "Server not properly initialized");
    return ESP_FAIL;
  }

  size_t content_len = req->content_len;
  if (content_len == 0) {
    ESP_LOGW(kTag, "Received POST request with empty body.");
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Request body is empty");
    return ESP_FAIL;
  }

  std::vector<char> buf(content_len + 1);
  int ret = httpd_req_recv(req, buf.data(), content_len);
  if (ret <= 0) {
    if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
      httpd_resp_send_err(req, HTTPD_408_REQ_TIMEOUT, "Request timed out");
    }
    ESP_LOGE(kTag, "Failed to recv HTTP request: %d", ret);
    return ESP_FAIL;
  }
  buf[content_len] = '\0';

  std::string script_content(buf.data());
  ESP_LOGI(kTag, "Received Lua script via HTTP POST (len: %zu)", content_len);

  s_job_queue_->Push(script_content);

  httpd_resp_set_status(req, "202 Accepted");
  httpd_resp_send(req, nullptr, 0);
  return ESP_OK;
}

esp_err_t WebServer::GetCapabilitiesHandler(httpd_req_t* req) {
  cJSON* root = cJSON_CreateArray();

  const auto& modules = api_def::Registry::GetInstance().GetModules();
  for (const auto& module : modules) {
    cJSON* module_json = cJSON_CreateObject();
    cJSON_AddStringToObject(module_json, "name", module.name.c_str());

    cJSON* functions_json = cJSON_CreateArray();
    for (const auto& func : module.functions) {
      cJSON* func_json = cJSON_CreateObject();
      cJSON_AddStringToObject(func_json, "name", func.name.c_str());
      cJSON_AddStringToObject(func_json, "description",
                              func.description.c_str());

      cJSON* params_json = cJSON_CreateArray();
      for (const auto& param : func.parameters) {
        cJSON* param_json = cJSON_CreateObject();
        cJSON_AddStringToObject(param_json, "name", param.name.c_str());
        cJSON_AddStringToObject(param_json, "type", param.type.c_str());
        cJSON_AddStringToObject(param_json, "description",
                                param.description.c_str());
        cJSON_AddItemToArray(params_json, param_json);
      }
      cJSON_AddItemToObject(func_json, "parameters", params_json);
      cJSON_AddStringToObject(func_json, "returns", func.returns.c_str());
      cJSON_AddItemToArray(functions_json, func_json);
    }
    cJSON_AddItemToObject(module_json, "functions", functions_json);
    cJSON_AddItemToArray(root, module_json);
  }

  const char* json_str = cJSON_Print(root);
  httpd_resp_set_type(req, "application/json");
  httpd_resp_send(req, json_str, strlen(json_str));

  free((void*)json_str);
  cJSON_Delete(root);

  return ESP_OK;
}

WebServer::WebServer(AsyncJobQueue* queue) : job_queue_(queue) {
  s_job_queue_ = job_queue_;
}

WebServer::~WebServer() {
  Stop();
  s_job_queue_ = nullptr;
}

esp_err_t WebServer::Start() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;

  httpd_uri_t run_uri = {
      .uri = "/api/v1/run", .method = HTTP_POST, .handler = RunPostHandler};

  httpd_uri_t capabilities_uri = {.uri = "/api/v1/capabilities",
                                  .method = HTTP_GET,
                                  .handler = GetCapabilitiesHandler};

  ESP_LOGI(kTag, "Starting web server on port: '%d'", config.server_port);
  if (httpd_start(&server_handle_, &config) == ESP_OK) {
    ESP_LOGI(kTag, "Registering URI handlers");
    httpd_register_uri_handler(server_handle_, &run_uri);
    httpd_register_uri_handler(server_handle_, &capabilities_uri);
    return ESP_OK;
  }

  ESP_LOGE(kTag, "Failed to start http server!");
  return ESP_FAIL;
}

esp_err_t WebServer::Stop() {
  if (server_handle_) {
    ESP_LOGI(kTag, "Stopping web server");
    esp_err_t err = httpd_stop(server_handle_);
    server_handle_ = nullptr;
    return err;
  }
  return ESP_OK;
}
