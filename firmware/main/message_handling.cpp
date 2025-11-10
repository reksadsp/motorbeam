#include "message_handling.h"
#include <segment.h>
#include <preset.h>
#include <ui.h>
#include <preset_handler.h>
#include <esp_log.h>
#include <led.h>
#include <flatbuffers/flatbuffers.h>
#include <all_generated.h>
#include "http_server.h"
#include <esp_http_server.h>
#include <flash.h>
#include <preset_handler.h>
#include "websocket.h"
#include "settings.h"
#include "animation.h"

static const char *TAG = "fb_message_handling";

// XXX the handlers in her could / should be changed to async handlers
void MessageHandler::handle_string_message(char *message, httpd_handle_t hd, int fd) {
	ESP_LOGI(TAG, "Received string message: %s", message);

	if (strcmp(message, "ping") == 0) {
		const char *payload = "pong";
		esp_err_t   err	    = sendStringData(hd, fd, payload);
		if (err != ESP_OK) {
			ESP_LOGE("WS_SEND", "Failed to send pong: %s", esp_err_to_name(err));
		}
		ESP_LOGI("WS_SEND", "Pong sent successfully");
		return;
	}

	if (strcmp(message, "getSelectedPresetAndBank") == 0) {
		ESP_LOGI(TAG, "Sending selected preset and bank message");
		send_preset_and_bank_select(PresetHandler::getPresetIdx(), PresetHandler::getBankIdx());
		return;
	}

	if (strcmp(message, "presetRequest") == 0) {
		ESP_LOGI(TAG, "Sending preset request");
		uint8_t *flatbuffer_data = nullptr;
		size_t   flatbuffer_size = 0;

		pack_preset_flatbuffer(PresetHandler::getCurrentPreset()->segments, &flatbuffer_data, &flatbuffer_size);

		esp_err_t err = sendBinaryData(hd, fd, flatbuffer_data, flatbuffer_size);
		if (err != ESP_OK) {
			ESP_LOGE("WS_SEND", "Failed to send FlatBuffer message: %s", esp_err_to_name(err));
		}
		ESP_LOGI("WS_SEND", "FlatBuffer message sent successfully");
		return;
	}

	if (strcmp(message, "resetRequest") == 0) {
		ESP_LOGI(TAG, "Erasing FLASH");

		hardware::Flash::erasePresetStorage();

		ESP_LOGI(TAG, "FLASH CLEARED");
		return;
	}

	if (strcmp(message, "saveCurrentPreset") == 0) {
		ESP_LOGI(TAG, "Saving current preset");
		PresetHandler::getCurrentPreset()->save();
		Settings::saveSettings();
		return;
	}

	if (strcmp(message, "getSettings") == 0) {
		ESP_LOGD(TAG, "Sending settings");
		uint8_t *flatbuffer_data;
		size_t	 flatbuffer_size;

		pack_settings_flatbuffer(&flatbuffer_data, &flatbuffer_size);

		// handle_flatbuffer_message(std::span<uint8_t>(flatbuffer_data, flatbuffer_size));
		esp_err_t err = sendBinaryData(hd, fd, flatbuffer_data, flatbuffer_size);
		if (err != ESP_OK) {
			ESP_LOGE("WS_SEND", "Failed to send FlatBuffer message: %s", esp_err_to_name(err));
		}
		ESP_LOGI("WS_SEND", "FlatBuffer message sent successfully");
		return;
	}

	if (strcmp(message, "getAllPresets") == 0) {
		ESP_LOGI(TAG, "Sending all presets");

		// Store current bank and preset indices (commented out since not used)
		// int currentBank   = PresetHandler::getBankIdx();
		// int currentPreset = PresetHandler::getPresetIdx();
		ESP_LOGD(TAG, "parsing bank");
		// Iterate through all banks and presets
		flatbuffers::FlatBufferBuilder		builder(1024 * 4);
		std::vector<flatbuffers::Offset<Bank> > banks;

		for (int i = 0; i < PresetHandler::numBanks; i++) {
			std::vector<flatbuffers::Offset<fbPreset> > presets_in_bank;

			for (int j = 0; j < PresetHandler::numPresetsPerBank; j++) {
				Preset *preset = PresetHandler::getPreset(i, j);
				if (preset) {
					// Create fbPreset for each preset
					std::vector<flatbuffers::Offset<fbSegment> > segments;

					// Pack each segment in the preset
					for (auto &segment : preset->segments) {
						char colorFrontHex[8];
						char colorBackHex[8];
						rgb_to_hex_string(segment.getColorFront(), colorFrontHex);
						rgb_to_hex_string(segment.getColorBack(), colorBackHex);

						builder.CreateString(colorFrontHex); // fake aufruf
						auto colorFront = builder.CreateString(colorFrontHex);
						auto colorBack	= builder.CreateString(colorBackHex);

						auto fbSegment = CreatefbSegment(builder, segment.getMidiNote(), segment.getCcNum(), segment.getMidiChannel(),
										 segment.getSendCC(), segment.getStartIdx(), segment.getLength(), colorFront,
										 colorBack, segment.getVeloMin(), segment.getVeloMax(), segment.getVeloCurve(),
										 segment.getnoteLength(), segment.getCcMin(), segment.getCcMax(),
										 segment.getCcCurve());

						segments.push_back(fbSegment);
						ESP_LOGD(TAG, "parsing segment:");
					}

					auto fbSegments = builder.CreateVector(segments);
					char chokecolor_hex[8];
					rgb_to_hex_string(preset->getChokeColor(), chokecolor_hex);
					auto chokecolor = builder.CreateString(chokecolor_hex);

					// Use the current implementation of CreatefbPreset based on pack_preset_flatbuffer
					auto fbPreset = CreatefbPreset(builder, segments.size(), preset->isChokeActive(), preset->getChokeNote(),
								       preset->getChokeCC(), preset->getChokeChannel(), preset->isSendChokeNote(),
								       preset->isSendChokePB(), preset->isSendChokeCC(), chokecolor, fbSegments,
								       0, //spacing
								       builder.CreateString(preset->getName()),
								       0, //root
								       builder.CreateString("none"), preset->getSendTrigger(), preset->getTriggerNote(),
								       preset->getTriggerChannel(), static_cast<int>(preset->getAnimationType()));

					presets_in_bank.push_back(fbPreset);
					// ESP_LOGD(TAG, "trigch: %d", preset->getTriggerChannel());
					ESP_LOGD(TAG, "parsing preset: %d", j);
				}
			}

			// Create a Bank object for each bank
			auto presets_vector = builder.CreateVector(presets_in_bank);

			// According to the schema, Bank only takes presets vector
			auto bank = CreateBank(builder, presets_vector);
			banks.push_back(bank);
			ESP_LOGD(TAG, "parsing bank: %d", i);
		}
		ESP_LOGI(TAG, "Banks: %d", banks.size());

		auto banksVector = builder.CreateVector(banks);
		ESP_LOGI(TAG, "Number of banks in vector before creating BankResponse: %d", banks.size());
		auto bankResponse = CreateBankResponse(builder, banksVector);
		auto message	  = CreateMessage(builder, AnyMessage::AnyMessage_BankResponse, bankResponse.Union());
		builder.Finish(message);

		// Send the flatbuffer
		uint8_t *buffer = builder.GetBufferPointer();
		size_t	 size	= builder.GetSize();
		ESP_LOGI(TAG, "Final flatbuffer size: %d bytes", size);

		esp_err_t err = sendBinaryData(hd, fd, buffer, size);
		if (err != ESP_OK) {
			ESP_LOGE(TAG, "Failed to send banks data: %s", esp_err_to_name(err));
		} else {
			ESP_LOGI(TAG, "Successfully sent all banks data");
		}
		return;
	}
}

