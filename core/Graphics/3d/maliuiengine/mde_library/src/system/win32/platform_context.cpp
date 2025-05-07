/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "platform_context.h"

#include "win32_input_devices.h"

namespace MDEImpl
{
	void PlatformContext::createGLContext()
	{
		EGLint Attributes[] = {
					EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
					EGL_RED_SIZE, 8,
					EGL_GREEN_SIZE, 8,
					EGL_BLUE_SIZE, 8,
					EGL_DEPTH_SIZE, 16,
					EGL_NONE
		};
		EGLConfig	Config;
		EGLint		NumConfigs;
	/* NB, the default version is 1, so 2 must be passed or
	 * eglCreateContext will fail
	 */
	EGLint		aEGLContextAttributes[] = {
				EGL_CONTEXT_CLIENT_VERSION, 2,
				EGL_NONE
	};



// EGL init.
		display = eglGetDisplay(GetDC(hWnd));
		if (EGL_NO_DISPLAY == display)
		{
			MDE_GENERAL_ERROR("Unable to create EGL display");
			return;
		}

		if (!eglInitialize(display, NULL, NULL))
		{
			MDE_GENERAL_ERROR("Unable to initialize EGL");
			return;
		}

		if(EGL_FALSE == eglChooseConfig(display, Attributes, &Config, 1, &NumConfigs))
		{
			MDE_GENERAL_ERROR("Unable to find a suitable EGL configuration");
			return;
		}

		surface = eglCreateWindowSurface(display, Config, (NativeWindowType)hWnd, 0);
		if (EGL_NO_SURFACE == surface)
		{
			MDE_GENERAL_ERROR("Unable to create an EGL surface");
			return;
		}

		context = eglCreateContext(display, Config, EGL_NO_CONTEXT, aEGLContextAttributes);
		if (EGL_NO_CONTEXT == context)
		{
			MDE_GENERAL_ERROR("Unable to create an EGL context");
			return ;
		}

		if (!eglMakeCurrent(display, surface, surface, context))
		{
			MDE_GENERAL_ERROR("Unable to set the EGL context current");
			return;
		}

		ShowWindow(hWnd,SW_SHOW);
		SetForegroundWindow(hWnd);
		SetWindowLongPtr(hWnd, GWL_WNDPROC, (LONG)MDEImpl::WndProc);
		SetFocus(hWnd);
	}

	PlatformContext::PlatformContext(unsigned int width, unsigned int height)
	{
		this->width = width;
		this->height = height;
		hInstance = GetModuleHandle(NULL);

		static bool windowClassRegistered = false;

		if (!windowClassRegistered)
		{
			WNDCLASS wc;
			wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
			wc.lpfnWndProc = (WNDPROC)WndProc;
			wc.cbClsExtra = 0;
			wc.cbWndExtra = 0;
			wc.hInstance = hInstance;
			wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
			wc.hCursor = LoadCursor(NULL, IDC_ARROW);
			wc.hbrBackground = NULL;
			wc.lpszMenuName	= NULL;
			wc.lpszClassName = "MDEWindow";

			if (!RegisterClass(&wc)) 
			{
				MDE_GENERAL_ERROR("Failed to register window class");
			}
			windowClassRegistered = true;
		}
		
		DWORD dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
		DWORD dwStyle = WS_OVERLAPPEDWINDOW;
		
		RECT rect;
		rect.left = 20;
		rect.top = 20;
		rect.right = 20+width;
		rect.bottom = 20+height;
		AdjustWindowRectEx(&rect, dwStyle, FALSE, dwExStyle);

		// Create The Window
		hWnd = CreateWindowEx(dwExStyle, "MDEWindow", "ARM Mali Demo Engine on OGLES20Emulation", dwStyle, 0, 0, rect.right-rect.left, rect.bottom-rect.top, NULL, NULL, hInstance, NULL);

		if (!hWnd) MDE_GENERAL_ERROR("Failed to create window");

		createGLContext();
	}
	PlatformContext::PlatformContext(void* window)
	{
		hWnd = (HWND)window;
		createGLContext();
	}
	PlatformContext::~PlatformContext()
	{
		eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

		if (EGL_NO_DISPLAY != display)
		{
			if (NULL != surface)
			{
				eglDestroySurface(display, surface);
				surface = NULL;
			}
			
			if (NULL != context)
			{
				eglDestroyContext(display, context);
				context = NULL;
			}
			
			eglTerminate(display);
			display = EGL_NO_DISPLAY;
		}
		ReleaseDC(hWnd, hDC);
		DestroyWindow(hWnd);
	}

	void PlatformContext::setWindowStyle(bool maxButton, bool minButton)
	{
		//Setting whether to disable the max-min buttons.
		DWORD Style = GetWindowLong(hWnd, GWL_STYLE);
		if(!maxButton)
			SetWindowLong(hWnd, GWL_STYLE, Style & ~(WS_MAXIMIZEBOX));
		if(!minButton)
			SetWindowLong(hWnd, GWL_STYLE, Style & ~(WS_MINIMIZEBOX));
	}

	void PlatformContext::makeCurrent()
	{
		eglMakeCurrent (display, surface, surface, context);
	}

	unsigned int PlatformContext::getWidth()
	{
		return width;
	}
	
	unsigned int PlatformContext::getHeight()
	{
		return height;
	}

	void* PlatformContext::getDisplay()
	{
		return hDC;
	}
	void* PlatformContext::getWindow()
	{
		return hWnd;
	}

	bool PlatformContext::update()
	{
		MSG	msg;
		while (PeekMessage(&msg,NULL,0,0,PM_REMOVE))
		{
			if (msg.message==WM_QUIT) return false;
			TranslateMessage(&msg);	
			DispatchMessage(&msg);
		}
		if (!IsWindowVisible(hWnd)) return false;
		eglSwapBuffers(display, surface);
		return true;
	}

	MDE::String PlatformContext::getClassName()
	{
		return "PlatformContext (OGLES20Emul implementation)";
	}
}
