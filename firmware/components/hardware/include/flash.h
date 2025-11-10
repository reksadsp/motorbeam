#pragma once
#include "preset.h"

#define STORAGE_NAMESPACE "preset_storage"

namespace hardware {

class Flash {
    public:
	// TODO: refactor to use a struct for settings
	static void saveSettings(void *);
	static void recallSettings(void *);

	static void savePreset(Preset *);

	static void recallPreset(Preset *);

	static void saveIndex(int32_t presetID, int32_t bankID);
	static void recallIndex(int32_t *presetID, int32_t *bankID);

	static void erasePresetStorage();
};
}