void MessageHandler::send_preset_and_bank_select(uint8_t presetIndex, uint8_t bankIndex) {
	ESP_LOGI(TAG, "Sending preset and bank select");

	flatbuffers::FlatBufferBuilder builder;
	auto presetAndBankSelectOffset = builder.CreateStruct(PresetAndBankSelect(static_cast<int16_t>(presetIndex), static_cast<int16_t>(bankIndex)));
	auto message		       = CreateMessage(builder, AnyMessage::AnyMessage_PresetAndBankSelect, presetAndBankSelectOffset.Union());
	builder.Finish(message);

	uint8_t *buffer = builder.GetBufferPointer();
	size_t	 size	= builder.GetSize();

	esp_err_t err = wss_server_send_binary(buffer, size);
	if (err != ESP_OK) {
		ESP_LOGE(TAG, "Failed to send preset and bank select message");
	}
}

// Helper function to notify the UI task that the preset has changed
void MessageHandler::notify_ui_preset_changed() {
    // QueueHandle_t configQueue = UI::getConfigQueueHandle();  // Unused variable removed
    // Consider using configQueue here if needed, or remove the line completely
}

// Helper function to parse an fbPreset message and update the specified preset in PresetHandler
void MessageHandler::apply_full_preset_update(int bankIndex, int presetIndex, const fbPreset *presetMessage) {
	ESP_LOGI(TAG, "Applying full preset update to Bank %d, Preset %d", bankIndex, presetIndex);

	Preset *targetPreset = PresetHandler::getPreset(bankIndex, presetIndex);
	if (!targetPreset) {
		ESP_LOGE(TAG, "Cannot apply preset update, target preset (Bank: %d, Preset: %d) is null or indices invalid.", bankIndex, presetIndex);
		return;
	}

	auto seg = presetMessage->fbsegments();
	if (!seg) {
		ESP_LOGE(TAG, "Preset message has no segments");
		return;
	}
	int numSegments = seg->size();
	ESP_LOGI(TAG, "Number of segments: %d", numSegments);

	std::vector<Segment> localSegmentVec;
	localSegmentVec.reserve(numSegments); // Pre-allocate memory

	rgb_t colorFront, colorBack;
	int   r, g, b;

	for (int i = 0; i < numSegments; i++) {
		auto currentSegment = seg->Get(i);
		if (!currentSegment)
			continue; // Skip null segments if any

		const char *colorFrontStr = currentSegment->col_front() ? currentSegment->col_front()->c_str() : "#000000";
		const char *colorBackStr  = currentSegment->col_back() ? currentSegment->col_back()->c_str() : "#000000";

		const char *hexcolor = &colorFrontStr[1]; // Skip '#'
		sscanf(hexcolor, "%02x%02x%02x", &r, &g, &b);
		colorFront = rgb_from_values(r, g, b);

		const char *hexcolor_back = &colorBackStr[1]; // Skip '#'
		sscanf(hexcolor_back, "%02x%02x%02x", &r, &g, &b);
		colorBack = rgb_from_values(r, g, b);

		Segment::Params params;
		// Fill params with data from the current segment
		params.startIdx	   = currentSegment->startIdx();
		params.length	   = currentSegment->width();
		params.colorFront  = colorFront;
		params.colorBack   = colorBack;
		params.midiNote	   = currentSegment->note();
		params.midiChannel = currentSegment->ch();
		params.sendCC	   = currentSegment->sendcc();
		params.ccNum	   = currentSegment->cc();
		params.ccMin	   = currentSegment->cc_min();
		params.ccMax	   = currentSegment->cc_max();
		params.ccCurve	   = static_cast<CurveType>(currentSegment->cc_curve());
		params.veloMin	   = currentSegment->velo_min();
		params.veloMax	   = currentSegment->velo_max();
		params.veloCurve   = static_cast<CurveType>(currentSegment->velo_curve());
		params.noteLength  = currentSegment->noteLength();

		localSegmentVec.emplace_back(params);
	}

	const char *chokeColrStr = presetMessage->chokecolor() ? presetMessage->chokecolor()->c_str() : "#000000";
	const char *hexChokeColr = &chokeColrStr[1]; // Skip '#'
	sscanf(hexChokeColr, "%02x%02x%02x", &r, &g, &b);
	rgb_t chokecolor = rgb_from_values(r, g, b);

	Preset::Params params;

	params.numSegments = numSegments;

	params.triggerActive  = presetMessage->trigactive();
	params.triggerChannel = presetMessage->trigch();
	params.triggerNote    = presetMessage->trignote();

	params.chokeActive  = presetMessage->chokeactive();
	params.chokeNote    = presetMessage->chokenote();
	params.chokeCC	    = presetMessage->chokecc();
	params.chokeChannel = presetMessage->chokech();

	params.sendChokeCC   = presetMessage->sendchokecc();
	params.sendChokeNote = presetMessage->sendchokenote();
	params.sendChokePB   = presetMessage->sendchokepb();

	params.chokeColor    = chokecolor;
	params.animationType = static_cast<Animation::Type>(presetMessage->animation());

	targetPreset->segments = std::move(localSegmentVec);
	targetPreset->setParams(params);
	targetPreset->setName(presetMessage->name()->c_str());

	ESP_LOGE(TAG, "Finished applying full preset update.");
	ESP_LOGI(TAG, "Preset Name: %s", targetPreset->getName());
	ESP_LOGI(TAG, "Preset Scale: %s", targetPreset->getScale());
	ESP_LOGE(TAG, "Preset Animation Type: %d", static_cast<int>(targetPreset->getAnimationType()));
}

