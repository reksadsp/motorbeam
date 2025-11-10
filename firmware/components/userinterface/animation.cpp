#include "animation.h"
#include <math.h>
#include "freertos/task.h"
#include "settings.h"

using namespace hardware;

void Animation::start(int pos) {
	startTime = now();
	startPos  = pos;
	running	  = true;
}

void Animation::stop() {
	if (!running) {
		return;
	}

	running = false;
}

void Animation::show() {
	if (type == OFF) {
		return;
	}

	if (!running) {
		if (type == HIGHLIGHT) {
			showSegment();
		}
		return;
	}

	if (now() - startTime > duration) {
		running = false;
		return;
	}

	switch (type) {
	case HIGHLIGHT:
		showHighlight();
		break;
	case FLASH:
		showFlash();
		break;
	case SPARKLE:
		showSparkle();
		break;
	case BEAM:
		showBeam();
		break;
	default:
		break;
	}
}

void Animation::showSegment() {
	LED::fillSegment(side, ledIndex, ledSize, baseBrightness, color);
}

void Animation::showHighlight() {
	int brightness = maxBrightness - (now() - startTime) * (maxBrightness - baseBrightness) / duration;
	LED::fillSegment(side, ledIndex, ledSize, brightness, color);
}

void Animation::showFlash() {
	int brightness = maxBrightness - (now() - startTime) * (maxBrightness) / duration;
	LED::fillSegment(side, 0, LED::numPixel, brightness, color);
}

void Animation::showSparkle() {
	float dist    = static_cast<float>(now() - startTime) / static_cast<float>(duration); // relative distance in [0, 1]
	int   ledDist = dist * LED::numPixel / 8; // distance in pixels

	int brightness = maxBrightness - (now() - startTime) * maxBrightness / duration;

	LED::setPixel(side, startPos + ledDist, brightness - baseBrightness, color);
	LED::setPixel(side, startPos - ledDist, brightness - baseBrightness, color);
}

void Animation::showBeam() {
	float dist    = static_cast<float>(now() - startTime) / static_cast<float>(duration); // relative distance in [0, 1]
	int   ledDist = dist * LED::numPixel / 2; // distance in pixels

	int posL = startPos - ledDist;
	int posR = startPos + ledDist;

	for (int i = 0; i < LED::numPixel / 2; i++) {
		float valL = (cosLED((i - posL + 12) * M_PI / 18.f));
		float valR = (cosLED((i - posR + 24) * M_PI / 18.f));

		if (i <= startPos) {
			LED::setPixel(side, i, maxBrightness * valL, color);
		} else {
			LED::setPixel(side, i, maxBrightness * valR, color);
		}
	}
}

float Animation::cosLED(float in) {
	if (in < 0.f || in > 2.f * static_cast<float>(M_PI)) {
		return 0.f;
	} else {
		return 0.5f - cos(in) / 2.f;
	}
}

void Animation::bootAnimation() {
	int pxPerSide = LED::numPixel / 2;
	for (float i = 0; i < 4 * M_PI; i += 0.13f) {
		LED::blackout();
		rgb_t color = { 108, 0, 0 };

		for (int j = 0; j < pxPerSide; j++) {
			float val = cosLED(i - j * M_PI / 60);

			if (j < pxPerSide / 2) {
				color.r -= 3;
				color.g += 3;
			} else {
				color.g -= 3;
				color.b += 3;
			}

			LED::setPixel(LED::SIDE_BOTH, j, maxBrightness * val, color);
		}
		LED::flush();

		vTaskDelay(10);
	}
}