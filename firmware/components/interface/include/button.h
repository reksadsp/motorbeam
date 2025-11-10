#pragma once

#include <event.h>

// Time durationts in us for btn hold and double press defined
#define HOLD_TIME 500

namespace interface {

class Button {
    public:
	Button();
	enum State_t { LO, HI };

	void	init(QueueHandle_t queue);
	void	update();
	State_t getState() const;

    private:
	QueueHandle_t eventQueue;

	static int numbInstances;
	int	   id;

	State_t state		= LO;
	int	pressTime	= 0;
	int	holdTime	= HOLD_TIME / portTICK_PERIOD_MS;
	int	lastReleaseTime = 0;
	bool	ignoreRelease	= false;
	bool	sentHold	= false;
	bool	sentLong	= false;

	void generateEvent(Event_t::type_t);
};

}
