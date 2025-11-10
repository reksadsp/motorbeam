#include <flash.h>
#include "nvs_flash.h"
#include "nvs.h"
#include <esp_log.h>
#include <vector>
#include <preset.h>
#include "animation.h"
#include "settings.h"

namespace hardware {

void Flash::saveIndex(int32_t presetID, int32_t bankID) {
	nvs_handle_t my_handle;
	esp_err_t    err;

	// Open
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error opening nvs while save");
		return;
	}

	// save preset index
	err = nvs_set_i32(my_handle, "presetID", presetID);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing presetID");
		return;
	}

	// save bank index
	err = nvs_set_i32(my_handle, "bankID", bankID);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing bankID");
		return;
	}

	// Commit
	nvs_commit(my_handle);

	// Close
	nvs_close(my_handle);
}

void Flash::recallIndex(int32_t *presetID, int32_t *bankID) {
	nvs_handle_t my_handle;
	esp_err_t    err;

	// Open
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error opening nvs while recall");
		return;
	}

	// Read preset index
	err = nvs_get_i32(my_handle, "presetID", presetID);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error reading presetID");
		return;
	}

	// Read bank index
	err = nvs_get_i32(my_handle, "bankID", bankID);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error reading bankID");
		return;
	}

	// Close
	nvs_close(my_handle);
}

void Flash::saveSettings(void *data) {
	Settings::Data *settings = static_cast<Settings::Data *>(data);

	nvs_handle_t my_handle;
	esp_err_t    err;

	ESP_LOGI("Settings", "Saving settings to NVS");

	// Open
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error opening nvs while save");
		return;
	}

	// save settings
	err = nvs_set_i32(my_handle, "sensitivity", settings->sensitivity);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing sensitivity");
		return;
	}

	err = nvs_set_i32(my_handle, "brightnessFront", settings->brightnessFront);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing brightnessFront");
		return;
	}

	err = nvs_set_i32(my_handle, "brightnessBack", settings->brightnessBack);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing brightnessBack");
		return;
	}

	err = nvs_set_i32(my_handle, "trigThreshold", settings->triggerThreshold);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing triggerThreshold");
		return;
	}

	err = nvs_set_str(my_handle, "wifiSSID", settings->wifiSSID);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing wifiSSID");
		return;
	}

	err = nvs_set_str(my_handle, "wifiPass", settings->wifiPass);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing wifiPass");
		return;
	}

	err = nvs_set_str(my_handle, "midiName", settings->midiName);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing midiName");
		return;
	}

	err = nvs_set_u8(my_handle, "sendProgChange", static_cast<uint8_t>(settings->sendProgChange ? 1 : 0));
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing sendProgChange");
		return;
	}

	int midiRxChannel = settings->midiRxChannel;
	if (settings->midiRxAllChannels) {
		midiRxChannel = 16; // 16 means all channels
	}
	err = nvs_set_i32(my_handle, "midiRxChannel", midiRxChannel);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing midiRxChannel");
		return;
	}

	err = nvs_set_u8(my_handle, "midiSoftThru", settings->midiSoftThru);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing midiSoftThru");
		return;
	}

	// Save choke threshold
	err = nvs_set_i32(my_handle, "chokeThreshold", settings->chokeThreshold);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error writing chokeThreshold");
		return;
	}

	ESP_LOGI("Settings", "Wrote settings to NVS");
	ESP_LOGI("Settings", "sensitivity = %d", settings->sensitivity);
	ESP_LOGI("Settings", "triggerThreshold = %d", settings->triggerThreshold);
	ESP_LOGI("Settings", "brightnessFront = %d", settings->brightnessFront);
	ESP_LOGI("Settings", "brightnessBack = %d", settings->brightnessBack);
	ESP_LOGI("Settings", "wifiSSID = %s", settings->wifiSSID);
	ESP_LOGI("Settings", "wifiPass = %s", settings->wifiPass);
	ESP_LOGI("Settings", "midiName = %s", settings->midiName);
	ESP_LOGI("Settings", "sendProgChange = %d", settings->sendProgChange);
	ESP_LOGI("Settings", "midiRxChannel = %d", midiRxChannel);
	ESP_LOGI("Settings", "midiSoftThru = %02X", settings->midiSoftThru);
	ESP_LOGI("Settings", "chokeThreshold = %d", settings->chokeThreshold);

	nvs_commit(my_handle);

	nvs_close(my_handle);
}

