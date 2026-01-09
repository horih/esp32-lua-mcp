#ifndef MAIN_INCLUDE_WEB_SERVER_H_
#define MAIN_INCLUDE_WEB_SERVER_H_

#include "async_job_queue.h"
#include "esp_http_server.h"

class WebServer {
 public:
  explicit WebServer(AsyncJobQueue* queue);
  ~WebServer();

  WebServer(const WebServer&) = delete;
  WebServer& operator=(const WebServer&) = delete;

  esp_err_t Start();
  esp_err_t Stop();

 private:
  static esp_err_t RunPostHandler(httpd_req_t* req);
  static esp_err_t GetCapabilitiesHandler(httpd_req_t* req);

  httpd_handle_t server_handle_ = nullptr;
  AsyncJobQueue* job_queue_;
  static AsyncJobQueue* s_job_queue_;
};

#endif
