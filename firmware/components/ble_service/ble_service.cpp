/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (BLE) BLE Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    BLE Service source file
 */

#include "ble_service.h"

#include <string.h>

#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

extern "C" void ble_store_config_init(void);

static char Name[24];
// 5b4bXXXX-7a1e-4c3b-9e8a-1f2d3c4b5a69, least significant byte first
#define SK_UUID(id) \
  BLE_UUID128_INIT(0x69, 0x5a, 0x4b, 0x3c, 0x2d, 0x1f, 0x8a, 0x9e, 0x3b, 0x4c, 0x1e, 0x7a, id, 0x00, 0x4b, 0x5b)
static const ble_uuid128_t ServiceUuid = SK_UUID(0x00);
static const ble_uuid128_t StatusUuid = SK_UUID(0x01);
static const ble_uuid128_t CommandUuid = SK_UUID(0x02);
static const ble_uuid128_t EventUuid = SK_UUID(0x03);
static const ble_uuid128_t OtaUuid = SK_UUID(0x04);

static BleHandlers handlers;
static uint8_t addressType;
static volatile uint16_t connection = BLE_HS_CONN_HANDLE_NONE;
static uint16_t statusHandle, eventHandle;
static volatile uint32_t passkey = 0;
static volatile int64_t passkeyUntil = 0;

static void advertise();

static int access(uint16_t, uint16_t, struct ble_gatt_access_ctxt *context, void *arg) {
  if (context->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return 0;
  static uint8_t buffer[517];
  uint16_t length = 0;
  if (ble_hs_mbuf_to_flat(context->om, buffer, sizeof(buffer) - 1, &length) != 0) {
    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  }
  if (arg) {
    buffer[length] = 0;
    handlers.command(reinterpret_cast<const char *>(buffer), length);
  } else if (!handlers.otaData(buffer, length)) {
    return BLE_ATT_ERR_UNLIKELY;
  }
  return 0;
}

static int onGap(struct ble_gap_event *event, void *) {
  switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
      if (event->connect.status == 0) connection = event->connect.conn_handle;
      else advertise();
      break;
    case BLE_GAP_EVENT_DISCONNECT:
      connection = BLE_HS_CONN_HANDLE_NONE;
      passkeyUntil = 0;
      handlers.disconnected();
      advertise();
      break;
    case BLE_GAP_EVENT_PASSKEY_ACTION:
      if (event->passkey.params.action == BLE_SM_IOACT_DISP) {
        struct ble_sm_io io = {};
        io.action = BLE_SM_IOACT_DISP;
        io.passkey = esp_random() % 1000000;
        passkey = io.passkey;
        passkeyUntil = esp_timer_get_time() + 30000000;
        ble_sm_inject_io(event->passkey.conn_handle, &io);
      }
      break;
    case BLE_GAP_EVENT_ENC_CHANGE:
      passkeyUntil = 0;
      break;
    case BLE_GAP_EVENT_REPEAT_PAIRING: {
      // The laptop forgot an old bond: drop ours and pair again with a new passkey.
      struct ble_gap_conn_desc description;
      if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &description) == 0) {
        ble_store_util_delete_peer(&description.peer_id_addr);
      }
      return BLE_GAP_REPEAT_PAIRING_RETRY;
    }
  }
  return 0;
}

static void advertise() {
  ble_hs_adv_fields fields = {};
  fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
  fields.uuids128 = const_cast<ble_uuid128_t *>(&ServiceUuid);
  fields.num_uuids128 = 1;
  fields.uuids128_is_complete = 1;
  ble_gap_adv_set_fields(&fields);
  ble_hs_adv_fields response = {};
  response.name = reinterpret_cast<const uint8_t *>(Name);
  response.name_len = strlen(Name);
  response.name_is_complete = 1;
  ble_gap_adv_rsp_set_fields(&response);
  ble_gap_adv_params params = {};
  params.conn_mode = BLE_GAP_CONN_MODE_UND;
  params.disc_mode = BLE_GAP_DISC_MODE_GEN;
  ble_gap_adv_start(addressType, nullptr, BLE_HS_FOREVER, &params, onGap, nullptr);
}

