idf_component_register(
    SRCS "uart_parser.c"
    INCLUDE_DIRS "include"
    REQUIRES common freertos
    PRIV_REQUIRES esp_driver_uart log
)
