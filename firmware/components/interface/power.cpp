#include <power.h>
#include <adc.h>
#include <esp_log.h>

PowerProfile Power::profile = PowerProfile::POWER_0_5A;

static const char *TAG = "Power";

void Power::measure() {
	int cc1 = 0;
	int cc2 = 0;

	for (int i = 0; i < numAverages; i++) {
		cc1 += hardware::ADC::readADC2(1);
		cc2 += hardware::ADC::readADC2(2);
	}

	cc1 /= numAverages;
	cc2 /= numAverages;

	int cc = cc1 > cc2 ? cc1 : cc2;

    if (cc > usb_cc_5A_thr) {
        profile = PowerProfile::POWER_5A;
    } else if (cc > usb_cc_3_5A_thr) {
        profile = PowerProfile::POWER_3_5A;
    } else if (cc > usb_cc_3A_thr) {
        profile = PowerProfile::POWER_3A;
    } else if (cc > usb_cc_2_4A_thr) {
        profile = PowerProfile::POWER_2_4A;
    } else if (cc > usb_cc_2A_thr) {
        profile = PowerProfile::POWER_2A;
    } else if (cc > usb_cc_1_5A_thr) {
        profile = PowerProfile::POWER_1_5A;
    } else if (cc > usb_cc_1A_thr) {
        profile = PowerProfile::POWER_1A;
    } else if (cc > usb_cc_0_9A_thr) {
        profile = PowerProfile::POWER_0_9A;
    } else {
        profile = PowerProfile::POWER_0_5A;
    }

	ESP_LOGI(TAG, "USB CC: %d, Profile: %d", cc, profile);
}