static void onSync() {
  ble_hs_id_infer_auto(0, &addressType);
  advertise();
}

static void hostTask(void *) {
  nimble_port_run();
  nimble_port_freertos_deinit();
}

void bleServiceStart(const BleHandlers &callbacks, const char *name) {
  handlers = callbacks;
  strlcpy(Name, name, sizeof(Name));
  ESP_ERROR_CHECK(nimble_port_init());
  ble_hs_cfg.sync_cb = onSync;
  ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
  ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_DISP_ONLY;
  ble_hs_cfg.sm_bonding = 1;
  ble_hs_cfg.sm_mitm = 1;
  ble_hs_cfg.sm_sc = 1;
  ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  ble_svc_gap_init();
  ble_svc_gatt_init();

  static struct ble_gatt_chr_def characteristics[5] = {};
  characteristics[0].uuid = &StatusUuid.u;
  characteristics[0].access_cb = access;
  characteristics[0].flags = BLE_GATT_CHR_F_NOTIFY;
  characteristics[0].val_handle = &statusHandle;
  characteristics[1].uuid = &CommandUuid.u;
  characteristics[1].access_cb = access;
  characteristics[1].arg = reinterpret_cast<void *>(1);
  characteristics[1].flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_WRITE_AUTHEN;
  characteristics[2].uuid = &EventUuid.u;
  characteristics[2].access_cb = access;
  characteristics[2].flags = BLE_GATT_CHR_F_NOTIFY;
  characteristics[2].val_handle = &eventHandle;
  characteristics[3].uuid = &OtaUuid.u;
  characteristics[3].access_cb = access;
  characteristics[3].flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_WRITE_AUTHEN;

  static struct ble_gatt_svc_def services[2] = {};
  services[0].type = BLE_GATT_SVC_TYPE_PRIMARY;
  services[0].uuid = &ServiceUuid.u;
  services[0].characteristics = characteristics;
  ESP_ERROR_CHECK(ble_gatts_count_cfg(services));
  ESP_ERROR_CHECK(ble_gatts_add_svcs(services));
  ble_svc_gap_device_name_set(Name);
  ble_att_set_preferred_mtu(517);
  ble_store_config_init();
  nimble_port_freertos_init(hostTask);
}

bool bleServiceConnected() { return connection != BLE_HS_CONN_HANDLE_NONE; }

bool bleServicePasskey(uint32_t &code) {
  if (esp_timer_get_time() > passkeyUntil) return false;
  code = passkey;
  return true;
}

// Messages longer than one packet are split; the first byte is 1 on the last piece.
static void notify(uint16_t attribute, const char *json) {
  const uint16_t conn = connection;
  if (conn == BLE_HS_CONN_HANDLE_NONE) return;
  const size_t total = strlen(json);
  const uint16_t mtu = ble_att_mtu(conn);
  const size_t room = (mtu > 24 ? mtu : 23) - 4;
  uint8_t piece[514];
  for (size_t sent = 0; sent < total;) {
    const size_t n = total - sent < room ? total - sent : room;
    piece[0] = sent + n >= total;
    memcpy(piece + 1, json + sent, n);
    int result = BLE_HS_ENOMEM;
    for (int attempt = 0; attempt < 20 && result == BLE_HS_ENOMEM; attempt++) {
      struct os_mbuf *om = ble_hs_mbuf_from_flat(piece, n + 1);
      result = om ? ble_gatts_notify_custom(conn, attribute, om) : BLE_HS_ENOMEM;
      if (result == BLE_HS_ENOMEM) vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (result != 0) return;
    sent += n;
  }
}

void bleServiceStatus(const char *json) { notify(statusHandle, json); }
void bleServiceEvent(const char *json) { notify(eventHandle, json); }
