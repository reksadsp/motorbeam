idf_component_register(
					SRCS			midi.cpp
									uartmidi.c
                    INCLUDE_DIRS 	include 
                    				../interface/include
                    				../userinterface/include
									../../config   
									../hardware/include
                    REQUIRES 		esp_tinyusb tinyusb led_strip_spi 
					PRIV_REQUIRES nvs_flash console
                    				)

