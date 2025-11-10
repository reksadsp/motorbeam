# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.22)
set(CMAKE_CXX_STANDARD 20)
# Shared components
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_SOURCE_DIR}/esp-idf-lib/components"
    "${CMAKE_SOURCE_DIR}/../plugin/dsp"
)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(drumbeam)

add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/drumbeam.uf2
                   COMMAND srec_cat ${CMAKE_BINARY_DIR}/drumbeam.bin -binary -offset 0x0 ${CMAKE_BINARY_DIR}/storage.bin -binary -offset 0x200000 -o combined.bin -binary

                   COMMAND python ${CMAKE_CURRENT_LIST_DIR}/uf2/utils/uf2conv.py ${CMAKE_BINARY_DIR}/combined.bin --convert -f ESP32S3 -o ${CMAKE_BINARY_DIR}/combined.uf2 -b 0x0
                   DEPENDS app)
add_custom_target(post_build_binary ALL DEPENDS ${CMAKE_BINARY_DIR}/drumbeam.uf2)
