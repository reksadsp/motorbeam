idf_component_register(
                    SRCS uac.cpp
                    INCLUDE_DIRS include
                    INCLUDE_DIRS ../hardware/include
                                 ${CMAKE_CURRENT_SOURCE_DIR}/../../../plugin/dsp/include/
                    REQUIRES usb tinyusb usb_stream driver
                    )