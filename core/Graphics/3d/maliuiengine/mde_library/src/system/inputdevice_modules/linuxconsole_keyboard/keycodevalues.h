/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */
 
 // Contains keycodes for the linux kernel
#include <linux/input.h>

/**
 * Converts the keycodes matching the key names used by Keyboard::SpecialKeys 
 * so that the preprosessor don't exhance the Keyboard::SpecialKeys occurences
 * with thouse in input.h
 **/
namespace LinuxKeycodes
{
	const int L_KEY_LEFT = KEY_LEFT;
	const int L_KEY_RIGHT = KEY_RIGHT;
	const int L_KEY_UP = KEY_UP;
	const int L_KEY_DOWN = KEY_DOWN;	
	const int L_KEY_ESC = KEY_ESC;
	const int L_KEY_SPACE = KEY_SPACE;
	const int L_KEY_RETURN = KEY_ENTER;
}

#undef KEY_LEFT
#undef KEY_RIGHT
#undef KEY_UP
#undef KEY_DOWN
#undef KEY_ESC
#undef KEY_SPACE
#undef KEY_ENTER
