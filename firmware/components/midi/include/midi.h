/*
 * midi.h
 *
 *  Created on: Jan 17, 2024
 *      Author: flori
 */

#ifndef COMPONENTS_MIDI_INCLUDE_MIDI_H_
#define COMPONENTS_MIDI_INCLUDE_MIDI_H_

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

class MIDI {
    private:
	static bool softThru_TRS2USB;
	static bool softThru_USB2TRS;
	static bool softThru_TRS2TRS;

	static int  rxChannel; // MIDI channel for receiving messages
	static bool rxAllChannels; // true if all channels are enabled for receiving messages

	static void task_midi(void *pvParameters);

    public:
	static QueueHandle_t midiQueue;

	static void usb_init();
	static bool usbMidiEnabled;
	static void start();
	static void stop();
	static void sendNoteOn(int note, int channel, int velocity);
	static void sendNoteOff(int note, int channel);
	static void sendCC(int ccNum, int val, int channel);
	static void sendPitchbend(float val, int channel);

	static void receiveMessage(uint8_t *packet, uint8_t len, bool fromUSB);

	static void setSoftThru_TRS2USB(bool enable) {
		softThru_TRS2USB = enable;
	}
	static void setSoftThru_USB2TRS(bool enable) {
		softThru_USB2TRS = enable;
	}
	static void setSoftThru_TRS2TRS(bool enable) {
		softThru_TRS2TRS = enable;
	}

	static void setRxChannel(int channel) {
		rxChannel = channel;
	}
	static void setRxAllChannels(bool enable) {
		rxAllChannels = enable;
	}
};

#endif /* COMPONENTS_MIDI_INCLUDE_MIDI_H_ */
