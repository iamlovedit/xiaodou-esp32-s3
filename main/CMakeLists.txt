idf_component_register(
    SRCS "main.c" "display.c" "sound.c" "core/robot.c" "core/face.c"
    INCLUDE_DIRS "." "core"
    PRIV_REQUIRES esp_timer esp_lcd esp_driver_spi esp_driver_gpio esp_driver_i2s
    EMBED_FILES "voice/hello.pcm" "voice/rest.pcm" "voice/quiet.pcm"
)
