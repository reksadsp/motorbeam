#pragma once

#include <array>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace interface {
class Tracker {
    public:
	struct TrackedPoint {
		float pos   = 0.f;
		float force = 0.f;
	};

	static QueueHandle_t pointsQueue;

	static constexpr int maxPoints	    = 4;
	static constexpr int numMuxChannels = 4;
	static constexpr int numAdcChannels = 10;
	static constexpr int numSensorCells = 38;

	static constexpr float a = 0.00002f; // coefficient for highpass filtering

	static int threshold;

	static int calibrationVariation; // variation for calibration, used to prevent false positives

	static constexpr int calibNumAverages = 100;

	static bool calibDone;

	static constexpr int posClaim = 6;

    private:
	static int  *sensorVals;
	static float calibVals[numMuxChannels * numAdcChannels];

	static std::array<TrackedPoint, maxPoints> lastPoints;

    public:
	static void read();
	static void calibrate();
	static void analyze();
	static void generatePoint(float pos, float force, int idx);

	static void setThreshold(int thresh) {
		threshold = thresh;
	}
};
}