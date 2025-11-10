/*
 * segment.cpp
 *
 *  Created on: Jan 9, 2024
 *      Author: flori
 */

#include <segment.h>
#include <preset_handler.h>
#include <settings.h>
#include <midi.h>
#include <esp_log.h>
#include <interface.h>
#include <cmath>
using namespace hardware;

void Segment::show() {
	animationUser.show();
	animationAudience.show();

	static int activeCounter = 0;

	if (active)
		activeCounter++;

	if (active && (activeCounter > params.noteLength)) {
		if (Settings::getSendNote()) {
			MIDI::sendNoteOff(params.midiNote, params.midiChannel);
		}
		active	      = false;
		activeCounter = 0;
	}
}

float mapRange(int value, int fromLow, int fromHigh, float toLow, float toHigh, short curve = CurveType::LINEAR) {
	// Check if value is within the input range
	value = std::max(fromLow, std::min(value, fromHigh));

	// Normalize the value to a 0-1 range
	float normalized = float(value - fromLow) / (fromHigh - fromLow);

	// Apply the curve transformation
	float curved;
	switch (curve) {
	case CurveType::SIGMOID:
		curved = 1.f / (1.f + exp(-10.f * (normalized - 0.5f)));
		break;
	case CurveType::EXPONENTIAL:
		curved = exp(normalized) - 1;
		break;
	case CurveType::QUADRATIC:
		curved = normalized * normalized;
		break;
	case CurveType::CUBIC:
		curved = normalized * normalized * normalized;
		break;
	case CurveType::ROOT:
		curved = sqrt(normalized);
		break;
	case CurveType::LOGARITHMIC:
		curved = log(normalized + 1);
		break;
	case CurveType::PARABOLA:
		curved = 4 * normalized * (1 - normalized);
		break;
	case CurveType::LINEAR:
	default:
		curved = normalized;
		break;
	}

	// Scale and shift the normalized value into the desired output range
	return toLow + (curved * (toHigh - toLow));
}

bool Segment::checkHit(float pos, float force) {
	ESP_LOGD("SEGMENT", "checkHit: %f, %f", pos, force);

	if (pos >= params.startIdx && pos < (params.startIdx + params.length)) {
		ESP_LOGD("SEGMENT", "hit: %f, %f", pos, force);

		animationUser.start(pos);
		animationAudience.start(pos);

		if (!active) {
			//send position relative to segment as MIDI CC if enabled
			if (params.sendCC) {
				int innerPos = 127 * (pos - params.startIdx) / params.length;
				innerPos     = mapRange(innerPos, 0, 127, params.ccMin, params.ccMax, params.ccCurve);
				MIDI::sendCC(params.ccNum, innerPos, params.midiChannel);
			}

			// ESP_LOGD("SEGMENT", "velo raw [%d]", force);
			// ESP_LOGD("SEGMENT", "velo mapped [%d] - {%d, %d}", force, veloMin, veloMax);
			if (!Interface::button1.getState() && Settings::getSendNote()) {
				// XXX here velocity mapping
				// force will alyways be 0 - 127
				force = mapRange(force, 0, 127, params.veloMin, params.veloMax, params.veloCurve);
				MIDI::sendNoteOn(params.midiNote, params.midiChannel, force);
			}

			active = true;
		}
		return true;
	}
	return false;
}
