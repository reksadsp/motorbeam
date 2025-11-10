#include <trigger.h>
#include <settings.h>
#include <adc.h>
#include <esp_log.h>

namespace interface {

static const char *TAG = "Trigger";
int Trigger::triggerThreshold = Settings::getTriggerThreshold(); // Initialize with default value...XXX

void Trigger::init(QueueHandle_t queue) {
	eventQueue = queue;
}

void Trigger::update() {
	static int cnt = 0;

	int raw = hardware::ADC::readADC2();

	static int  raw_max	 = 0;
	static int  raw_prev	 = 0;
	static int  trigger_time = 0;
	static bool locked	 = false;

	if (raw > triggerThreshold && !locked) {
		if (!triggered) {
			triggered    = true;
			raw_max	     = raw;
			trigger_time = now();
		} else if (raw > raw_max) {
			raw_max = raw;
		}
	}

	if (triggered && (now() - trigger_time) > 2) {
		triggered = false;
		locked	  = true;
		generateEvent(static_cast<float>(raw_max / 32) * 1.2f);
	}

	if (locked && (now() - trigger_time) > 100) {
		locked = false;
	}

	raw_prev = raw;

	// send raw value as velocity for debugging
	// cnt++;
	// if (cnt>20){
	//     generateEvent(static_cast<float>(raw/32));
	//     cnt = 0;
	// }
}


void Trigger::generateEvent(int velocity) {
	Event_t event;
	event.type  = Event_t::TRIGGER_ON;
	event.force = velocity;

	// limit to 128 (may midi val)
	if (event.force > 127.f)
		event.force = 127.f;
	if (event.force < 0.f)
		event.force = 0.f;

	// ESP_LOGI(TAG, "Kick trigger detected. Velocity = %f", event.force);
	// Send an event to queue.  Wait for 10 ticks for space to become available if necessary.
	if (xQueueSendToBack(eventQueue, &event, (TickType_t)0) != pdPASS) {
		ESP_LOGE(TAG, "Event queue full");
	}
}

}