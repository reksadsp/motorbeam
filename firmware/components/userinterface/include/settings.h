#pragma once

#include <freertos/FreeRTOS.h>

class Settings {
    public:
	struct Data {
		int sensitivity;
		int triggerThreshold;
		int chokeThreshold;

		int  brightnessFront;
		int  brightnessBack;
		bool sendNote;
		bool sendCC;
		bool sendProgChange;

		char	wifiSSID[64];
		char	wifiPass[32];
		char	midiName[32];
		int	midiRxChannel; // MIDI channel for receiving messages
		bool	midiRxAllChannels; // true if all channels are enabled for receiving messages
		uint8_t midiSoftThru;
	};

    private:
	static Data data;

    public:
	static void setSensitivity(int sensitivity);
	static int  getSensitivity();

	static void setTriggerThreshold(int threshold);
	static int  getTriggerThreshold();

	static void setChokeThreshold(int threshold);
	static int  getChokeThreshold();

	static void setSendNote(bool sendNote);
	static bool getSendNote();

	static void setSendCC(bool sendCC);
	static bool getSendCC();

	static void setSendProgChange(bool sendProgChange);
	static bool getSendProgChange();

	static void setBrightnessFront(int brightness);
	static int  getBrightnessFront();

	static void setBrightnessBack(int brightness);
	static int  getBrightnessBack();

	static void	   setWifiSSID(const char *ssid);
	static const char *getWifiSSID();

	static void	   setWifiPass(const char *pass);
	static const char *getWifiPass();

	static void	   setMidiName(const char *name);
	static const char *getMidiName();

	static void setMidiRxChannel(int channel);
	static int  getMidiRxChannel();

	static void setMidiRxAllChannels(bool enable);
	static bool getMidiRxAllChannels();

	static void    setMidiSoftThru(bool trs2usb, bool usb2trs, bool trs2trs);
	static uint8_t getMidiSoftThru();

	static void saveSettings();
	static void loadSettings();
	static void resetSettings();
};