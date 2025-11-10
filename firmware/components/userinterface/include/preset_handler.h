#pragma once

#include <preset.h>

class PresetHandler {
    public:
	static constexpr int numPresetsPerBank = 8;
	static constexpr int numBanks	       = 8;

	typedef std::array<Preset, numPresetsPerBank> PresetBank;

    private:
	static int presetIdx;
	static int bankIdx;

	static std::array<PresetBank, numBanks> banks;

    public:
	static void init();

	static void initPresetNames();

	static void presetUp();
	static void presetDown();

	static void setPresetIdx(int idx) {
		if (idx >= 0 && idx < numPresetsPerBank) {
			presetIdx = idx;
		}
	}

	static void setBankIdx(int idx) {
		if (idx >= 0 && idx < numBanks) {
			bankIdx = idx;
		}
	}

	static void bankUp();
	static void bankDown();

	static void saveIndex();

	static void recallPresets();
	static void setBankAndPreset(int bankIdx, int presetIdx);

	static Preset *getCurrentPreset() {
		return &banks[bankIdx][presetIdx];
	}

	static int getPresetIdx() {
		return presetIdx;
	}
	static int getBankIdx() {
		return bankIdx;
	}
	static Preset *getPreset(int bank, int preset) {
		return &banks[bank][preset];
	}

	
};