void MessageHandler::handle_flatbuffer_message(std::span<uint8_t> payload) {
	ESP_LOGD(TAG, "Received websocket message size %u", payload.size());

	flatbuffers::Verifier verifier(payload.data(), payload.size());
	if (!VerifyMessageBuffer(verifier)) {
		ESP_LOGE(TAG, "Invalid Flatbuffer message received");
		return;
	}

	auto message = GetMessage(payload.data());

	if (!message->content()) {
		ESP_LOGE(TAG, "Invalid message content");
		return;
	}

	AnyMessage message_type = message->content_type();

	switch (message_type) {
	case AnyMessage::AnyMessage_UpdatePreset: {
		auto updatePreset = message->content_as_UpdatePreset();
		ESP_LOGI(TAG, "Received UpdatePreset message");
		ESP_LOGI(TAG, "Preset Index: %d", updatePreset->presetIndex());
		ESP_LOGI(TAG, "Bank Index: %d", updatePreset->bankIndex());

		// Get the nested preset data
		const fbPreset *nestedPreset = updatePreset->preset();
		if (nestedPreset) {
			// Apply the full preset data from the nested message to the specified indices
			apply_full_preset_update(updatePreset->bankIndex(), updatePreset->presetIndex(), nestedPreset);
			// Notify UI about the change
			notify_ui_preset_changed();
		} else {
			ESP_LOGE(TAG, "UpdatePreset message received without nested preset data.");
		}
		break;
	}
	case AnyMessage::AnyMessage_fbPreset: {
		auto presetMessage = message->content_as_fbPreset();
		ESP_LOGI(TAG, "Received Preset message (targeting current preset)");
		// Apply the full preset data from the message to the *current* preset
		int currentBank	     = PresetHandler::getBankIdx();
		int currentPresetIdx = PresetHandler::getPresetIdx();
		apply_full_preset_update(currentBank, currentPresetIdx, presetMessage);
		// Notify UI about the change
		notify_ui_preset_changed();
		break;
	}
	case AnyMessage::AnyMessage_SaveRequest: {
		ESP_LOGI(TAG, "Request to save");
		PresetHandler::getCurrentPreset()->save();
		Settings::saveSettings();
		break;
	}
	case AnyMessage::AnyMessage_GlobalSettings: {
		auto GlobalSettingsMessage = message->content_as_GlobalSettings();
		ESP_LOGI(TAG, "Received GlobalSettings message");
		ESP_LOGI(TAG, "sensitivity: %d", GlobalSettingsMessage->sensitivity());
		ESP_LOGI(TAG, "brightness front: %d", GlobalSettingsMessage->brightnessfront());
		ESP_LOGI(TAG, "brightness back: %d", GlobalSettingsMessage->brightnessback());
		ESP_LOGI(TAG, "send note: %d", GlobalSettingsMessage->sendnote());

		ESP_LOGI(TAG, "wifi name: %s", GlobalSettingsMessage->wifiname() ? GlobalSettingsMessage->wifiname()->c_str() : "N/A");
		ESP_LOGI(TAG, "wifi pass: %s", GlobalSettingsMessage->wifipass() ? GlobalSettingsMessage->wifipass()->c_str() : "N/A");
		ESP_LOGI(TAG, "midi name: %s", GlobalSettingsMessage->midiname() ? GlobalSettingsMessage->midiname()->c_str() : "N/A");
		ESP_LOGI(TAG, "trig threshold: %d", GlobalSettingsMessage->trigthreshold());
		ESP_LOGI(TAG, "receive prog change: %d", GlobalSettingsMessage->receiveprogchange());
		ESP_LOGI(TAG, "usbtotrs: %d", GlobalSettingsMessage->usbtotrs());
		ESP_LOGI(TAG, "trstousb: %d", GlobalSettingsMessage->trstousb());
		ESP_LOGI(TAG, "trstotrs: %d", GlobalSettingsMessage->trstotrs());

		Settings::setSensitivity(GlobalSettingsMessage->sensitivity());
		Settings::setBrightnessFront(GlobalSettingsMessage->brightnessfront());
		Settings::setBrightnessBack(GlobalSettingsMessage->brightnessback());
		Settings::setSendNote(GlobalSettingsMessage->sendnote());

		if (GlobalSettingsMessage->wifiname())
			Settings::setWifiSSID(GlobalSettingsMessage->wifiname()->c_str());

		if (GlobalSettingsMessage->wifipass())
			Settings::setWifiPass(GlobalSettingsMessage->wifipass()->c_str());

		if (GlobalSettingsMessage->midiname())
			Settings::setMidiName(GlobalSettingsMessage->midiname()->c_str());

		Settings::setTriggerThreshold(GlobalSettingsMessage->trigthreshold());
		Settings::setSendProgChange(GlobalSettingsMessage->receiveprogchange());
		Settings::setMidiSoftThru(GlobalSettingsMessage->trstousb(), GlobalSettingsMessage->usbtotrs(), GlobalSettingsMessage->trstotrs());
		Settings::setMidiRxChannel(GlobalSettingsMessage->progchangech());
		Settings::setChokeThreshold(GlobalSettingsMessage->chokethreshold());

		Settings::saveSettings(); // Save the settings to persistent storage
		// Potentially notify UI about settings change too? Depends on requirements.
		break;
	}
	case AnyMessage::AnyMessage_PresetAndBankSelect: {
		auto presetAndBankSelect = message->content_as_PresetAndBankSelect();
		ESP_LOGI(TAG, "Received Preset and Bank Select message");
		ESP_LOGI(TAG, "Bank Index: %d", presetAndBankSelect->bankIndex());
		ESP_LOGI(TAG, "Preset Index: %d", presetAndBankSelect->presetIndex());
		ESP_LOGI("Preset Handler", "Setting bank and preset to %d and %d", presetAndBankSelect->bankIndex(), presetAndBankSelect->presetIndex());
		PresetHandler::setBankAndPreset(presetAndBankSelect->bankIndex(), presetAndBankSelect->presetIndex());
		ESP_LOGI("Preset Handler", "After setting bank ID = %d", PresetHandler::getBankIdx());
		ESP_LOGI("Preset Handler", "After setting preset ID = %d", PresetHandler::getPresetIdx());
		// Notify UI about the change
		notify_ui_preset_changed();
		break;
	}
	case AnyMessage::AnyMessage_saveIndividualPreset: {
		auto saveIndividual = message->content_as_saveIndividualPreset();
		if (!saveIndividual) {
			ESP_LOGE(TAG, "Invalid saveIndividualPreset message received");
			break;
		}
		int bankIndex	= saveIndividual->bankIndex();
		int presetIndex = saveIndividual->presetIndex();
		ESP_LOGI(TAG, "Request to save individual preset: Bank %d, Preset %d", bankIndex, presetIndex);
		Preset *presetToSave = PresetHandler::getPreset(bankIndex, presetIndex);
		if (presetToSave) {
			presetToSave->save();
			ESP_LOGI(TAG, "Preset %d in Bank %d saved.", presetIndex, bankIndex);
		} else {
			ESP_LOGE(TAG, "Failed to get preset for saving: Bank %d, Preset %d", bankIndex, presetIndex);
		}
		break;
	}
	case AnyMessage::AnyMessage_saveAllPresets: {
		ESP_LOGI(TAG, "Request to save all presets");
		for (int i = 0; i < PresetHandler::numBanks; ++i) {
			for (int j = 0; j < PresetHandler::numPresetsPerBank; ++j) {
				Preset *presetToSave = PresetHandler::getPreset(i, j);
				if (presetToSave) {
					presetToSave->save();

					ESP_LOGD(TAG, "Saved Bank %d, Preset %d", i, j);
				}
			}
		}
		Settings::saveSettings(); // Save global settings as well
		ESP_LOGI(TAG, "All presets and settings saved.");
		break;
	}

	default:
		ESP_LOGW(TAG, "Received unhandled Flatbuffer message type: %d", static_cast<int>(message_type));
		break;
	}
}

