idf_component_register(
					SRCS	 		adc.cpp
									led.cpp
									gpio.cpp
									debug.cpp
									flash.cpp
									
                    INCLUDE_DIRS 	include	
									../interface/include
									../userinterface/include
									$ENV{IDF_PATH}/components/esp_adc/
									$ENV{IDF_PATH}/components/esp_hw_support/dma/
                    REQUIRES 		esp_adc 
                    				led_strip_spi
									driver
									nvs_flash
                    				)

