#pragma once

#include <event.h>
#include <vector>
#include <array>
#include <tracker.h>
#include <activepoint.h>

namespace interface {

class Sensor {
    public:
	static QueueHandle_t eventQueue;

	static int threshold;
	static int chokeThreshold;

	static constexpr int updateTimeMs = 20;
	static constexpr int pressTimeMs  = 5;
	static constexpr int waitTicks	  = 0;

    private:
	static constexpr int numMuxChannels = 4;
	static constexpr int numAdcChannels = 10;
	static constexpr int numSensors	    = 38;

	int sensorVals[numMuxChannels * numAdcChannels];

	ActivePoint_t	      activePoints[Tracker::maxPoints];
	Tracker::TrackedPoint trackerPoints[Tracker::maxPoints];

    public:
	void	    init(QueueHandle_t);
	void	    update();
	static void generateEvent(Event_t::type_t, float pos, float force);

	void updatePoints(std::array<Tracker::TrackedPoint, Tracker::maxPoints> &points) {
		for (int i = 0; i < Tracker::maxPoints; i++) {
			activePoints[i].update(points[i].pos, points[i].force);
		}
	}

	static void setThreshold(int thresh) {
		threshold = thresh;
	}
	static void setChokeThreshold(int thresh) {
		chokeThreshold = thresh;
	}
};

}
