idf_component_register(
    SRCS "fault_logger.c"
    INCLUDE_DIRS "include"
    REQUIRES common esp_timer
    PRIV_REQUIRES log
)