void Flash::recallSettings(void *data) {
	Settings::Data *settings = static_cast<Settings::Data *>(data);
	nvs_handle_t	my_handle;
	esp_err_t	err;

	// Open
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Settings", "Error opening nvs while recall");
		return;
	}

	// Read settings

	int32_t sensitivity;
	err = nvs_get_i32(my_handle, "sensitivity", &sensitivity);
	if (err != ESP_OK) {
		ESP_LOGW("Settings", "Error reading sensitivity");
	} else {
		settings->sensitivity = sensitivity;
	}

	int32_t brightnessFront;
	err = nvs_get_i32(my_handle, "brightnessFront", &brightnessFront);
	if (err != ESP_OK) {
		ESP_LOGW("Settings", "Error reading brightnessFront");
	} else {
		settings->brightnessFront = brightnessFront;
	}

	int32_t brightnessBack;
	err = nvs_get_i32(my_handle, "brightnessBack", &brightnessBack);
	if (err != ESP_OK) {
		ESP_LOGW("Settings", "Error reading brightnessBack");
	} else {
		settings->brightnessBack = brightnessBack;
	}

	int32_t triggerThreshold;
	err = nvs_get_i32(my_handle, "trigThreshold", &triggerThreshold);
	if (err != ESP_OK) {
		ESP_LOGW("Settings", "Error reading triggerThreshold");
	} else {
		settings->triggerThreshold = triggerThreshold;
	}

	size_t required_size = 0;

	err = nvs_get_str(my_handle, "wifiSSID", NULL, &required_size);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading wifiSSID size");

	}

	else if (required_size > 0) {
		err = nvs_get_str(my_handle, "wifiSSID", settings->wifiSSID, &required_size);
		if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
			ESP_LOGE("Settings", "Error reading wifiSSID");
			nvs_close(my_handle);
			return;
		}
	}

	required_size = 0;

	err = nvs_get_str(my_handle, "wifiPass", NULL, &required_size);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading wifiPass size");
	}

	else if (required_size > 0) {
		err = nvs_get_str(my_handle, "wifiPass", settings->wifiPass, &required_size);
		if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
			ESP_LOGE("Settings", "Error reading wifiPass");
			nvs_close(my_handle);
			return;
		}
	}

	required_size = 0;
	err	      = nvs_get_str(my_handle, "midiName", NULL, &required_size);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading midiName size");

	} else if (required_size > 0) {
		err = nvs_get_str(my_handle, "midiName", settings->midiName, &required_size);
		if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
			ESP_LOGE("Settings", "Error reading midiName");
			nvs_close(my_handle);
			return;
		}
	}

	uint8_t sendProgChangeVal = 0;
	err			  = nvs_get_u8(my_handle, "sendProgChange", &sendProgChangeVal);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading sendProgChange");
	} else {
		settings->sendProgChange = (sendProgChangeVal != 0);
	}

	int32_t midiRxChannel;
	err = nvs_get_i32(my_handle, "midiRxChannel", &midiRxChannel);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading midiRxChannel");
	} else {
		if (midiRxChannel == 16) {
			settings->midiRxAllChannels = true; // 16 means all channels
		} else {
			settings->midiRxAllChannels = false;
		}
		settings->midiRxChannel = midiRxChannel;
	}

	uint8_t midiSoftThru = 0;
	err		     = nvs_get_u8(my_handle, "midiSoftThru", &midiSoftThru);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading midiSoftThru");

	} else {
		settings->midiSoftThru = midiSoftThru;
	}

	// Read choke threshold
	int32_t chokeThreshold;
	err = nvs_get_i32(my_handle, "chokeThreshold", &chokeThreshold);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Settings", "Error reading chokeThreshold");
	} else {
		settings->chokeThreshold = chokeThreshold;
	}

	ESP_LOGI("Settings", "Read settings from NVS");
	ESP_LOGI("Settings", "sensitivity = %d", settings->sensitivity);
	ESP_LOGI("Settings", "triggerThreshold = %d", settings->triggerThreshold);
	ESP_LOGI("Settings", "brightnessFront = %d", settings->brightnessFront);
	ESP_LOGI("Settings", "brightnessBack = %d", settings->brightnessBack);
	ESP_LOGI("Settings", "wifiSSID = %s", settings->wifiSSID);
	ESP_LOGI("Settings", "wifiPass = %s", settings->wifiPass);
	ESP_LOGI("Settings", "midiName = %s", settings->midiName);
	ESP_LOGI("Settings", "sendProgChange = %d", settings->sendProgChange);
	ESP_LOGI("Settings", "midiRxChannel = %d", settings->midiRxChannel);
	ESP_LOGI("Settings", "midiSoftThru = %02X", settings->midiSoftThru);

	// Close
	nvs_close(my_handle);
}

