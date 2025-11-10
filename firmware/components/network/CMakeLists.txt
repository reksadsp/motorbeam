idf_component_register(
					SRCS	 		
									src/http_server.cpp
									src/websocket.cpp
                                    
                    INCLUDE_DIRS 	include
                                    ../../config
                                    ../userinterface/include
                                    ../hardware/include	  
            				
                    REQUIRES 		
                    "esp_http_server"
                    "spi_flash"
                    "vfs"
                    "spiffs"
                    "led_strip_spi"
                    				)
                                    


