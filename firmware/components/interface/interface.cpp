

#include <interface.h>
#include <adc.h>
#include <led.h>
#include <gpio.h>
#include <esp_log.h>
#include <debug.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <tracker.h>

using namespace hardware;

Sensor	      Interface::sensor;
QueueHandle_t Interface::eventQueue  = xQueueCreate(50, sizeof(Event_t));
QueueHandle_t Interface::pointsQueue = Tracker::pointsQueue;

Button	Interface::button1;
Button	Interface::button2;
Trigger Interface::trigger;

void Interface::start() {

	ESP_LOGI("Interface", "Start Interface Task");
	// Create Interface task and execute run function

	xTaskCreatePinnedToCore(run, "Interface", 4000, nullptr, 14, nullptr, 0);
	ESP_LOGI("Interface", "Interface Task Started");
}

void Interface::init() {
	ESP_LOGI("Interface", "Init interface");

	ESP_LOGI("Interface", "Init LED");
	LED::init();
	ESP_LOGI("Interface", "Init GPIO");

	GPIO::init();
}

void Interface::run(void *) {
	sensor.init(eventQueue);
	button1.init(eventQueue);
	button2.init(eventQueue);
	trigger.init(eventQueue);

	while (true) {
		sensor.update();
		trigger.update();
		button1.update();
		button2.update();
	}
}
