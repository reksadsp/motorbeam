/*
 * preset.cpp
 *
 *  Created on: Jan 10, 2024
 *      Author: flori
 */

#include <preset.h>
#include <esp_log.h>
#include "nvs_flash.h"
#include "nvs.h"
#include <led.h>
#include <midi.h>
#include <flash.h>
#include <message_handling.h>

#define STORAGE_NAMESPACE "preset_storage"

int Preset::instanceCounter = 0;

Preset::Preset(int numSegments, rgb_t baseColor) {
	// assert numbSegment
	params.numSegments = numSegments;

	if (numSegments < 1) {
		ESP_LOGE("Preset", "Number Segments less than 1");
		params.numSegments = 1;
	}
	ID = instanceCounter;
	instanceCounter++;

	int numPxPerSide = hardware::LED::numPixel / 2 + 2;
	int segmentSize	 = numPxPerSide / numSegments;
	int rest	 = numPxPerSide % numSegments;

	int offset = rest / 2;

	for (int i = 0; i < numSegments; i++) {
		Segment segment{ offset + i * segmentSize, segmentSize - 2, baseColor, 36 + i, i + 1 };
		segment.setMidiChannel(ID);
		segments.push_back(segment);
	}
}

Preset::Preset(std::vector<rgb_t> vec, std::string name = "Default Preset") {
	params.numSegments = vec.size();
	setName(name.c_str());

	if (params.numSegments < 1) {
		ESP_LOGE("Preset", "Number Segments less than 1");
		params.numSegments = 1;
	}
	ID = instanceCounter;
	instanceCounter++;

	int numPxPerSide = hardware::LED::numPixel / 2 + 2;
	int segmentSize	 = numPxPerSide / params.numSegments;
	int rest	 = numPxPerSide % params.numSegments;

	int offset = rest / 2;

	for (int i = 0; i < params.numSegments; i++) {
		Segment segment{ offset + i * segmentSize, segmentSize - 2, vec[i], 36 + i, i + 1 };
		segment.setMidiChannel(ID);
		segments.push_back(segment);
	}
}

void Preset::show() {
	for (auto &segment : segments) {
		segment.show();
	}

	int width = chokeForce / 4.f;
	hardware::LED::touchAnimation(hardware::LED::SIDE_BOTH, chokePos, 50, params.chokeColor, width);

	if (triggerNoteIsOn && (now() - triggerNoteTime) > triggerNoteLength) {
		sendTriggerOff();
		triggerNoteIsOn = false;
	}
}

void Preset::checkHit(float pos, float force) {
	for (size_t i = 0; i < segments.size(); i++) {
		bool active = segments[i].checkHit(pos, force);

		// send hit response only on segment change
		if (active && i != activeSegmentIdx) {
			activeSegmentIdx = i;
			MessageHandler::send_hit_response(activeSegmentIdx);
		}
	}
}

// XXX magic numbers, color
void Preset::updateChoke(float pos, float force) {
	chokePos   = pos;
	chokeForce = force;

	if (params.sendChokePB) {
		MIDI::sendPitchbend(force, params.chokeChannel);
	}
	if (params.sendChokeCC) {
		MIDI::sendCC(params.chokeCC, force, params.chokeChannel);
	}
	if (params.sendChokeNote && !chokeNoteIsOn) {
		MIDI::sendNoteOn(params.chokeNote, params.chokeChannel, force);
	}
	if (chokeNoteIsOn && force == 0) {
		MIDI::sendNoteOff(params.chokeNote, params.chokeChannel);
	}
}

void Preset::sendTriggerOn(float velocity) {
	if (params.triggerActive) {
		MIDI::sendNoteOn(params.triggerNote, params.triggerChannel, velocity);
		triggerNoteIsOn = true;
		triggerNoteTime = now();
	}
}

void Preset::sendTriggerOff() {
	if (params.triggerActive) {
		MIDI::sendNoteOff(params.triggerNote, params.triggerChannel);
	}
}

void Preset::setBaseColor(rgb_t color) {
	for (auto &segment : segments) {
		segment.setColor(color);
	}
}

void Preset::setMidiChannel(int channel) {
	for (auto &el : segments) {
		el.setMidiChannel(channel);
	}
}

void Preset::save() {
	hardware::Flash::savePreset(this);

	// blink segments when saved succesfully
	for (auto &el : segments) {
		el.highlight();
	}
}

void Preset::recall() {
	hardware::Flash::recallPreset(this);
}
