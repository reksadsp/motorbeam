#pragma once

namespace hardware {

class Debug {
    public:
	static void init();

	static void setLow(int index);
	static void setHigh(int index);
	static void toggle(int index);
};

}