void MessageHandler::rgb_to_hex_string(const rgb_t &color, char *hexString) {
	std::sprintf(hexString, "#%02x%02x%02x", color.r, color.g, color.b);
}

void MessageHandler::pack_settings_flatbuffer(uint8_t **buf, size_t *size) {
	ESP_LOGD(TAG, "Creating settings flatbuffer");

	flatbuffers::FlatBufferBuilder builder;

	builder.CreateString(Settings::getWifiSSID()); //fake aufruf
	auto	wifiname     = builder.CreateString(Settings::getWifiSSID());
	auto	wifipass     = builder.CreateString(Settings::getWifiPass());
	auto	midiname     = builder.CreateString(Settings::getMidiName());
	uint8_t midiSoftThru = Settings::getMidiSoftThru();
	bool	trstousb     = static_cast<bool>(midiSoftThru & 0x01);
	bool	usbtotrs     = static_cast<bool>(midiSoftThru & 0x02);
	bool	trstotrs     = static_cast<bool>(midiSoftThru & 0x04);

	auto globalSettings = CreateGlobalSettings(builder, Settings::getSensitivity(), Settings::getBrightnessFront(), Settings::getBrightnessBack(),
						   Settings::getSendNote(), wifiname, wifipass, midiname, Settings::getTriggerThreshold(),
						   Settings::getSendProgChange(), usbtotrs, trstousb, trstotrs, Settings::getMidiRxChannel(),
						   Settings::getChokeThreshold());

	auto message = CreateMessage(builder, AnyMessage::AnyMessage_GlobalSettings, globalSettings.Union());

	builder.Finish(message);

	*buf  = builder.GetBufferPointer();
	*size = builder.GetSize();
}

