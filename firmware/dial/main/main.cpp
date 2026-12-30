/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (MAIN) Main Application
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  MAIN
 *
 *  \brief    Main Application source file
 */

#include "board_config.h"
#include "buzzer_driver.h"
#include "clock_service.h"
#include "command_service.h"
#include "driver/gpio.h"
#include "fan_controller_service.h"
#include "fan_output.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "ota_service.h"
#include "relay_driver.h"
#include "room_pod.h"
#include "rtc_driver.h"
#include "screen.h"
#include "settings_store.h"
#include "ui_service.h"
#include "user_input.h"
#include "wifi_service.h"

extern "C" void app_main(void) {
  relayDriverInit();  // relays off before anything else
  gpio_set_direction(board::PowerHold, GPIO_MODE_OUTPUT);
  gpio_set_level(board::PowerHold, 1);  // stay on when running from a battery

  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);
  settingsInit("knob");
  screenInit();
  relayDriverInit();  // M5GFX's board detection probes pins, so set the relays again
  userInputInit();
  buzzerDriverInit();
  rtcDriverInit();
  clockInit({rtcDriverGet, rtcDriverSet});
  wifiServiceInit(commandServiceDeviceName(), 60);  // rare retries: scanning disturbs the pod link
  roomPodInit();  // needs Wi-Fi running
  controllerInit();
  commandServiceInit();
  uiServiceInit();

  while (true) {
    const Input input = userInputPoll();
    roomPodTick();
    controllerTick();
    commandServiceTick();
    fanOutputTick();
    uiServiceTick(input);
    wifiServiceTick();
    otaServiceTick();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}
