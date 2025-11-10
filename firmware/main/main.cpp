#include "config_local.h"

#define WIFI_DEBUG 0

#include <esp_log.h>
#include <interface.h>
#include <uac.h>
#include <ui.h>
#include "dns_service.h"

#include "http_server.h"
#include "settings.h"
#if !WIFI_DEBUG
#include "wifi.h"
#endif
#if WIFI_DEBUG
#include "wifi_debug.h"
#endif
#include "midi.h"
#include "adc.h"
#include "message_handling.h"
#include <power.h>
#include "flash.h"

#include <stdio.h>

bool debugMode = false;

extern "C" void app_main(void) {
	// Start interface task
	Interface::init();

	// start adc task
	hardware::ADC::start();

	// wait for ADC Calibration to be done
	vTaskDelay(100);

	printf("Start interface task\n");
	// start interface task
	Interface::start();
	printf("Initialize NVS for WiFi\n");
	// Initialize NVS for WiFi
	esp_err_t ret = nvs_flash_init();
	if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		ret = nvs_flash_init();
	}
	ESP_ERROR_CHECK(ret);
	// reset flash memory if both buttons are pressed at boot
	if (Interface::button1.getState() && Interface::button2.getState()) {
		printf("Resetting flash memory\n");
		hardware::Flash::erasePresetStorage();
	}

	printf("Start Wifi Soft AP\n");

	Settings::loadSettings();

#if !WIFI_DEBUG
	wifi_init_softap();
#endif
#if WIFI_DEBUG
	wifi_init_sta();
#endif

	printf("Start http server\n");
	// setup_server_old(MessageHandler::handle_flatbuffer_message); //wo string message
	setup_server(MessageHandler::handle_flatbuffer_message, MessageHandler::handle_string_message);
	printf("Start mDNS service\n");
	start_mdns_service();
	// Enable debug mode if button 2 is pressed at boot
	if (Interface::button2.getState()) {
		debugMode = true;
	}

	if (WIFI_DEBUG) {
		// debugMode = false;
		printf("Debug mode enabled\n");
	}


	// measure power
	Power::measure();
    // start UI task
    UI::start();
	// init USB	
	if(!debugMode) {
	if (UAC::start() == ESP_OK) {
				MIDI::usbMidiEnabled = false;
				MIDI::start();
				printf("===================================================\n");
				printf("USB host initialized successfully\n");
				printf("===================================================\n");
		} else {
			vTaskDelay(pdMS_TO_TICKS(100));	
			MIDI::usbMidiEnabled = true;
			MIDI::start();
			printf("===================================================\n");
			printf("USB device initialized successfully\n");
			printf("===================================================\n");
		}
	}
}
