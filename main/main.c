#include "board.h"
#include "peripherals.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ASSET(name) extern const uint8_t name##_start[] asm("_binary_" #name "_pcm_start"); \
                    extern const uint8_t name##_end[] asm("_binary_" #name "_pcm_end")
#define CLIP(name) (Clip){name##_start, (uint32_t)(name##_end - name##_start)}
ASSET(hello);
ASSET(quiet);
ASSET(rest);

static const char *TAG = "deskbot";
static const char *modes[] = {"idle","listen","turn","echo","hello","quiet","rest"};
static Robot bot;
static uint32_t uptime_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

void app_main(void) {
    const gpio_config_t buttons = {
        .pin_bit_mask = (1ULL << PIN_TALK) | (1ULL << PIN_FOCUS),
        .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE, .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&buttons));
    display_start();
    sound_init();
    int16_t input[BLOCK], output[BLOCK];
    // Start the INMP441 clocks once. Drop startup zeros before accepting the first key.
    for (int i = 0; i < 32; ++i) sound_read(input);
    robot_init(&bot, (Prompts){CLIP(hello), CLIP(quiet), CLIP(rest)}, uptime_ms());
    ESP_LOGI(TAG, "v1.0.0 local audio 16000 Hz, internal free %u bytes, hello",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    vTaskPrioritySet(NULL, 6);
    unsigned frame = 0;
    for (;;) {
        sound_read(input);
        Mode before = bot.mode;
        uint32_t timer = bot.timer_length;
        robot_step(&bot, uptime_ms(), !gpio_get_level(PIN_TALK),
                   !gpio_get_level(PIN_FOCUS), input, output);
        sound_write(output);
        bool event = before != bot.mode || timer != bot.timer_length;
        if (event || (++frame % 4) == 0) display_offer(robot_face(&bot));
        if (event) ESP_LOGI(TAG, "%s, timer=%us, input=%u/%u blocks",
                            modes[bot.mode], (unsigned)robot_face(&bot).seconds_left,
                            bot.heard, bot.frames);
    }
}
