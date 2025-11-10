#pragma once

#include <vector>
#include <segment.h>
#include <string>
#include "animation.h"

class Preset {
    public:
	struct Params {
		char	 name[32] = "Default Preset"; // Fixed size char array for name
		uint16_t numSegments;

		bool	 triggerActive	= false;
		uint8_t	 triggerChannel = 10;
		uint16_t triggerNote	= 24;

		bool  chokeActive = false;
		rgb_t chokeColor  = { 127, 0, 0 };

		uint8_t	  chokeChannel = 5;
		u_int16_t chokeNote    = 36;
		u_int16_t chokeCC      = 20;

		bool sendChokeNote = false;
		bool sendChokePB   = false;
		bool sendChokeCC   = false;

		bool frontOff = false; // not used but kept for compatibility

		Animation::Type animationType = Animation::HIGHLIGHT;
	};

    private:
	static int instanceCounter;
	int	   ID;

	Params params;

	int chokeForce = 0;
	int chokePos   = 0;

	bool chokeNoteIsOn = false;

	bool triggerNoteIsOn   = false;
	int  triggerNoteLength = 10;
	int  triggerNoteTime   = 0;

	int activeSegmentIdx = 0;

	const char *scale = "none";

    public:
	std::vector<Segment> segments;

	Preset(int _numSegments, rgb_t baseColor);
	Preset(std::vector<rgb_t> vec, std::string name);

	void setParams(Params newParams) {
		params = newParams;
		for (auto &el : segments) {
			el.setAudienceAnimationType(params.animationType);
		}
	}

	Params getParams() const {
		return params;
	}

	int getNumSegments() const {
		return params.numSegments;
	}

	void setNumSegments(int numSegments) {
		params.numSegments = numSegments;
	}

	void setMidiChannel(int channel);

	void show();
	void checkHit(float pos, float force);
	void updateChoke(float pos, float force);
	void sendTriggerOn(float velocity);
	void sendTriggerOff();
	void setBaseColor(rgb_t color);

	void save();
	void recall();

	void setSegments(std::vector<Segment> newSegments) {
		segments = newSegments;
	}

	std::vector<Segment> *getSegments() {
		return &segments;
	}

	int getID() {
		return ID;
	}

	void setChokeChannel(int val) {
		params.chokeChannel = val;
	}
	int getChokeChannel() {
		return params.chokeChannel;
	}

	void setChokeNote(int val) {
		params.chokeNote = val;
	}
	int getChokeNote() {
		return params.chokeNote;
	}

	void setChokeCC(int val) {
		params.chokeCC = val;
	}
	int getChokeCC() {
		return params.chokeCC;
	}

	void setChokeColor(rgb_t val) {
		params.chokeColor = val;
	}
	rgb_t getChokeColor() {
		return params.chokeColor;
	}

	void setChokeActive(bool val) {
		params.chokeActive = val;
	}

	bool isChokeActive() {
		return params.chokeActive;
	}

	void setSendChokeNote(bool val) {
		params.sendChokeNote = val;
	}
	bool isSendChokeNote() {
		return params.sendChokeNote;
	}

	void setSendChokeCC(bool val) {
		params.sendChokeCC = val;
	}
	bool isSendChokeCC() {
		return params.sendChokeCC;
	}
	void setSendChokePB(bool val) {
		params.sendChokePB = val;
	}
	bool isSendChokePB() {
		return params.sendChokePB;
	}

	void setTriggerChannel(int ch) {
		params.triggerChannel = ch;
	}

	int getTriggerChannel() {
		return params.triggerChannel;
	}

	void setTriggerNote(int note) {
		params.triggerNote = note;
	}

	int getTriggerNote() {
		return params.triggerNote;
	}

	void setSendTrigger(bool val) {
		params.triggerActive = val;
	}

	bool getSendTrigger() {
		return params.triggerActive;
	}
	bool getFrontOff() {
		return params.frontOff;
	}

	void setFrontOff(bool val) {
		params.frontOff = val;
	}

	Animation::Type getAnimationType() const {
		return params.animationType;
	}

	void setAnimationType(Animation::Type type) {
		params.animationType = type;

		for (auto &el : segments) {
			el.setAudienceAnimationType(type);
		}
	}

	void setScale(const char *newScale) {
		scale = newScale;
	}

	const char *getScale() const {
		return scale;
	}

	static uint32_t now() {
		return esp_timer_get_time() / 1000;
	}

	const char *getName() {
		return params.name;
	}

	void setName(const char *newName) {
		strncpy(params.name, newName, sizeof(params.name) - 1);
		params.name[sizeof(params.name) - 1] = '\0'; // Ensure null termination
	}
};