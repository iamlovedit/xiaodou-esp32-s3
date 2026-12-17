#include "board.h"
#include "peripherals.h"
#include "face.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static QueueHandle_t inbox;
static SemaphoreHandle_t finished;
static esp_lcd_panel_handle_t panel;
DMA_ATTR static uint16_t strips[2][WIDTH * ROWS];

static bool sent(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *ev, void *ctx) {
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(finished, &wake);
    return wake == pdTRUE;
}

static void draw_loop(void *unused) {
    Face face;
    bool sent_once = false;
    unsigned next = 0;
    while (xQueueReceive(inbox, &face, portMAX_DELAY) == pdTRUE) {
        for (int y=0; y<HEIGHT; y+=ROWS) {
            uint16_t *buf = strips[next];
            face_draw(&face, y, buf);
            for (int i=0; i<WIDTH*ROWS; ++i) buf[i] = __builtin_bswap16(buf[i]);
            // Render the next strip while SPI transmits. Never touch an in-flight buffer.
            if (sent_once && xSemaphoreTake(finished, pdMS_TO_TICKS(120)) != pdTRUE) {
                ESP_LOGE("screen", "SPI completion timed out, audio stays active");
                vTaskDelete(NULL);
                return;
            }
            ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, y, WIDTH, y + ROWS, buf));
            sent_once = true;
            next ^= 1;
        }
    }
}

void display_start(void) {
    inbox = xQueueCreate(1, sizeof(Face));
    finished = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(inbox && finished ? ESP_OK : ESP_ERR_NO_MEM);
    const spi_bus_config_t bus = {
        .mosi_io_num=PIN_LCD_MOSI, .sclk_io_num=PIN_LCD_CLK, .miso_io_num=-1,
        .quadwp_io_num=-1, .quadhd_io_num=-1, .max_transfer_sz=sizeof strips[0]
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    esp_lcd_panel_io_handle_t io = NULL;
    const esp_lcd_panel_io_spi_config_t link = {
        .dc_gpio_num=PIN_LCD_DC, .cs_gpio_num=PIN_LCD_CS, .pclk_hz=LCD_CLOCK_HZ,
        .spi_mode=0, .lcd_cmd_bits=8, .lcd_param_bits=8,
        .trans_queue_depth=2, .on_color_trans_done=sent
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &link, &io));
    const esp_lcd_panel_dev_config_t cfg = {
        .reset_gpio_num=PIN_LCD_RESET, .bits_per_pixel=16,
        .rgb_ele_order=LCD_BGR ? LCD_RGB_ELEMENT_ORDER_BGR : LCD_RGB_ELEMENT_ORDER_RGB,
        .data_endian=LCD_RGB_DATA_ENDIAN_BIG
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &cfg, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, LCD_X_OFFSET, LCD_Y_OFFSET));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, LCD_MIRROR_X, LCD_MIRROR_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, LCD_INVERT));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
#if PIN_LCD_BL >= 0
    ESP_ERROR_CHECK(gpio_set_direction(PIN_LCD_BL, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(PIN_LCD_BL, LCD_BL_ACTIVE));
#endif
    ESP_ERROR_CHECK(xTaskCreatePinnedToCore(draw_loop, "face", 4096, NULL, 3, NULL,
                   CONFIG_FREERTOS_NUMBER_OF_CORES - 1) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    display_offer((Face){.mode=IDLE});
}

void display_offer(Face face) { xQueueOverwrite(inbox, &face); }
