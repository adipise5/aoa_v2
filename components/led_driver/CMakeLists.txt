idf_component_register(
    SRCS "led_driver.c"
    INCLUDE_DIRS "include"
    REQUIRES common
    PRIV_REQUIRES esp_driver_gpio freertos
)