void Flash::savePreset(Preset *preset) {
	nvs_handle_t my_handle;
	esp_err_t    err;

	char presetNumStr[2];
	sprintf(presetNumStr, "%d", preset->getID());

	// Open
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Preset", "Error opening nvs while save");
		return;
	}

	std::vector<Segment> *segments = preset->getSegments();

	int numItems = segments->size();
	int size     = numItems * sizeof(Segment::Params);

	Segment::Params segs[numItems];

	// copy segments vector to array
	for (int i = 0; i < numItems; i++) {
		segs[i] = segments->at(i).getSegmentParams();
	}

	// save segment array as blob
	err = nvs_set_blob(my_handle, presetNumStr, &segs, size);
	if (err != ESP_OK) {
		ESP_LOGE("Preset", "Error writing preset");
		return;
	}

	ESP_LOGI("Preset", "Wrote %d segments to flash", numItems);

	// create identifier for param struct
	char presetParamID[3];
	sprintf(presetParamID, "p%d", preset->getID());

	// generate params struct
	Preset::Params params = preset->getParams();

	// save params struct as blob
	err = nvs_set_blob(my_handle, presetParamID, &params, sizeof(params));
	if (err != ESP_OK) {
		ESP_LOGE("Preset", "Error writing preset params");
		return;
	}

	// Log the saved preset params
	ESP_LOGI("Preset", "Saved Preset ID %s with params: ", presetNumStr);
	ESP_LOGI("Preset", "Touch Color: R=%d, G=%d, B=%d", params.chokeColor.r, params.chokeColor.g, params.chokeColor.b);
	ESP_LOGI("Preset", "Touch Channel: %d", params.chokeChannel);
	ESP_LOGI("Preset", "Choke Note: %d", params.chokeNote);
	ESP_LOGI("Preset", "Choke CC: %d", params.chokeCC);
	ESP_LOGI("Preset", "Send Choke Note: %s", params.sendChokeNote ? "true" : "false");
	ESP_LOGI("Preset", "Touch Active: %s", params.chokeActive ? "true" : "false");
	ESP_LOGI("Preset", "Send Choke PB: %s", params.sendChokePB ? "true" : "false");
	ESP_LOGI("Preset", "Send Choke CC: %s", params.sendChokeCC ? "true" : "false");
	ESP_LOGI("Preset", "Trigger Active: %s", params.triggerActive ? "true" : "false");
	ESP_LOGI("Preset", "Trigger Channel: %d", params.triggerChannel);
	ESP_LOGI("Preset", "Trigger Note: %d", params.triggerNote);
	ESP_LOGI("Preset", "Animation Type: %d", static_cast<int>(params.animationType));
	ESP_LOGI("Preset", "Name: %s", params.name);

	// Commit
	nvs_commit(my_handle);

	// Close
	nvs_close(my_handle);
}

