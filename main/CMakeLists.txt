file(GLOB_RECURSE SRC_FILES *.c)

idf_component_register(
    SRCS ${SRC_FILES}
    INCLUDE_DIRS "."
    REQUIRES driver common input output adc pwm spi MAX6675 display4d7s
)