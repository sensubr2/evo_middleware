/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include "win32_input_devices.h"
#include <mde/platform.h>

namespace MDEImpl
{
	int xMouse;
	int yMouse;
	// boolean variables, set to true if the corr. mouse button is clicked.
	bool leftMouseClick;
	bool rightMouseClick;
	LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
			{
				switch (uMsg)
				{
				case WM_LBUTTONDOWN:
					{
						leftMouseClick = true;
						rightMouseClick = false;
						xMouse = GET_X_LPARAM(lParam);
						yMouse = GET_Y_LPARAM(lParam);
						
						
					}
					return 0;
				case WM_LBUTTONUP:
					{
						leftMouseClick = true;
						rightMouseClick = false;
						xMouse = GET_X_LPARAM(lParam);
						yMouse = GET_Y_LPARAM(lParam);
					}
					return 0;
					
				case WM_RBUTTONDOWN:
					{
						rightMouseClick = true;
						leftMouseClick = false;
						xMouse = GET_X_LPARAM(lParam);
						yMouse = GET_Y_LPARAM(lParam);
						
					}
					return 0;
				case WM_RBUTTONUP:
					{
						xMouse = GET_X_LPARAM(lParam);
						yMouse = GET_Y_LPARAM(lParam);
						leftMouseClick = false;
						rightMouseClick = true;
					}
					return 0;

				default:
					return DefWindowProc(hWnd, uMsg, wParam, lParam);
				}
				return 0;
			}
	//================================================================
	int Win32Joystick::getAxisCount()
	{
		return 0;
	}

	float Win32Joystick::getAxisPosition(Axis axis)
	{
		return 0.0f;
	}

	int Win32Joystick::getButtonCount()
	{
		return 0;
	}

	bool Win32Joystick::isButtonDown(int button)
	{
		return false;
	}

	MDE::String Win32Joystick::getClassName()
	{
		return "Joystick (Win32Joystick)";
	}


	int Win32Mouse::getAxisCount()
	{
		return 2;
	}

	float Win32Mouse::getAxisPosition(Axis axis)
	{
		//axis = 0 > y-coords ; axis = 1 > x-coords
		if(axis == X_AXIS)
		{
			return (float)xMouse;
		}
		else
		{
			return (float)yMouse;
		}
	}

	bool Win32Mouse::isButtonDown(Button button)
	{
		bool result = false;

		switch(button) {
			case MDE::Mouse::LEFT_BUTTON : 
				if(leftMouseClick)
				{
					//returning true in case left button is clicked.
					// and setting it false for the next time it is clicked.
					rightMouseClick = false;
					leftMouseClick = false;
					return true;
				}
				break;
			case MDE::Mouse::RIGHT_BUTTON :
					if(rightMouseClick)
					{
					//returning true in case right button is clicked.
					// and setting it false for the next time it is clicked.
						leftMouseClick = false;
						return true;
					}
					break;
			/*
			//Not required as of now
			case MDE::Mouse::MIDDLE_BUTTON :
					bt = VK_MBUTTON;
					break;*/
			default: MDE_GENERAL_ERROR("Invalid Mouse enum"); break;
		}
		return false;
	}

	MDE::String Win32Mouse::getClassName()
	{
		return "Mouse (Win32Mouse)";
	}

	int Win32Keyboard::getAxisCount()
	{
		return 2;
	}

	float Win32Keyboard::getAxisPosition(Axis axis)
	{
		float v = 0.0f;
		if (axis == X_AXIS)
		{
			if (GetAsyncKeyState(VK_LEFT)) v -= 1.0f;
			if (GetAsyncKeyState(VK_RIGHT)) v += 1.0f;
		}
		else if (axis == Y_AXIS)
		{
			if (GetAsyncKeyState(VK_DOWN)) v -= 1.0f;
			if (GetAsyncKeyState(VK_UP)) v += 1.0f;
		}
		return v;
	}

	bool Win32Keyboard::getSpecialKeyState(SpecialKey key)
	{
		int k;
		switch (key)
		{
		case MDE::Keyboard::KEY_SPACE: k = VK_SPACE; break;
		case MDE::Keyboard::KEY_RETURN: k = VK_RETURN; break;
		case MDE::Keyboard::KEY_LEFT: k = VK_LEFT; break;
		case MDE::Keyboard::KEY_RIGHT: k = VK_RIGHT; break;
		case MDE::Keyboard::KEY_UP: k = VK_UP; break;
		case MDE::Keyboard::KEY_DOWN: k = VK_DOWN; break;
		case MDE::Keyboard::KEY_ESCAPE: k = VK_ESCAPE; break;
		default: MDE_GENERAL_ERROR("Invalid SpecialKey enum"); break;
		}
		return (bool)(GetAsyncKeyState(k) != 0);
	}

	bool Win32Keyboard::getCharacterKeyState(char c)
	{
		if (GetAsyncKeyState((int)c)) return true;
		return false;
	}

	MDE::String Win32Keyboard::getClassName()
	{
		return "Keyboard (Win32Keyboard)";
	}

}
