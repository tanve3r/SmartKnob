/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (IRD) IR Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    IR Driver source file
 */

#include "ir_driver.h"

#include <string.h>

#include "board_config.h"
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

static rmt_channel_handle_t rx, tx;
static rmt_encoder_handle_t copyEncoder;
static QueueHandle_t received;

static bool IRAM_ATTR onReceived(rmt_channel_handle_t, const rmt_rx_done_event_data_t *event, void *) {
  BaseType_t woken = pdFALSE;
  const size_t count = event->num_symbols;
  xQueueSendFromISR(received, &count, &woken);
  return woken == pdTRUE;
}

void irDriverInit() {
  received = xQueueCreate(1, sizeof(size_t));

  rmt_rx_channel_config_t rxConfig = {};
  rxConfig.gpio_num = board::IrRx;
  rxConfig.clk_src = RMT_CLK_SRC_DEFAULT;
  rxConfig.resolution_hz = 1000000;  // 1 us per tick
  rxConfig.mem_block_symbols = 64;
  ESP_ERROR_CHECK(rmt_new_rx_channel(&rxConfig, &rx));
  rmt_rx_event_callbacks_t callbacks = {};
  callbacks.on_recv_done = onReceived;
  ESP_ERROR_CHECK(rmt_rx_register_event_callbacks(rx, &callbacks, nullptr));
  ESP_ERROR_CHECK(rmt_enable(rx));

  rmt_tx_channel_config_t txConfig = {};
  txConfig.gpio_num = board::IrTx;
  txConfig.clk_src = RMT_CLK_SRC_DEFAULT;
  txConfig.resolution_hz = 1000000;
  txConfig.mem_block_symbols = 64;
  txConfig.trans_queue_depth = 2;
  ESP_ERROR_CHECK(rmt_new_tx_channel(&txConfig, &tx));
  rmt_carrier_config_t carrier = {};
  carrier.frequency_hz = 38000;
  carrier.duty_cycle = 0.33f;
  ESP_ERROR_CHECK(rmt_apply_carrier(tx, &carrier));
  rmt_copy_encoder_config_t encoder = {};
  ESP_ERROR_CHECK(rmt_new_copy_encoder(&encoder, &copyEncoder));
  ESP_ERROR_CHECK(rmt_enable(tx));
}

bool irDriverLearn(IrCode &code, uint32_t timeoutMs) {
  static rmt_symbol_word_t buffer[IrMaxSymbols];
  rmt_receive_config_t config = {};
  config.signal_range_min_ns = 1250;
  config.signal_range_max_ns = 12000000;  // 12 ms of silence ends a frame
  xQueueReset(received);
  const TickType_t start = xTaskGetTickCount();
  const TickType_t limit = pdMS_TO_TICKS(timeoutMs);
  while (xTaskGetTickCount() - start < limit) {
    if (rmt_receive(rx, buffer, sizeof(buffer), &config) != ESP_OK) return false;
    size_t count = 0;
    if (!xQueueReceive(received, &count, limit - (xTaskGetTickCount() - start))) break;
    if (count < 12 || count >= IrMaxSymbols) continue;  // noise, repeat code or truncated
    code.count = count;
    for (size_t i = 0; i < count; i++) {
      code.symbols[i] = buffer[i];
      code.symbols[i].level0 = !buffer[i].level0;  // the receiver output is inverted
      code.symbols[i].level1 = !buffer[i].level1;
    }
    rmt_symbol_word_t &last = code.symbols[count - 1];
    if (last.duration1 == 0) {
      last.duration1 = 1000;
      last.level1 = 0;
    }
    return true;
  }
  // Cancel the pending receive so the next call can start a new one.
  rmt_disable(rx);
  rmt_enable(rx);
  return false;
}

void irDriverSend(const IrCode &code) {
  if (!code.count || code.count > IrMaxSymbols) return;
  rmt_transmit_config_t config = {};
  // Sent once: repeating a power-toggle frame would switch the fan straight back.
  if (rmt_transmit(tx, copyEncoder, code.symbols, code.count * sizeof(rmt_symbol_word_t), &config) == ESP_OK) {
    rmt_tx_wait_all_done(tx, 500);
  }
}
