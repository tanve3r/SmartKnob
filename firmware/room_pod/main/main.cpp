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

#include "nvs_flash.h"
#include "pod_service.h"
#include "settings_store.h"

extern "C" void app_main(void) {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);
  settingsInit("pod");
  podServiceRun();  // never returns
}
