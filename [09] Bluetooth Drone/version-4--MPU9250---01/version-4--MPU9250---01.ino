#include <stdio.h>
#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define I2C_MASTER_SCL_IO           22        // GPIO number for I2C master clock
#define I2C_MASTER_SDA_IO           21        // GPIO number for I2C master data
#define I2C_MASTER_NUM              I2C_NUM_0 // I2C port number
#define I2C_MASTER_FREQ_HZ          100000    // I2C master clock frequency
#define I2C_MASTER_TX_BUF_DISABLE   0         // I2C master doesn't need TX buffer
#define I2C_MASTER_RX_BUF_DISABLE   0         // I2C master doesn't need RX buffer
#define I2C_TIMEOUT_MS              1000

static const char *TAG = "I2C_SCANNER";

// I2C master initialization
esp_err_t i2c_master_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) return err;

    return i2c_driver_install(I2C_MASTER_NUM, conf.mode,
                              I2C_MASTER_RX_BUF_DISABLE,
                              I2C_MASTER_TX_BUF_DISABLE, 0);
}

// Function to scan all I2C addresses
void i2c_scan_bus()
{
    ESP_LOGI(TAG, "Starting I2C bus scan...");

    for (uint8_t addr = 1; addr < 127; addr++) {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();

        // Only sending address, no data
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
        i2c_master_stop(cmd);

        esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, I2C_TIMEOUT_MS / portTICK_PERIOD_MS);
        i2c_cmd_link_delete(cmd);

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Device found at address 0x%02X", addr);

            // Try reading one byte to see if communication works
            uint8_t data = 0;
            ret = i2c_master_read_from_device(I2C_MASTER_NUM, addr, &data, 1, I2C_TIMEOUT_MS / portTICK_PERIOD_MS);
            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "Read success from 0x%02X: 0x%02X", addr, data);
            } else {
                ESP_LOGW(TAG, "NACK or read failed at 0x%02X - deeper issue, code: %s", addr, esp_err_to_name(ret));
            }

        } else if (ret == ESP_ERR_TIMEOUT) {
            ESP_LOGW(TAG, "I2C timeout at address 0x%02X", addr);
        } else {
            // Most likely a NACK
            // ESP_LOGD(TAG, "No device at address 0x%02X", addr); // Uncomment for full scan
        }
    }

    ESP_LOGI(TAG, "I2C scan complete.");
}

void app_main(void)
{
    ESP_ERROR_CHECK(i2c_master_init());
    vTaskDelay(100 / portTICK_PERIOD_MS); // Delay for device boot

    while (1) {
        i2c_scan_bus();
        vTaskDelay(pdMS_TO_TICKS(5000)); // Repeat scan every 5s
    }
}
