/*
 * debug.cpp
 *
 *  Created on: Jan 10, 2024
 *      Author: flori
 */

#include <debug.h>
#include <gpio.h>

namespace hardware {
void Debug::setLow(int index) {
	GPIO::set(index + 2, 0);
}

void Debug::setHigh(int index) {
	GPIO::set(index + 2, 1);
}
}
