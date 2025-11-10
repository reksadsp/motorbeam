#include <preset_handler.h>
#include <default_presets.h>
#include <esp_log.h>
#include <flash.h>

// static member initialization
int PresetHandler::bankIdx   = 0;
int PresetHandler::presetIdx = 0;

std::array<PresetHandler::PresetBank, PresetHandler::numBanks> PresetHandler::banks = { bank1, bank2, bank3, bank4, bank5, bank6, bank7, bank8 };

void PresetHandler::init() {
	ESP_LOGI("Preset Handler", "init");
	recallPresets();

	// recall index from flash
	int32_t presetID;
	int32_t bankID;
	hardware::Flash::recallIndex(&presetID, &bankID);
	setPresetIdx(presetID);
	setBankIdx(bankID);

	ESP_LOGI("Preset Handler", "Recalled presetIdx = %d, bankIdx = %d", presetIdx, bankIdx);
}

// switch to next preset
void PresetHandler::presetUp() {
	if (presetIdx < (numPresetsPerBank - 1)) {
		presetIdx++;
	} else {
		presetIdx = 0;
	}
	saveIndex();
}

// switch to previous preset
void PresetHandler::presetDown() {
	if (presetIdx > 0) {
		presetIdx--;
	} else {
		presetIdx = numPresetsPerBank - 1;
	}
	saveIndex();
}

// switch to next bank
void PresetHandler::bankUp() {
	if (bankIdx < (numBanks - 1)) {
		bankIdx++;
	} else {
		bankIdx = 0;
	}
	saveIndex();
}

// switch to previous bank
void PresetHandler::bankDown() {
	if (bankIdx > 0) {
		bankIdx--;
	} else {
		bankIdx = numBanks - 1;
	}
	saveIndex();
}

void PresetHandler::saveIndex() {
	// save index to flash
	hardware::Flash::saveIndex(presetIdx, bankIdx);
}

// recall all presets from flash
void PresetHandler::recallPresets() {
	ESP_LOGI("Preset Handler", "recall presets");

	for (int i = 0; i < numBanks; i++) {
		for (int j = 0; j < numPresetsPerBank; j++) {
			banks[i][j].recall();
		}
	}
}

void PresetHandler::setBankAndPreset(int bankIdx, int presetIdx) {
	ESP_LOGI("Preset Handler", "Setting bank and preset to %d and %d", bankIdx, presetIdx);
	PresetHandler::bankIdx	 = bankIdx;
	PresetHandler::presetIdx = presetIdx;
}

