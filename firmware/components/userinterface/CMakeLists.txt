idf_component_register(
					SRCS	 		ui.cpp
									segment.cpp
									preset.cpp
									preset_handler.cpp
									settings.cpp
									animation.cpp
                    INCLUDE_DIRS 	include 
									"../audio/include"
                    				"../interface/include" 
                    				"../midi/include"   
									"../hardware/include" 
									"../../config" 
									"../network/include"
									"../../main"
                    REQUIRES 		led_strip_spi esp_tinyusb tinyusb hardware spi_flash nvs_flash network main
                    				)

