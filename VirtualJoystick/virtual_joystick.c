/*
 * virtual_joystick.c
 *
 *  Created on: 15.11.2021.
 *      Author: Branislav
 *  Reworked for 640x480 display on MB1063 by Daniel Glasser, 2026-12-19
 */

#include "virtual_joystick.h"
//#include "../../Drivers/BSP/STM32F429I-Discovery/stm32f429i_discovery.h"
//#include "../../Drivers/BSP/STM32F429I-Discovery/stm32f429i_discovery_ts.h"
#include "stm324x9i_eval.h"
#include "stm324x9i_eval_ts.h"

#include "../Display/display.h"
#include <stdbool.h>
#include <stdlib.h>

typedef struct
{
	virtual_joystick_event_type event_type;
	bool needs_to_be_sent;
} events;

typedef struct
{
	uint16_t top;
	uint16_t bottom;
	uint16_t left;
	uint16_t right;
} constraint;

/* The MB1063 on the STM324x9I-EVAL kit has a 640x480 LCD display with dual-touch. */
static events event_buffer[VJ_KEY_COUNT];

const constraint constraints[] = {

		[VJ_SCREEN_TOP_LEFT] = {
			.left   = 0,
			.top    = 0,
			.right  = 100, // 50,
			.bottom = 130, // 65,
		},

		[VJ_SCREEN_TOP_RIGHT] = {
			.left   = 540, //270,
			.top    = 0,
			.right  = 640, //320,
			.bottom = 130  //65,
		},

		[VJ_SCREEN_BOTTOM_LEFT] = {
			.left   = 0,
			.top    = 340, // 170,
			.right  = 100, // 50,
			.bottom = 640  // 240,
		},

		[VJ_SCREEN_BOTOM_RIGHT] = {
			.left   = 530, // 265,
			.top    = 340, // 170,
			.right  = 640, // 320,
			.bottom = 480  // 240,
		},

		[VJ_SCREEN_LEFT] = {
			.top    = 90,  // 45,
			.bottom = 390, // 195,
			.left   = 0,
			.right  = 150   // 75
		},

		[VJ_SCREEN_RIGHT] = {
			.top    = 90,  // 45,
			.bottom = 390, // 195,
			.left   = 490, // 245,
			.right  = 640  // 320
		},

		[VJ_SCREEN_UP] = {
			.top    = 0,
			.left   = 0,
			.bottom = 130, // 65,
			.right  = 640, // 320
		},

		[VJ_SCREEN_DOWN] = {
			.top    = 350, // 175,
			.bottom = 480, // 240,
			.left   = 0,
			.right  = 640  // 320
		},

		[VJ_SCREEN_CENTER] = {
			.top    = 90,  // 45,
			.bottom = 390, // 195,
			.left   = 90,  // 45,
			.right  = 550  // 275
		},
};

void virtual_joystick_init(void)
{
	BSP_PB_Init(BUTTON_KEY, BUTTON_MODE_GPIO);
	BSP_PB_Init(BUTTON_WAKEUP, BUTTON_MODE_GPIO);
	BSP_JOY_Init(JOY_MODE_GPIO);
	BSP_TS_Init(display_get_width(), display_get_height());
}

static inline void set_state(virtual_joystick_key key, virtual_joystick_event_type event_type)
{
	events* evt = &event_buffer[key];

	if(evt->needs_to_be_sent || evt->event_type == event_type)
	{
		return;
	}

	evt->event_type = event_type;
	evt->needs_to_be_sent = true;
}

static inline bool does_fit_constraint(uint16_t x, uint16_t y, const constraint* cstr)
{
	if(x == 1) // Workaround for touching the borders of the screen
	{
		return false;
	}

	return (x >= cstr->left && x <= cstr->right) && (y >= cstr->top && y <= cstr->bottom);
}

