/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (ATB) Atomberg Client
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Atomberg Client source file
 */

#include "atomberg_client.h"

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

static int socketFd = -1;
static in_addr_t seen = 0;

void atombergClientInit() {
  socketFd = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
  if (socketFd < 0) return;
  sockaddr_in local = {};
  local.sin_family = AF_INET;
  local.sin_port = htons(5625);
  local.sin_addr.s_addr = htonl(INADDR_ANY);
  bind(socketFd, reinterpret_cast<sockaddr *>(&local), sizeof(local));
  fcntl(socketFd, F_SETFL, O_NONBLOCK);
}

void atombergClientTick() {
  if (socketFd < 0) return;
  char data[64];
  sockaddr_in from = {};
  socklen_t length = sizeof(from);
  while (recvfrom(socketFd, data, sizeof(data), 0, reinterpret_cast<sockaddr *>(&from), &length) > 0) {
    seen = from.sin_addr.s_addr;
  }
}

static bool command(in_addr_t ip, const char *json) {
  sockaddr_in to = {};
  to.sin_family = AF_INET;
  to.sin_port = htons(5600);
  to.sin_addr.s_addr = ip;
  return sendto(socketFd, json, strlen(json), 0, reinterpret_cast<sockaddr *>(&to), sizeof(to)) >= 0;
}

bool atombergClientSend(const char *ip, int level) {
  in_addr_t target = seen;
  in_addr parsed = {};
  if (ip[0] && inet_aton(ip, &parsed)) target = parsed.s_addr;
  if (socketFd < 0 || !target) return false;
  if (level <= 0) return command(target, "{\"power\":false}");
  if (!command(target, "{\"power\":true}")) return false;
  vTaskDelay(pdMS_TO_TICKS(150));
  char json[24];
  snprintf(json, sizeof(json), "{\"speed\":%d}", level > 6 ? 6 : level);
  return command(target, json);
}