void Flash::recallPreset(Preset *preset) {
	nvs_handle_t my_handle;
	esp_err_t    err;

	char presetNumStr[2];
	sprintf(presetNumStr, "%d", preset->getID());

	// generate preset param identifier
	char presetParamID[4];
	sprintf(presetParamID, "p%d", preset->getID());

	// Open
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Preset", "Error opening nvs while recall");
		return;
	}

	// Read preset blob
	size_t required_size	= 0; // value will default to 0, if not set yet in NVS
	size_t presetParam_size = 0;

	// Use stack allocation with char array
	Preset::Params params;

	// get preset params size
	err = nvs_get_blob(my_handle, presetParamID, NULL, &presetParam_size);
	if ((err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND)) {
		ESP_LOGW("Preset", "No Preset in NVS with ID %s", presetParamID);
		nvs_close(my_handle);
		return;
	}

	err = nvs_get_blob(my_handle, presetParamID, &params, &presetParam_size);
	if ((err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND)) {
		ESP_LOGE("Preset", "Error reading nvs preset params");
		nvs_close(my_handle);
		return;
	}

	// get segment array size
	err = nvs_get_blob(my_handle, presetNumStr, NULL, &required_size);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_LOGE("Preset", "Error reading nvs segment vector size");
		nvs_close(my_handle);
		return;
	}

	if (required_size > 0) {
		// calculate number of segments
		int numItems = required_size / sizeof(Segment::Params);

		if (required_size % sizeof(Segment::Params) > 0) {
			ESP_LOGE("Preset", "Incompatible SegmentParam format");
		}

		// init array
		Segment::Params segs[numItems];

		ESP_LOGI("Preset", "Recall Preset ID %s with numItems = %d", presetNumStr, numItems);

		std::vector<Segment> *segments = preset->getSegments();

		segments->clear();

		err = nvs_get_blob(my_handle, presetNumStr, segs, &required_size);
		if (err != ESP_OK) {
			ESP_LOGE("Preset", "Error reading nvs");
			nvs_close(my_handle);
			return;
		}

		for (int i = 0; i < numItems; i++) {
			Segment seg(segs[i]);
			segments->push_back(seg);
		}
	}

	ESP_LOGD("Preset", "Choke CC: %d", params.chokeCC);
	// ESP_LOGI("Preset", "Choke Color: %d", params.touchColor);
	ESP_LOGD("Preset", "Send Choke CC: %s", params.sendChokeCC ? "true" : "false");
	ESP_LOGD("Preset", "Choke Note: %d", params.chokeNote);
	ESP_LOGD("Preset", "Send Choke Note: %s", params.sendChokeNote ? "true" : "false");
	ESP_LOGD("Preset", "Send Choke PB: %s", params.sendChokePB ? "true" : "false");
	ESP_LOGD("Preset", "Touch Active: %s", params.chokeActive ? "true" : "false");
	ESP_LOGD("Preset", "Touch Channel: %d", params.chokeChannel);
	ESP_LOGD("Preset", "Trigger Active: %s", params.triggerActive ? "true" : "false");
	ESP_LOGD("Preset", "Trigger Channel: %d", params.triggerChannel);
	ESP_LOGD("Preset", "Trigger Note: %d", params.triggerNote);
	ESP_LOGD("Preset", "Animation Type: %d", static_cast<int>(params.animationType));
	ESP_LOGD("Preset", "Name: %s", params.name);

	// set preset params from the blob
	preset->setParams(params);

	// Close
	nvs_close(my_handle);
}

void Flash::erasePresetStorage() {
	nvs_handle_t my_handle;
	esp_err_t    err;
	err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Preset", "Error opening nvs while erase");
		return;
	}

	err = nvs_erase_all(my_handle);
	if (err != ESP_OK) {
		ESP_LOGE("Preset", "Error while erasing");
		return;
	}

	// Commit
	nvs_commit(my_handle);

	// Close
	nvs_close(my_handle);
}

} // namespace hardware