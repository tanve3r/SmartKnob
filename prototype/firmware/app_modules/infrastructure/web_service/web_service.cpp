/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (WEB) Web Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Web Service source file
 */

#include "web_service.h"

#include <stdio.h>
#include <string.h>

#include "esp_http_server.h"
#include "esp_random.h"
#include "ota_service.h"

static char token[33];

const char *webServiceOtaToken() { return token; }

static void cors(httpd_req_t *request) {
  // The app runs on this laptop (http://localhost); the secret token is what protects uploads.
  httpd_resp_set_hdr(request, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(request, "Access-Control-Allow-Headers", "X-OTA-Token, Content-Type");
  httpd_resp_set_hdr(request, "Access-Control-Allow-Private-Network", "true");
}

static esp_err_t preflight(httpd_req_t *request) {
  cors(request);
  httpd_resp_set_status(request, "204 No Content");
  return httpd_resp_send(request, nullptr, 0);
}

static esp_err_t reply(httpd_req_t *request, const char *status, const char *text) {
  cors(request);
  httpd_resp_set_status(request, status);
  return httpd_resp_sendstr(request, text);
}

static esp_err_t upload(httpd_req_t *request) {
  char sent[40] = {};
  if (httpd_req_get_hdr_value_str(request, "X-OTA-Token", sent, sizeof(sent)) != ESP_OK || strcmp(sent, token)) {
    return reply(request, "403 Forbidden", "wrong or missing token");
  }
  if (const char *problem = otaServiceBegin(request->content_len)) return reply(request, "409 Conflict", problem);

  static char buffer[4096];
  size_t remaining = request->content_len;
  while (remaining > 0) {
    const int n = httpd_req_recv(request, buffer, remaining < sizeof(buffer) ? remaining : sizeof(buffer));
    if (n == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (n <= 0) {
      otaServiceAbort();
      return ESP_FAIL;
    }
    if (const char *problem = otaServiceWrite(reinterpret_cast<uint8_t *>(buffer), n)) {
      return reply(request, "400 Bad Request", problem);
    }
    remaining -= n;
  }
  if (const char *problem = otaServiceEnd()) return reply(request, "400 Bad Request", problem);
  otaServiceRestartSoon();
  return reply(request, "200 OK", "ok");
}

void webServiceStart() {
  uint8_t random[16];
  esp_fill_random(random, sizeof(random));  // new on every start; Wi-Fi must already be running
  for (int i = 0; i < 16; i++) snprintf(token + i * 2, 3, "%02x", random[i]);

  httpd_handle_t server = nullptr;
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.recv_wait_timeout = 20;
  config.stack_size = 8192;  // the upload handler verifies the new image
  ESP_ERROR_CHECK(httpd_start(&server, &config));
  httpd_uri_t route = {};
  route.uri = "/ota";
  route.method = HTTP_POST;
  route.handler = upload;
  httpd_register_uri_handler(server, &route);
  route.method = HTTP_OPTIONS;
  route.handler = preflight;
  httpd_register_uri_handler(server, &route);
}
