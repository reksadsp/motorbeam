/*
 * midi.cpp
 *
 *  Created on: Jan 17, 2024
 *      Author: flori
 */

#include <midi.h>
#include <stdlib.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tinyusb_default_config.h"
#include "tinyusb.h"
#include "tusb.h"
#include "sdkconfig.h"
#include "uartmidi.h"
#include "config_local.h"
#include "stdio.h"

#include "settings.h"
#include "preset_handler.h"

QueueHandle_t MIDI::midiQueue = xQueueCreate(10, sizeof(int));

bool MIDI::usbMidiEnabled = false;
bool MIDI::softThru_TRS2TRS = true;
bool MIDI::softThru_TRS2USB = true;
bool MIDI::softThru_USB2TRS = false;

int  MIDI::rxChannel	 = 0; // Default MIDI receive channel
bool MIDI::rxAllChannels = true; // Default to receiving on all channels

#define TAG "MIDIbox"

static const tusb_desc_device_t s_device_desc = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0x00,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x1209,
    .idProduct = 0x0001,
    .bcdDevice = 0x0100,
    .iManufacturer = 0x00, // Set to 0 - no string
    .iProduct = 0x00,      // Set to 0 - no string
    .iSerialNumber = 0x00, // Set to 0 - no string
    .bNumConfigurations = 0x01
};

// Interface counter
enum interface_count {
#if CFG_TUD_MIDI
	ITF_NUM_MIDI = 0,
	ITF_NUM_MIDI_STREAMING,
#endif
	ITF_COUNT
};

// USB Endpoint numbers
enum usb_endpoints {
	// Available USB Endpoints: 5 IN/OUT EPs and 1 IN EP
	EP_EMPTY = 0,
#if CFG_TUD_MIDI
	EPNUM_MIDI,
#endif
};

/** TinyUSB descriptors **/
#define TUSB_DESCRIPTOR_TOTAL_LEN (TUD_CONFIG_DESC_LEN + CFG_TUD_MIDI * TUD_MIDI_DESC_LEN)

// Basic MIDI Messages
#define NOTE_OFF 0x80
#define NOTE_ON 0x90
#define MIDI_CC 0xB0
#define MIDI_PB 0xE0
#define MIDI_PC 0xC0

static const uint8_t s_midi_cfg_desc[] = {
    // Configuration descriptor
    TUD_CONFIG_DESCRIPTOR(1, 2, 0, TUSB_DESCRIPTOR_TOTAL_LEN, 0, 500),
    // MIDI descriptor  
    TUD_MIDI_DESCRIPTOR(ITF_NUM_MIDI, 0, EPNUM_MIDI, (0x80 | EPNUM_MIDI), 64),
};

/*
static const uint8_t s_midi_cfg_desc[] = {
	// Configuration number, interface count, string index, total length, attribute, power in mA
	TUD_CONFIG_DESCRIPTOR(1, ITF_COUNT, 0, TUSB_DESCRIPTOR_TOTAL_LEN, 0, 500),

	// Interface number, string index, EP Out & EP In address, EP size
	TUD_MIDI_DESCRIPTOR(ITF_NUM_MIDI, 4, EPNUM_MIDI, (0x80 | EPNUM_MIDI), 64),
};
*/

static const char *s_str_desc[] = {
	// array of pointer to string descriptors
	"", // 0: is supported language is English (0x0409) \x04\x03\x09\x04
	"afk-audio", 		// 1: Manufacturer
	"drumbeam", 		// 2: Product
	"123456", 		    // 3: Serials, should use chip ID
	"MIDI", 			// 4: MIDI
};

void MIDI::start() {

    // Create the MIDI task (lower priority, pin to core 1 to not starve IDLE on core 0)
    BaseType_t task_ret = 	xTaskCreatePinnedToCore(task_midi, "task_midi", 4096, NULL, 8, NULL, 1);
    if (task_ret != pdTRUE) {
        ESP_LOGE(TAG, "Failed to create MIDI task");
    }
}

