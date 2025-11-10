/*
 * segment.h
 *
 *  Created on: Jan 9, 2024
 *      Author: flori
 */

#ifndef COMPONENTS_USERINTERFACE_INCLUDE_SEGMENT_H_
#define COMPONENTS_USERINTERFACE_INCLUDE_SEGMENT_H_

#include <led.h>
#include <sensor.h>
#include <settings.h>
#include "animation.h"

enum CurveType { LINEAR, SIGMOID, EXPONENTIAL, QUADRATIC, CUBIC, ROOT, LOGARITHMIC, PARABOLA };

class Segment {
    public:
	struct Params {
		uint16_t startIdx;
		uint16_t length;

		rgb_t colorFront;
		rgb_t colorBack;

		uint16_t noteLength = 1;

		uint16_t midiNote    = 60;
		uint8_t	 midiChannel = 0;

		bool	  sendCC  = false;
		uint16_t  ccNum	  = 0;
		uint16_t  ccMin	  = 0;
		uint16_t  ccMax	  = 127;
		CurveType ccCurve = CurveType::LINEAR;

		uint16_t  veloMin   = 0;
		uint16_t  veloMax   = 127;
		CurveType veloCurve = CurveType::LINEAR;
	};

    private:
	Params params;

	Animation animationUser;
	Animation animationAudience;

	bool active = false;

    public:
	// simple constructor for factory presets
	Segment(int start, int len, rgb_t color, int midinote = 37, int cc = 0) {
		params.startIdx	  = start;
		params.length	  = len;
		params.colorFront = color;
		params.colorBack  = color;
		params.midiNote	  = midinote;
		params.ccNum	  = cc;

		animationUser	  = Animation(Animation::HIGHLIGHT, LED::SIDE_FRONT, color, start, len);
		animationAudience = Animation(Animation::HIGHLIGHT, LED::SIDE_BACK, color, start, len);
	};

	// constructor with all parameters
	Segment(Params params_) {
		params = params_;

		animationUser	  = Animation(Animation::HIGHLIGHT, LED::SIDE_FRONT, params.colorFront, params.startIdx, params.length);
		animationAudience = Animation(Animation::HIGHLIGHT, LED::SIDE_BACK, params.colorBack, params.startIdx, params.length);
	};

	void show();

	// show segment with highlight animation
	// only used to highlight the segment from the UI
	void highlight() {
		animationUser.start(params.startIdx + params.length / 2);
		// animationAudience.start(params.startIdx + params.length / 2);
	}

	void setAudienceAnimationType(Animation::Type type) {
		animationAudience.setType(type);
	}

	bool checkHit(float pos, float force);

	rgb_t getColor() const {
		return params.colorFront;
	}

	void setColor(rgb_t color) {
		params.colorFront = color;
		params.colorBack  = color;
	}

	int getLength() const {
		return params.length;
	}

	void setLength(int length) {
		params.length = length;
	}

	int getMidiChannel() const {
		return params.midiChannel;
	}

	void setMidiChannel(int midiChannel) {
		params.midiChannel = midiChannel;
	}

	int getMidiNote() const {
		return params.midiNote;
	}

	void setMidiNote(int midiNote) {
		params.midiNote = midiNote;
	}

	int getnoteLength() const {
		return params.noteLength;
	}

	void setnoteLenght(int len) {
		params.noteLength = len;
	}

	bool getSendCC() const {
		return params.sendCC;
	}

	int getStartIdx() const {
		return params.startIdx;
	}

	void setStartIdx(int startIdx) {
		params.startIdx = startIdx;
	}

	int getCcNum() const {
		return params.ccNum;
	}

	void setCcNum(int ccNum = 0) {
		params.ccNum = ccNum;
	}

	rgb_t getColorFront() const {
		return params.colorFront;
	}

	rgb_t getColorBack() const {
		return params.colorBack;
	}

	short getVeloMin() const {
		return params.veloMin;
	}

	short getVeloMax() const {
		return params.veloMax;
	}

	CurveType getVeloCurve() const {
		return params.veloCurve;
	}

	short getCcMin() const {
		return params.ccMin;
	}

	short getCcMax() const {
		return params.ccMax;
	}

	CurveType getCcCurve() const {
		return params.ccCurve;
	}

	bool isActive() const {
		return active;
	}
	void setActive(bool active) {
		this->active = active;
	}

	Params getSegmentParams() {
		return params;
	}

	void setSegmentParams(Params params_) {
		params = params_;
		animationUser.setLedIndex(params.startIdx);
		animationUser.setLedSize(params.length);
		animationAudience.setLedIndex(params.startIdx);
		animationAudience.setLedSize(params.length);
	}
};

#endif /* COMPONENTS_USERINTERFACE_INCLUDE_SEGMENT_H_ */

// Segment(int note, int cc, int channel, int start, int len, rgb_t colorFront, rgb_t colorBack, bool linked, bool frontOff, short veloMin,
// 	short veloMax, CurveType veloCurve, int noteLength, short sendProgChange, short ccMin, short ccMax, CurveType ccCurve) :
// 	midiNote(note),
// 	ccNum(cc), midiChannel(channel), startIdx(start), length(len), colorFront(colorFront), colorBack(colorBack), linked(linked),
// 	frontOff(frontOff),//wird noch entfernt
// 	veloMin(veloMin), veloMax(veloMax), veloCurve(veloCurve), noteLength(noteLength), sendProgChange(sendProgChange),
// 	ccMin(ccMin), ccMax(ccMax), ccCurve(ccCurve){};
