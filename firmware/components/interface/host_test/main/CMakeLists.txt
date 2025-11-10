idf_component_register(SRCS "interface_test.cpp" "../../sensor.cpp"
                    INCLUDE_DIRS
                    "."
                    "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
                    SRC_DIRS "../../."
                    REQUIRES cmock unity spi_flash esp_timer)

target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
target_link_libraries(${COMPONENT_LIB} --coverage)