void MIDI::receiveMessage(uint8_t *packet, uint8_t len, bool fromUSB) {
	if (len < 1) {
		ESP_LOGE(TAG, "Invalid MIDI packet length: %d", len);
		return;
	}

	if (softThru_TRS2TRS && !fromUSB) {
		uartmidi_send_message(0, packet, len);
	}

	if (softThru_TRS2USB && !fromUSB) {
		if (tud_midi_mounted() && !debugMode) {
			tud_midi_stream_write(0, packet, len);
		}
	}
	if (softThru_USB2TRS && fromUSB) {
		uartmidi_send_message(0, packet, len);
	}

	if ((packet[0] & 0xF0) == MIDI_PC) {
		// Program Change message
		int channel = packet[0] & 0x0F; // Get channel from status byte
		int progNum = packet[1]; // Program number is in the second byte

		ESP_LOGI(TAG, "Received Program Change: Channel %d, Program %d", channel, progNum);

		int bankIdx = (progNum & 0xF0) >> 4; // Get the bank index from the program number
		int progIdx = progNum & 0x0F; // Get the program index

		if (channel == rxChannel || rxAllChannels) {
			PresetHandler::setBankAndPreset(bankIdx, progIdx);
		}
	}
}

void MIDI::sendNoteOn(int note, int channel = 0, int velocity = 127) {
	uint8_t _note	 = static_cast<uint8_t>(note);
	uint8_t _channel = static_cast<uint8_t>(channel);
	uint8_t _vel	 = static_cast<uint8_t>(velocity);

	// ESP_LOGI("MIDI", "Note On vel = %d", velocity);

	static uint8_t const cable_num = 0; // MIDI jack associated with USB endpoint

	uint8_t note_on[3] = { static_cast<uint8_t>(NOTE_ON | _channel), _note, _vel };

	uartmidi_send_message(0, note_on, 3);

	if (tud_midi_mounted() && !debugMode) {
		tud_midi_stream_write(cable_num, note_on, 3);
	}
}

void MIDI::sendNoteOff(int note, int channel = 0) {
	uint8_t _note	 = static_cast<uint8_t>(note);
	uint8_t _channel = static_cast<uint8_t>(channel);

	static uint8_t const cable_num	 = 0; // MIDI jack associated with USB endpoint
	uint8_t		     note_off[3] = { static_cast<uint8_t>(NOTE_OFF | _channel), _note, 0 };
	uartmidi_send_message(0, note_off, 3);

	if (tud_midi_mounted() && !debugMode) {
		tud_midi_stream_write(cable_num, note_off, 3);
	}
}

void MIDI::sendCC(int ccNum, int val, int channel = 0) {
	uint8_t _ccNum	 = static_cast<uint8_t>(ccNum);
	uint8_t _val	 = static_cast<uint8_t>(val);
	uint8_t _channel = static_cast<uint8_t>(channel);

	static uint8_t const cable_num	= 0; // MIDI jack associated with USB endpoint
	uint8_t		     midi_cc[3] = { static_cast<uint8_t>(MIDI_CC | _channel), _ccNum, _val };
	uartmidi_send_message(0, midi_cc, 3);

	if (tud_midi_mounted() && !debugMode) {
		tud_midi_stream_write(cable_num, midi_cc, 3);
	}
}

// value range -127 to 127
void MIDI::sendPitchbend(float val, int channel) {
	int _val = static_cast<int>(val * 64) + 0x2000;

	uint8_t lsb = static_cast<uint8_t>(_val & 0x7F);
	uint8_t msb = static_cast<uint8_t>((_val >> 7) & 0x7F);
	// ESP_LOGI("MIDI", "%d, %d", msb, lsb);

	uint8_t _channel = static_cast<uint8_t>(channel);

	static uint8_t const cable_num	= 0; // MIDI jack associated with USB endpoint
	uint8_t		     midi_pb[3] = { static_cast<uint8_t>(MIDI_PB | _channel), lsb, msb };
	uartmidi_send_message(0, midi_pb, 3);

	if (tud_midi_mounted() && !debugMode) {
		tud_midi_stream_write(cable_num, midi_pb, 3);
	}
}