void MessageHandler::pack_preset_flatbuffer(std::vector<Segment> segments_vector, uint8_t **buf, size_t *size) {
	ESP_LOGD(TAG, "Creating preset flatbuffer");

	flatbuffers::FlatBufferBuilder builder;

	std::vector<flatbuffers::Offset<fbSegment> > segments;

	for (auto &segment : segments_vector) {
		char colorFrontHex[8];
		rgb_to_hex_string(segment.getColorFront(), colorFrontHex);
		char colorBackHex[8];
		rgb_to_hex_string(segment.getColorBack(), colorBackHex);
		// useful
		ESP_LOGI(TAG, "Color front: %s, color back: %s", colorFrontHex, colorBackHex);
		ESP_LOGI(TAG, "Segment: note %u, cc %u, ch %u, startIdx %u, length %u", segment.getMidiNote(), segment.getCcNum(), segment.getMidiChannel(),
			 segment.getStartIdx(), segment.getLength());

		auto colorFront = builder.CreateString(colorFrontHex);
		auto colorBack	= builder.CreateString(colorBackHex);

		auto fbSegment = CreatefbSegment(builder, segment.getMidiNote(), segment.getCcNum(), segment.getMidiChannel(), segment.getSendCC(),
						 segment.getStartIdx(), segment.getLength(), colorFront, colorBack, segment.getVeloMin(), segment.getVeloMax(),
						 segment.getVeloCurve(), segment.getnoteLength(), segment.getCcMin(), segment.getCcMax(), segment.getCcCurve());

		segments.push_back(fbSegment);
	}

	auto fbSegments = builder.CreateVector(segments);
	char chokecolor_hex[8];
	rgb_to_hex_string(PresetHandler::getCurrentPreset()->getChokeColor(), chokecolor_hex);
	auto chokecolor = builder.CreateString(chokecolor_hex);
	auto fbPreset	= CreatefbPreset(builder, segments.size(), PresetHandler::getCurrentPreset()->isChokeActive(),
					 PresetHandler::getCurrentPreset()->getChokeNote(), PresetHandler::getCurrentPreset()->getChokeCC(),
					 PresetHandler::getCurrentPreset()->getChokeChannel(), PresetHandler::getCurrentPreset()->isSendChokeNote(),
					 PresetHandler::getCurrentPreset()->isSendChokePB(), PresetHandler::getCurrentPreset()->isSendChokeCC(), chokecolor,
					 fbSegments,
					 0, // spacing
					 builder.CreateString("preset"),
					 0, // root
					 builder.CreateString("none"), PresetHandler::getCurrentPreset()->getSendTrigger(),
					 PresetHandler::getCurrentPreset()->getTriggerNote(), PresetHandler::getCurrentPreset()->getTriggerChannel(),
					 PresetHandler::getCurrentPreset()->getAnimationType());

	auto message = CreateMessage(builder, AnyMessage::AnyMessage_fbPreset, fbPreset.Union());

	builder.Finish(message);

	*buf  = builder.GetBufferPointer();
	*size = builder.GetSize();
}

void MessageHandler::send_hit_response(uint8_t segmentIndex) {
	ESP_LOGI(TAG, "Sending hit response");
	ESP_LOGI(TAG, "Segment Index: %d", segmentIndex);
	flatbuffers::FlatBufferBuilder builder;
	auto			       hitResponseOffset = builder.CreateStruct(HitResponse(static_cast<int16_t>(segmentIndex)));
	auto			       message		 = CreateMessage(builder, AnyMessage::AnyMessage_HitResponse, hitResponseOffset.Union());
	builder.Finish(message);

	uint8_t *buffer = builder.GetBufferPointer();
	size_t	 size	= builder.GetSize();

	esp_err_t err = wss_server_send_binary(buffer, size);
	if (err != ESP_OK) {
		ESP_LOGE(TAG, "Failed to send hit response message");
	}
}
