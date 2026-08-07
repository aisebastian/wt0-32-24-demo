idf_component_register(
    SRCS
        "main.cpp"
        "display.cpp"
        "hall_sensor.cpp"
        "button.cpp"
        "motor.cpp"
        "demo_state.cpp"
        "gpio_toggle.cpp"
    INCLUDE_DIRS "."
    REQUIRES
        driver
        esp_lcd
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
