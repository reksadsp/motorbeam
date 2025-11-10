#include "settings.h"
#include "flash.h"
#include <cstring> // For strcpy and memset
#include <esp_log.h>
#include <config_local.h>
#include <sensor.h>
#include <trigger.h>
#include <midi.h>

#define DEFAULT_SENSITIVITY 25
#define DEFAULT_TRIGGER_THRESHOLD 125
#define DEFAULT_BRIGHTNESS_FRONT 30
#define DEFAULT_BRIGHTNESS_BACK 30
#define DEFAULT_SEND_NOTE true
#define DEFAULT_SEND_CC true
#define DEFAULT_WIFI_SSID WIFI_DEFAULT_NAME
#define DEFAULT_WIFI_PASS WIFI_DEFAULT_PASS
#define DEFAULT_MIDI_NAME MIDI_DEFAULT_NAME
#define DEFAULT_SEND_PROGCHANGE true

const char *TAG = "Settings";

Settings::Data Settings::data = {
	.sensitivity	  = DEFAULT_SENSITIVITY,
	.triggerThreshold = DEFAULT_TRIGGER_THRESHOLD,
	.chokeThreshold	  = 0, // Default touch threshold, can be set later

	.brightnessFront = DEFAULT_BRIGHTNESS_FRONT,
	.brightnessBack	 = DEFAULT_BRIGHTNESS_BACK,

	.sendNote	= DEFAULT_SEND_NOTE,
	.sendCC		= DEFAULT_SEND_CC,
	.sendProgChange = DEFAULT_SEND_PROGCHANGE,

	.wifiSSID	   = DEFAULT_WIFI_SSID,
	.wifiPass	   = DEFAULT_WIFI_PASS,
	.midiName	   = DEFAULT_MIDI_NAME,
	.midiRxChannel	   = 0, // Default MIDI receive channel
	.midiRxAllChannels = true, // Default to receiving on all channels
	.midiSoftThru	   = 0b00000101, // Default: TRS to USB and TRS to TRS enabled
};

// Send Note
void Settings::setSendNote(bool value) {
	data.sendNote = value;
}
bool Settings::getSendNote() {
	return data.sendNote;
}
// Send CC
void Settings::setSendCC(bool value) {
	data.sendCC = value;
}
bool Settings::getSendCC() {
	return data.sendCC;
}

// Send Program Change
void Settings::setSendProgChange(bool value) {
	data.sendProgChange = value;
}
bool Settings::getSendProgChange() {
	return data.sendProgChange;
}

// Sensitivity
void Settings::setSensitivity(int value) {
	data.sensitivity = value;
	interface::Sensor::setThreshold(data.sensitivity);
	interface::Tracker::setThreshold(data.sensitivity * 40); // TODO: magic number, should be set in tracker.cpp
}

int Settings::getSensitivity() {
	return data.sensitivity;
}

void Settings::setTriggerThreshold(int value) {
	data.triggerThreshold = value;
	interface::Trigger::setThreshold(value);
}
int Settings::getTriggerThreshold() {
	return data.triggerThreshold;
}

// Choke Threshold
void Settings::setChokeThreshold(int value) {
	data.chokeThreshold = value;
	interface::Sensor::setChokeThreshold(value);
}
int Settings::getChokeThreshold() {
	return data.chokeThreshold;
}

// Brightness Front
void Settings::setBrightnessFront(int value) {
	data.brightnessFront = value;
}

int Settings::getBrightnessFront() {
	return data.brightnessFront;
}

// Brightness Back
void Settings::setBrightnessBack(int value) {
	data.brightnessBack = value;
}

int Settings::getBrightnessBack() {
	return data.brightnessBack;
}

// WiFi SSID
void Settings::setWifiSSID(const char *ssid) {
	strncpy(data.wifiSSID, ssid, sizeof(data.wifiSSID) - 1);
	data.wifiSSID[sizeof(data.wifiSSID) - 1] = '\0'; // Ensure null-termination
}

const char *Settings::getWifiSSID() {
	return data.wifiSSID;
}

// WiFi Password
void Settings::setWifiPass(const char *pass) {
	strncpy(data.wifiPass, pass, sizeof(data.wifiPass) - 1);
	data.wifiPass[sizeof(data.wifiPass) - 1] = '\0'; // Ensure null-termination
}

const char *Settings::getWifiPass() {
	return data.wifiPass;
}