void uartmidi_receive_message_callback(uint8_t uartmidi_port, uint8_t midi_status, uint8_t *remaining_message, size_t len, size_t continued_sysex_pos) {
	// enable to print out debug messages
	ESP_LOGI(TAG, "receive_message CALLBACK uartmidi_port=%d, midi_status=0x%02x, len=%d, continued_sysex_pos=%d, remaining_message:", uartmidi_port,
		 midi_status, len, continued_sysex_pos);
	esp_log_buffer_hex(TAG, remaining_message, len);

	// loopback received message
	{
		// TODO: more comfortable packet creation via special APIs

		// Note: by intention we create new packets for each incoming message
		// this shows that running status is maintained, and that SysEx streams work as well

		if (midi_status == 0xf0 && continued_sysex_pos > 0) {
			uartmidi_send_message(0, remaining_message, len); // just forward
		} else {
			size_t	 loopback_packet_len = 1 + len; // includes MIDI status and remaining bytes
			uint8_t *loopback_packet     = (uint8_t *)malloc(loopback_packet_len * sizeof(uint8_t));
			if (loopback_packet == NULL) {
				// no memory...
			} else {
				loopback_packet[0] = midi_status;
				memcpy(&loopback_packet[1], remaining_message, len);

				MIDI::receiveMessage(loopback_packet, loopback_packet_len, false);

				free(loopback_packet);
			}
		}
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// This task polls for new MIDI messages
////////////////////////////////////////////////////////////////////////////////////////////////////
void MIDI::task_midi(void *pvParameters) {
	printf("===================================================\n");
	printf("Starting MIDI task\n");
	printf("===================================================\n");

	ESP_LOGI("MIDI", "Init uart midi");
	uartmidi_init((void *)uartmidi_receive_message_callback);

	// we use uartmidi_port 0 with standard baudrate in this demo
	// this UART is connected to TX pin 17, RX pin 16
	// see also components/uartmidi/uartmidi.c

	ESP_LOGI("MIDI", "enable uart port");
	uartmidi_enable_port(0, 31250);
	uint8_t packet[4];
	bool	read = false;

	if (!debugMode && usbMidiEnabled) {
		printf("USB initialization\n");

		for (size_t i = 0; i < sizeof(s_str_desc) / sizeof(s_str_desc[0]); ++i) {
		printf("MIDI descriptor [%zu]: %s\n", i, s_str_desc[i]);
		}
		
		tinyusb_config_t tusb_cfg = TINYUSB_DEFAULT_CONFIG();

		printf("ITF_COUNT: %d\n", ITF_COUNT);
		printf("EPNUM_MIDI: %d\n", EPNUM_MIDI);
		printf("TUSB_DESCRIPTOR_TOTAL_LEN: %d\n", TUSB_DESCRIPTOR_TOTAL_LEN);
		tusb_cfg.descriptor.device = &s_device_desc;
		tusb_cfg.descriptor.string = s_str_desc;
		tusb_cfg.descriptor.full_speed_config = s_midi_cfg_desc;
		
		esp_err_t ret = tinyusb_driver_install(&tusb_cfg);
		printf("TinyUSB install ret: %s\n", esp_err_to_name(ret));
		if (ret != ESP_OK) {
			ESP_LOGE("USB", "TinyUSB install failed: %s", esp_err_to_name(ret));
			return;
		}
		ESP_LOGI("USB", "USB initialization DONE");
	}

	ESP_LOGI("MIDI", "run midi loop");
	while (1) {
		vTaskDelay(pdMS_TO_TICKS(1 / portTICK_PERIOD_MS));
		uartmidi_tick();
		if (MIDI::usbMidiEnabled) {
			while (tud_midi_available()) {
				read = tud_midi_packet_read(packet);
				if (read) {
					ESP_LOGI(TAG, "Read - Time (ms since boot): %lld, Data: %02hhX %02hhX %02hhX %02hhX", esp_timer_get_time(), packet[0],
						packet[1], packet[2], packet[3]);
				MIDI::receiveMessage(&packet[1], 3, true);
				}
			}
		}
	}
}
