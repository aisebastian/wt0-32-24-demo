idf_component_register(
    SRCS
        "main.cpp"
        "display.cpp"
        "hall_sensor.cpp"
        "button.cpp"
        "motor.cpp"
        "demo_state.cpp"
        "gpio_toggle.cpp"
        "led_ring.cpp"
    INCLUDE_DIRS "."
    REQUIRES
        driver
        esp_lcd
        esp_driver_rmt
        esp_mm
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
