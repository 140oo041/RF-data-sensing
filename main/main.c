#include "dw3000_hw.h"
#include "dwhw.h"
#include "dwmac.h"
#include "dwphy.h"
#include "dwproto.h"
#include "ranging.h"
#include "log.h"
#include <esp_log.h>
#include "esp_ble_conn_mgr.h"
#include <string.h>
#include "nvs_flash.h"
#include "patterns.h"
#include "driver/gpio.h"

#include "esp_chip_info.h"
#include "esp_system.h"
#define TX


#define LOG_TAG "DWTASK"
#define LOG_INF(...)  ESP_LOGI(LOG_TAG, __VA_ARGS__)

#define PANID 100
#define MAC16 1

static uint8_t ext_adv_pattern[] = {
    0x02, 0x01, 0x06,
    0x03, 0x03, 0x11, 0x18,
    0x03, 0x03, 0x12, 0x18,
    0x03, 0x03, 0x13, 0x18,
    0x03, 0x03, 0x14, 0x18,
    0x03, 0x03, 0x15, 0x18,
    0x15, 0X09, 'E', 'S', 'P', '_', 'P', 'E', 'R', 'I', 'O', 'D', 'I', 'C', '_', 'A', 'D', 'V', '_', 'E', 'X', 'T',
};

// #define TWR_PROCESSING_DELAY 10000

static void test_twr(void);
void bluetooth();

void app_main(void)
{

//   gpio_reset_pin(2);
// gpio_set_direction(2, GPIO_MODE_OUTPUT);

// gpio_reset_pin(21);
// gpio_set_direction(21, GPIO_MODE_OUTPUT);

//     gpio_set_level(2, 1);
//         gpio_set_level(21, 1);
//       vTaskDelay(100000000)
//       ;

// while (1) {
//     gpio_set_level(2, 1);
//     gpio_set_level(21, 1);
//     vTaskDelay(pdMS_TO_TICKS(500));
//     printf("PRINTING");
//     gpio_set_level(2, 0);
//     gpio_set_level(21, 0);
//     vTaskDelay(pdMS_TO_TICKS(500));
// }

    // esp_chip_info_t chip_info;
    // esp_chip_info(&chip_info);

    // printf("Chip model: %s\n", CONFIG_IDF_TARGET);
    // printf("Cores: %d\n", chip_info.cores);
    // printf("Revision: %d\n", chip_info.revision);
    // bluetooth();
    test_twr();
}

void bluetooth() {

  esp_ble_conn_config_t config = {
    .device_name = "DWM",
    .broadcast_data = {10},
    .extended_adv_data = (const char *)ext_adv_pattern,
    .extended_adv_len = sizeof(ext_adv_pattern),
    .periodic_adv_data = (const char *)ext_adv_pattern_1,
    .periodic_adv_len = sizeof(ext_adv_pattern_1),
    
  };


  esp_err_t ret;

    // Initialize NVS
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);



  // char buf[20] = "Bluetooth enabled";

  ESP_ERROR_CHECK(esp_ble_conn_init(&config));
  if(esp_ble_conn_start() != ESP_OK) {
    ESP_ERROR_CHECK(esp_ble_conn_stop());
    ESP_ERROR_CHECK(esp_ble_conn_deinit());
  }


}

static void twr_done_cb(uint64_t src, uint64_t dst, uint16_t dist,
						 uint16_t num)
{
  LOG_INF("TWR Done %04X: %d cm", (uint16_t)dst, dist);
}

void test_twr(void)
{
  // decadriver init
    
  dw3000_hw_init();
  dw3000_hw_reset();
  dw3000_hw_init_interrupt();

  // libdeca init
  dwhw_init();
  dwphy_config();

  dwphy_set_antenna_delay(DWPHY_ANTENNA_DELAY);

  #define enable_TO_ERR
  #ifdef enable_TO_ERR
  dwmac_init(PANID,MAC16,dwprot_rx_handler,dwprot_to_handler,dwprot_err_handler);
  #else
  dwmac_init(PANID, MAC16, dwprot_rx_handler, NULL, NULL);
  #endif


  
  dwmac_set_frame_filter();
  twr_init(TWR_PROCESSING_DELAY,true);
  twr_set_observer(twr_done_cb);
  // two way ranging to 0x0001
  #ifdef TX

while (1) {
    if (!twr_in_progress()) {
        twr_start(0x0001);
    }
    vTaskDelay(pdMS_TO_TICKS(50)); // 20 Hz trigger check
}
  #endif

  #ifdef RX
  dwmac_set_rx_reenable(true);
dwt_forcetrxoff();
dwt_rxenable(DWT_START_RX_IMMEDIATE);
  #endif
}

dwprot_to_handler() {}
dwprot_err_handler() {}