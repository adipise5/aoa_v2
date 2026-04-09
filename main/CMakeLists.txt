idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        uart_parser
        sensor_validator
        aoa_estimator
        flight_control_fsm
        warning_manager
        elevator_cmd
        fault_logger
        led_driver
        config
        coordinator
    PRIV_REQUIRES freertos log
)
