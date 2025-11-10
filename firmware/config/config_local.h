#pragma once

// local config header, plase do not add this file to your git commits

// 0 for normal wifi mode, 1 for wifi debug mode
#define USB_DEBUG 0

#define SSID_DEBUG "Vodafone-D7EB"

#define PASS_DEBUG "gpUDPG3ecbLAmQJC"

#define AP_IP_DEBUG "192.168.4.1" //noch keine verbindung in constants.ts also bitte manuell einfügen!

// comment out to deactivate usb midi (f.e. to use usb-jtag)
// #define USB_MIDI_ACTIVE 1

#define AUDIO_DEVICE_NAME "drumbeam"

#define MIDI_DEVICE_NAME "drumbeam"
#define MIDI_DEFAULT_NAME "drumbeam"

#define WIFI_DEVICE_NAME "drumbeam_v1.7"
#define WIFI_DEFAULT_NAME "drumbeam_v1.7"
#define WIFI_DEFAULT_PASS "123456789"

extern bool debugMode;
