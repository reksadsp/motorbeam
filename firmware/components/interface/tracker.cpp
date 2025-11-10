#include <tracker.h>
#include <adc.h>
#include <cstring>
#include <esp_log.h>
#include <gpio.h>
#include <algorithm>
#include <interface.h>

namespace interface {

int *Tracker::sensorVals;
int  Tracker::threshold		   = 900;
bool Tracker::calibDone		   = false;

std::array<Tracker::TrackedPoint, Tracker::maxPoints> Tracker::lastPoints;

float Tracker::calibVals[numMuxChannels * numAdcChannels] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
							      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

QueueHandle_t Tracker::pointsQueue = xQueueCreate(10, sizeof(std::array<Tracker::TrackedPoint, Tracker::maxPoints>));

void Tracker::read() {
	sensorVals = hardware::ADC::getBuffer();
}

void Tracker::calibrate() {
	for (int i = 0; i < numMuxChannels * numAdcChannels; i++) {
		calibVals[i] = sensorVals[i];
	}
	calibDone = true;
}

void Tracker::analyze() {
	sensorVals = hardware::ADC::getBuffer();

	if (!calibDone) {
		calibrate();
	}

	int				    pointIdx = 0;
	std::array<TrackedPoint, maxPoints> newPoints;

	// high pass filter
	for (int i = 0; i < (numSensorCells); i++) {
		calibVals[i] = calibVals[i] + a * (float(sensorVals[i]) - calibVals[i]);
	}

	for (int i = 0; i < (numSensorCells); i++) {
		int sensorVal = sensorVals[i] /*- int(calibVals[i])*/;

		// scan for sensor cells that sense pressure
		if (sensorVal - calibVals[i] > threshold) {
			// scan for more cells in the same cluster and calc sum and max position
			int sum = 0;
			int max = 0;

			while ((sensorVals[i] - calibVals[i] > threshold) && (i < numSensorCells)) {
				sensorVal = sensorVals[i] - calibVals[i] / sensorVals[i] - threshold; //gewichtung, sonst fehlt oben was...
				sum += sensorVal;
				max += i * sensorVal;
				i++;
			}

			float pos, force;

			//prevent division by 0
			if (sum > 1) {
				// calculate position and force values from sum and max values
				pos		 = 2.f * static_cast<float>(max) / static_cast<float>(sum) - 1.f;
				float transition = (pos + 1) / 2 - int((pos + 1) / 2);
				float CorrectionFactor;

				if (transition < 0.5f) {
					CorrectionFactor = 0.8f + (1.2f * (0.5f - transition));
				} else {
					CorrectionFactor = 0.8f + (1.2f * (transition - 0.5f));
				}

				force = CorrectionFactor * static_cast<float>(sum) / static_cast<float>(numSensorCells);
			} else {
				pos   = 0.f;
				force = 0.f;
			}

			// generate TrackedPoint
			TrackedPoint thisPoint = {
				.pos   = pos,
				.force = force,
			};

			int idx = pointIdx;

			if (idx < maxPoints)
				newPoints[idx] = thisPoint;
			pointIdx++;
		}
	}

	// sort points accoreding to previous points
	for (int i = 0; i < maxPoints; i++) {
		if (newPoints[i].pos < 1.f)
			break;

		int newIdx = i;

		// scan if point with similar position already exists to keep index
		for (int j = 0; j < maxPoints; j++) {
			if (abs(newPoints[i].pos - lastPoints[j].pos) < 6.f) {
				newIdx = j;
			}
		}

		// swap if index changed
		if (newIdx != i) {
			TrackedPoint tmp  = newPoints[newIdx];
			newPoints[newIdx] = newPoints[i];
			newPoints[i]	  = tmp;
		}
	}

	Interface::sensor.updatePoints(newPoints);

	// send active points vector to queue
	// xQueueSendToBack(pointsQueue, &newPoints, (TickType_t)5);

	for (int i = 0; i < maxPoints; i++) {
		lastPoints[i] = newPoints[i];
	}
}

}