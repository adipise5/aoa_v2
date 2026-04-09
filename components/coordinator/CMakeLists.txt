idf_component_register(
    SRCS "coordinator.c"
    INCLUDE_DIRS "include"
    REQUIRES
        sensor_validator
        aoa_estimator
        flight_control_fsm
        warning_manager
        elevator_cmd
        fault_logger
        led_driver
        config
        freertos
    PRIV_REQUIRES log esp_timer
)