static void check_ts(void)
{
	TS_StateTypeDef ts = {};
	BSP_TS_GetState(&ts);

	if(!ts.TouchDetected)
	{
		for(int i = VJ_SCREEN_UP; i <= VJ_SCREEN_CENTER; i++)
		{
			if(!event_buffer[i].needs_to_be_sent
					&& event_buffer[i].event_type == VJ_PRESSED)
			{
				event_buffer[i].event_type = VJ_RELEASED;
				event_buffer[i].needs_to_be_sent = true;
			}
		}

		return;
	}

	int temp = ts.X;
	ts.X = display_get_height() - ts.Y;
	ts.Y = temp;

	for(int i = 0; i < sizeof(constraints) / sizeof(constraints[0]); i++)
	{

		if(i >= VJ_SCREEN_TOP_LEFT
				&& i <= VJ_SCREEN_CENTER
				&& !event_buffer[i].needs_to_be_sent
				&& does_fit_constraint(ts.X, ts.Y, &constraints[i]))
		{
			event_buffer[i].event_type = VJ_PRESSED;
			event_buffer[i].needs_to_be_sent = true;

			return;
		}
	}
}

static inline void check_pb(void)
{
	uint32_t pb;

	pb = BSP_PB_GetState(BUTTON_KEY);

	set_state(VJ_PUSH_BUTTON, pb ? VJ_PRESSED : VJ_RELEASED);
}

static inline void check_wake(void)
{
	uint32_t wake;

	wake = BSP_PB_GetState(BUTTON_WAKEUP);

	set_state(VJ_WAKE_BUTTON, wake ? VJ_PRESSED : VJ_RELEASED);
}

static bJOYState_TypeDefool prev_joybutton_state = JOY_NONE;

static inline void check_joystick(void)
{
	JOYState_TypeDef joybutton;

	joybutton = BSP_JOY_GetState();
	if (joybutton != prev_joybutton_state)
	{
		switch (prev_joybutton_state)
		{
		case JOY_NONE:
			break;
		case JOY_SEL:
			set_state(VJ_JOY_SEL, VJ_RELEASED);
			break;
		case JOY_DOWN:
			set_state(VJ_JOY_DOWN, VJ_RELEASED);
			break;
		case JOY_LEFT:
			set_state(VJ_JOY_LEFT, VJ_RELEASED);
			break;
		case JOY_RIGHT:
			set_state(VJ_JOY_RIGHT, VJ_RELEASED);
			break;
		case JOY_UP:
			set_state(VJ_JOY_UP, VJ_RELEASED);
			break;
		default:
			break;
		}
		if (joybutton != JOY_NONE)
		{
			switch (joybutton)
			{
			case JOY_SEL:
				set_state(VJ_JOY_SEL, VJ_PRESSED);
				break;
			case JOY_DOWN:
				set_state(VJ_JOY_DOWN, VJ_PRESSED);
				break;
			case JOY_LEFT:
				set_state(VJ_JOY_LEFT, VJ_PRESSED);
				break;
			case JOY_RIGHT:
				set_state(VJ_JOY_RIGHT, VJ_PRESSED);
				break;
			case JOY_UP:
				set_state(VJ_JOY_UP, VJ_PRESSED);
				break;
			default:
				break;
			}
		}
		prev_joybutton_state = joybutton;
	}

}

void virtual_joystick_loop(void)
{
	check_ts();
	check_pb();
	check_wake();
	check_joystick();
}

/* Currently, this particular polling has a problem in that it is
 * rather limited (no rollover).  I plan to change this to post events to
 * a queue in the background and then attach it to i_input.c rahter than
 * "DG_GetKey()". This will switch the GPIO modes to interrupt and use
 * a timer to initiate the i2c transfers for the screen and the joy buttons.
 */
virtual_joystick_event virtual_joystick_get_event(void)
{
	virtual_joystick_event evt = {};
	int evt_idx = -1;

	for(int i = 0; i < VJ_KEY_COUNT; i++)
	{
		if(event_buffer[i].needs_to_be_sent)
		{
			evt_idx = i;
			break;
		}
	}

	if(evt_idx == -1)
	{
		return evt;
	}

	evt.event_type = event_buffer[evt_idx].event_type;
	evt.key = (virtual_joystick_key) evt_idx;

	event_buffer[evt_idx].needs_to_be_sent = false;

	return evt;
}
