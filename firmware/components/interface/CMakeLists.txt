idf_component_register(
					SRCS	 		interface.cpp
									sensor.cpp
									button.cpp
									tracker.cpp
									activepoint.cpp
									trigger.cpp
									power.cpp
									
                    INCLUDE_DIRS 	include	
									"../hardware/include"
									"../userinterface/include"
									                    				
                    REQUIRES 		esp_adc
									driver
									led_strip_spi
									esp_timer
                    				)

