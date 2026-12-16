#include "peripherals.h"
#include "board.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_check.h"

static i2s_chan_handle_t microphone, amplifier;
static int32_t rx[BLOCK * 2];
static int16_t tx[BLOCK * 2];

_Static_assert(MIC_SLOT == 0 || MIC_SLOT == 1, "Select a single I2S slot");
_Static_assert(MIC_GAIN >= 1 && MIC_GAIN <= 128, "Invalid input gain");
_Static_assert(VOICE_PERCENT >= 0 && VOICE_PERCENT <= 100, "Invalid output volume");

void sound_init(void) {
    i2s_chan_config_t reader = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    reader.dma_desc_num = 4;
    reader.dma_frame_num = BLOCK;
    ESP_ERROR_CHECK(i2s_new_channel(&reader, NULL, &microphone));
    const i2s_std_config_t mic = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        // 64 BCLK cycles per sample. L/R on the INMP441 selects the active slot.
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk=I2S_GPIO_UNUSED, .bclk=PIN_MIC_BCLK, .ws=PIN_MIC_WS,
                     .dout=I2S_GPIO_UNUSED, .din=PIN_MIC_SD}
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(microphone, &mic));
    ESP_ERROR_CHECK(gpio_set_pull_mode(PIN_MIC_SD, GPIO_PULLDOWN_ONLY));

    i2s_chan_config_t writer = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    writer.dma_desc_num = 3;
    writer.dma_frame_num = BLOCK;
    writer.auto_clear_after_cb = true;
    ESP_ERROR_CHECK(i2s_new_channel(&writer, &amplifier, NULL));
    const i2s_std_config_t amp = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk=I2S_GPIO_UNUSED, .bclk=PIN_SPK_BCLK, .ws=PIN_SPK_LRCK,
                     .dout=PIN_SPK_DATA, .din=I2S_GPIO_UNUSED}
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(amplifier, &amp));
    ESP_ERROR_CHECK(i2s_channel_enable(amplifier));
    ESP_ERROR_CHECK(i2s_channel_enable(microphone));
}

void sound_read(int16_t *mono) {
    size_t bytes = 0;
    ESP_ERROR_CHECK(i2s_channel_read(microphone, rx, sizeof rx, &bytes, 150));
    ESP_ERROR_CHECK(bytes == sizeof rx ? ESP_OK : ESP_ERR_INVALID_SIZE);
    for (int i = 0; i < BLOCK; ++i)
        mono[i] = mic_to_pcm(rx[i * 2 + MIC_SLOT], MIC_GAIN);
}

void sound_write(const int16_t *mono) {
    for (int i = 0; i < BLOCK; ++i)
        tx[i*2] = tx[i*2+1] = (int16_t)((int)mono[i] * VOICE_PERCENT / 100);
    size_t bytes = 0;
    ESP_ERROR_CHECK(i2s_channel_write(amplifier, tx, sizeof tx, &bytes, 150));
    ESP_ERROR_CHECK(bytes == sizeof tx ? ESP_OK : ESP_ERR_INVALID_SIZE);
}
