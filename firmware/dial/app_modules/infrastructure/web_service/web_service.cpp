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
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

extern const char pageStart[] asm("_binary_web_page_html_start");

static constexpr size_t CommandSize = 512, StateSize = 768;

static char token[33];
static char authorisation[64];  // the expected "Basic ..." header
static UpdateSink knobSink, podSink;
static QueueHandle_t commands;
static SemaphoreHandle_t stateLock;
static char state[StateSize] = "{}";

const char *webServiceOtaToken() { return token; }

static void basicHeader(const char *password) {
  static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  char plain[40];
  const int n = snprintf(plain, sizeof(plain), "admin:%s", password);
  size_t out = snprintf(authorisation, sizeof(authorisation), "Basic ");
  for (int i = 0; i < n && out + 5 < sizeof(authorisation); i += 3) {
    const uint32_t block = (static_cast<uint8_t>(plain[i]) << 16) |
                           (i + 1 < n ? static_cast<uint8_t>(plain[i + 1]) << 8 : 0) |
                           (i + 2 < n ? static_cast<uint8_t>(plain[i + 2]) : 0);
    authorisation[out++] = alphabet[block >> 18];
    authorisation[out++] = alphabet[(block >> 12) & 63];
    authorisation[out++] = i + 1 < n ? alphabet[(block >> 6) & 63] : '=';
    authorisation[out++] = i + 2 < n ? alphabet[block & 63] : '=';
  }
  authorisation[out] = 0;
}

static bool authorised(httpd_req_t *request) {
  char sent[96] = {};
  if (httpd_req_get_hdr_value_str(request, "Authorization", sent, sizeof(sent)) == ESP_OK &&
      strcmp(sent, authorisation) == 0) {
    return true;
  }
  httpd_resp_set_status(request, "401 Unauthorized");
  httpd_resp_set_hdr(request, "WWW-Authenticate", "Basic realm=\"SmartKnob\"");
  httpd_resp_sendstr(request, "password needed");
  return false;
}

static esp_err_t page(httpd_req_t *request) {
  if (!authorised(request)) return ESP_OK;
  httpd_resp_set_type(request, "text/html");
  return httpd_resp_sendstr(request, pageStart);
}

static esp_err_t apiGet(httpd_req_t *request) {
  if (!authorised(request)) return ESP_OK;
  static char copy[StateSize];
  xSemaphoreTake(stateLock, portMAX_DELAY);
  strcpy(copy, state);
  xSemaphoreGive(stateLock);
  httpd_resp_set_type(request, "application/json");
  return httpd_resp_sendstr(request, copy);
}

static esp_err_t apiPost(httpd_req_t *request) {
  if (!authorised(request)) return ESP_OK;
  // The custom header cannot be sent cross-site without a CORS preflight, which /api never grants.
  if (!httpd_req_get_hdr_value_len(request, "X-SmartKnob")) {
    return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "missing header");
  }
  static char body[CommandSize];
  if (request->content_len >= sizeof(body)) return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "too long");
  size_t got = 0;
  while (got < request->content_len) {
    const int n = httpd_req_recv(request, body + got, request->content_len - got);
    if (n == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  body[got] = 0;
  xQueueSend(commands, body, 0);
  httpd_resp_set_status(request, "204 No Content");
  return httpd_resp_send(request, nullptr, 0);
}

static void cors(httpd_req_t *request) {
  // The app runs on the laptop (http://localhost); the secret token is what protects uploads.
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
  char query[32] = {}, target[8] = {};
  httpd_req_get_url_query_str(request, query, sizeof(query));
  httpd_query_key_value(query, "target", target, sizeof(target));
  const UpdateSink &sink = strcmp(target, "pod") == 0 ? podSink : knobSink;
  if (const char *problem = sink.begin(request->content_len)) return reply(request, "409 Conflict", problem);

  static char buffer[4096];
  size_t remaining = request->content_len;
  int timeouts = 0;
  while (remaining > 0) {
    const int n = httpd_req_recv(request, buffer, remaining < sizeof(buffer) ? remaining : sizeof(buffer));
    if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 3) continue;
    if (n <= 0) {
      sink.abort();
      return ESP_FAIL;
    }
    timeouts = 0;
    if (const char *problem = sink.write(reinterpret_cast<uint8_t *>(buffer), n)) {
      return reply(request, "400 Bad Request", problem);
    }
    remaining -= n;
  }
  if (const char *problem = sink.end()) return reply(request, "400 Bad Request", problem);
  return reply(request, "200 OK", "ok");
}

void webServiceStart(const char *password, const UpdateSink &knob, const UpdateSink &pod) {
  knobSink = knob;
  podSink = pod;
  basicHeader(password);
  uint8_t random[16];
  esp_fill_random(random, sizeof(random));  // Wi-Fi is running, so this is truly random
  for (int i = 0; i < 16; i++) snprintf(token + i * 2, 3, "%02x", random[i]);
  commands = xQueueCreate(4, CommandSize);
  stateLock = xSemaphoreCreateMutex();

  httpd_handle_t server = nullptr;
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.recv_wait_timeout = 20;
  config.stack_size = 8192;  // the upload handler verifies the new image
  config.lru_purge_enable = true;
  ESP_ERROR_CHECK(httpd_start(&server, &config));
  const struct {
    const char *uri;
    httpd_method_t method;
    esp_err_t (*handler)(httpd_req_t *);
  } routes[] = {{"/", HTTP_GET, page},       {"/api", HTTP_GET, apiGet},      {"/api", HTTP_POST, apiPost},
                {"/ota", HTTP_POST, upload}, {"/ota", HTTP_OPTIONS, preflight}};
  for (const auto &entry : routes) {
    httpd_uri_t route = {};
    route.uri = entry.uri;
    route.method = entry.method;
    route.handler = entry.handler;
    httpd_register_uri_handler(server, &route);
  }
}

void webServiceSetState(const char *json) {
  if (!stateLock || strlen(json) >= sizeof(state)) return;
  xSemaphoreTake(stateLock, portMAX_DELAY);
  strcpy(state, json);
  xSemaphoreGive(stateLock);
}

bool webServiceTakeCommand(char *out, size_t size) {
  static char command[CommandSize];
  if (!commands || xQueueReceive(commands, command, 0) != pdTRUE) return false;
  snprintf(out, size, "%s", command);
  return true;
}
