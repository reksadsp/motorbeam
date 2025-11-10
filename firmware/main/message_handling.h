#pragma once

#include <span>
#include <cstdint>
#include <segment.h>
#include <vector>
#include "http_server.h"
#include <esp_http_server.h>
#include "all_generated.h"

class MessageHandler {
    private:
	// Removed unused static member
	//static std::vector<Segment> segmentVec;
	
	// Declaration for the preset update helper function
	static void apply_full_preset_update(int bankIndex, int presetIndex, const fbPreset* presetMessage);
	
	// Declaration for the UI notification helper function
	static void notify_ui_preset_changed();

    public:
	static void handle_flatbuffer_message(std::span<uint8_t> payload);

	static void pack_preset_flatbuffer(std::vector<Segment> segments_vector, uint8_t **buf, size_t *size);

	static void handle_string_message(char *, httpd_handle_t hd, int fd);
	static void rgb_to_hex_string(const rgb_t &color, char *hexString);

	static void send_preset_and_bank_select(uint8_t presetIndex, uint8_t bankIndex);

	static void send_hit_response(uint8_t segmentIndex);

	static void pack_settings_flatbuffer(uint8_t **buf, size_t *size);
};