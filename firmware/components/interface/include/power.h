#pragma once

enum PowerProfile {
	POWER_0_5A,
	POWER_1_5A,
	POWER_3A,

	// Additional suggested power profiles
	POWER_0_9A,    // 900mA - Common for many USB 2.0 ports
	POWER_1A,      // 1.0A - Standard USB charging
	POWER_2A,      // 2.0A - Common for many chargers
	POWER_2_4A,    // 2.4A - iPad charging standard
	POWER_3_5A,    // 3.5A - For higher power applications
	POWER_5A,      // 5.0A - USB PD capable
	POWER_UNDEFINED // For unknown/error states
};

class Power {
    private:
	static constexpr int usb_cc_3A_thr   = 1625; // eqals 1.23V on cc line
	static constexpr int usb_cc_1_5A_thr = 870; // eqals 0.66V on cc line

	// Current thresholds in the CC pin voltage
	static const int usb_cc_0_9A_thr = 500;   // Example values - needs calibration
	static const int usb_cc_1A_thr = 600;
	static const int usb_cc_2A_thr = 1200;
	static const int usb_cc_2_4A_thr = 1500;
	static const int usb_cc_3_5A_thr = 2200;
	static const int usb_cc_5A_thr = 3000;

	static constexpr int numAverages = 32;

	static PowerProfile profile;

    public:
	static void measure();

	static PowerProfile getPowerProfile() {
		return profile;
	}
};