// MIDI Name
void Settings::setMidiName(const char *name) {
	strncpy(data.midiName, name, sizeof(data.midiName) - 1);
	data.midiName[sizeof(data.midiName) - 1] = '\0'; // Ensure null-termination
}

const char *Settings::getMidiName() {
	ESP_LOGD(TAG, "getting midi name: %s", data.midiName);
	return data.midiName;
}

// MIDI Receive Channel
void Settings::setMidiRxChannel(int channel) {
	if (channel < 0 || channel > 16) {
		ESP_LOGE(TAG, "Invalid MIDI receive channel: %d. Must be between 0 and 16.", channel);
		return;
	}
	if (channel == 16) {
		data.midiRxAllChannels = true; // 16 means all channels
	} else {
		data.midiRxAllChannels = false;
	}
	data.midiRxChannel = channel;
	ESP_LOGD(TAG, "MIDI receive channel set to: %d", channel);
	MIDI::setRxChannel(channel);
}

int Settings::getMidiRxChannel() {
	return data.midiRxChannel;
}

// MIDI Receive All Channels
void Settings::setMidiRxAllChannels(bool enable) {
	data.midiRxAllChannels = enable;
	ESP_LOGD(TAG, "MIDI receive all channels set to: %s", enable ? "true" : "false");
	MIDI::setRxAllChannels(enable);
}

bool Settings::getMidiRxAllChannels() {
	return data.midiRxAllChannels;
}

// MIDI Soft Thru
void Settings::setMidiSoftThru(bool trs2usb, bool usb2trs, bool trs2trs) {
	data.midiSoftThru = 0b00000000; // Reset
	if (trs2usb) {
		data.midiSoftThru |= 0b00000001; // Set bit 0 for TRS to USB
	}
	if (usb2trs) {
		data.midiSoftThru |= 0b00000010; // Set bit 1 for USB to TRS
	}
	if (trs2trs) {
		data.midiSoftThru |= 0b00000100; // Set bit 2 for TRS to TRS
	}
	ESP_LOGD(TAG, "MIDI Soft Thru set to: %02X", data.midiSoftThru);
	MIDI::setSoftThru_TRS2USB(trs2usb);
	MIDI::setSoftThru_USB2TRS(usb2trs);
	MIDI::setSoftThru_TRS2TRS(trs2trs);
}

uint8_t Settings::getMidiSoftThru() {
	return data.midiSoftThru;
}

// Save settings (stub)
void Settings::saveSettings() {
	hardware::Flash::saveSettings(&data);
}

// Load settings (stub)
void Settings::loadSettings() {
	hardware::Flash::recallSettings(&data);
	interface::Sensor::setThreshold(data.sensitivity);
	interface::Tracker::setThreshold(data.sensitivity * 40);
	interface::Trigger::setThreshold(data.triggerThreshold);
	interface::Sensor::setChokeThreshold(data.chokeThreshold);
	MIDI::setRxChannel(data.midiRxChannel);
	MIDI::setRxAllChannels(data.midiRxAllChannels);
	MIDI::setSoftThru_TRS2USB(data.midiSoftThru & 0b00000001);
	MIDI::setSoftThru_USB2TRS(data.midiSoftThru & 0b00000010);
	MIDI::setSoftThru_TRS2TRS(data.midiSoftThru & 0b00000100);
}

// Reset settings
void Settings::resetSettings() {
	data.sensitivity      = DEFAULT_SENSITIVITY;
	data.brightnessFront  = DEFAULT_BRIGHTNESS_FRONT;
	data.brightnessBack   = DEFAULT_BRIGHTNESS_BACK;
	data.triggerThreshold = DEFAULT_TRIGGER_THRESHOLD;
	strncpy(data.wifiSSID, DEFAULT_WIFI_SSID, sizeof(data.wifiSSID) - 1);
	data.wifiSSID[sizeof(data.wifiSSID) - 1] = '\0';

	strncpy(data.wifiPass, DEFAULT_WIFI_PASS, sizeof(data.wifiPass) - 1);
	data.wifiPass[sizeof(data.wifiPass) - 1] = '\0';

	strncpy(data.midiName, DEFAULT_MIDI_NAME, sizeof(data.midiName) - 1);
	data.midiName[sizeof(data.midiName) - 1] = '\0';
	data.sendProgChange			 = DEFAULT_SEND_PROGCHANGE;

	saveSettings();
}