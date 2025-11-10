#pragma once

#include <sensor.h>
#include <button.h>
#include <trigger.h>
#include <event.h>
#include <freertos/idf_additions.h>

using namespace interface;

class Interface {
    public:
	static Sensor  sensor;
	static Button  button1;
	static Button  button2;
	static Trigger trigger;

	static QueueHandle_t eventQueue;
	static QueueHandle_t pointsQueue;

    public:
	static void start();

	static void init();
	static void run(void *);
};