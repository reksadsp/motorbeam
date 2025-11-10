#pragma once

#include <event.h>
#include "esp_timer.h"

namespace interface {

class Trigger {
    private:
	QueueHandle_t eventQueue;

	static int triggerThreshold; 

	bool triggered = false;

    public:

	
	void update();
	void init(QueueHandle_t queue);

	static void setThreshold(int thresh) {
	    triggerThreshold = thresh;
	}

    private:
	void generateEvent(int velocity);

	// returns current time in milliseconds
	static uint32_t now() {
		return esp_timer_get_time() / 1000;
	}

};
}