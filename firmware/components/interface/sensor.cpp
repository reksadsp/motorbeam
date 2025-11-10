/*
 * sensor.cpp
 *
 *  Created on: Jan 4, 2024
 *      Author: flori
 */

#include <sensor.h>
#include <freertos/idf_additions.h>
#include <esp_log.h>
#include <math.h>
#include <tracker.h>

namespace interface {

int Sensor::threshold	   = 10;
int Sensor::chokeThreshold = 20; // default choke threshold

QueueHandle_t Sensor::eventQueue;

// fast approximation of exp
inline float fastExp(float x) {
	x = (1.f + x / 9.f);
	x *= x;
	x *= x;
	x *= x;
	x *= x;
	x *= x;
	x *= x;
	return x;
}

// velocity curve TODO: magic numbers
inline float velocityCurve(float x) {
	return 140.f / (1.f + fastExp(-0.007f * (x - 80.f)));
}

void testVelocityCurve() {
	printf("\n");
	for (int i = 0; i < 128; i++) {
		printf("%f \n, ", velocityCurve(i));
	}
}

void Sensor::init(QueueHandle_t handle) {
	// testVelocityCurve();
	eventQueue = handle;

	update();
}

void Sensor::update() {
	static std::array<Tracker::TrackedPoint, Tracker::maxPoints> trackerPoints;

	if (xQueueReceive(Tracker::pointsQueue, &trackerPoints, (TickType_t)5) == pdPASS) {
		// hit detection
		for (int i = 0; i < Tracker::maxPoints; i++) {
			activePoints[i].update(trackerPoints[i].pos, trackerPoints[i].force);

			printf("Point: %f, %f  ", activePoints[i].getPosition(), activePoints[i].getForce());
		}
		printf("\n");
		vTaskDelay(1);
	}
}

void Sensor::generateEvent(Event_t::type_t type, float pos, float force) {
	Event_t event;

	event.type     = type;
	event.position = pos;
	float forceFactor;

	if (event.force < 50.f)
		forceFactor = 0.75f;

	if (event.force < 60.f)
		forceFactor = 0.75f;

	if (event.force < 70.f)
		forceFactor = 0.85f;

	if (event.force < 80.f)
		forceFactor = 1.0f;

	if (event.force < 90.f)
		forceFactor = 1.15f;

	if (event.force < 100.f)
		forceFactor = 1.30f;

	if (event.force < 110.f)
		forceFactor = 1.45f;

	if (event.force < 120.f)
		forceFactor = 1.50f;

	event.force = force * forceFactor - 30.f;

	event.force = force;

	// limit to 128 (may midi val)
	if (event.force > 127.f)
		event.force = 127.f;
	if (event.force < 0.f)
		event.force = 0.f;

	// printf("Event: %d, %f, %f \n", (int)type, pos, event.force);

	if (xQueueSendToBack(eventQueue, &event, (TickType_t)0) != pdPASS) {
		ESP_LOGE("Sensor", "Event queue full");
	}
}
}