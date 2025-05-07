/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "platform_context.h"


namespace MDEImpl
{
	void PlatformContext::createGLContext()
	{

	/* NB, the default version is 1, so 2 must be passed or
	 * eglCreateContext will fail
	 */
	EGLint		aEGLContextAttributes[] = {
				EGL_CONTEXT_CLIENT_VERSION, 2,
				EGL_NONE
	};

		surface = eglCreateWindowSurface(display, Config, (NativeWindowType)win, NULL);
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

	}
	
	Bool PlatformContext::WaitForMapNotify(Display *d, XEvent *e, char *window)
	{
		if (e->type == MapNotify && e->xmap.window == (*((Window*)window)))
		{
			return True;
		}
		return False;
	}

	void PlatformContext::CreateXWindow(const char *title, int width, int height,
    					Display* display, EGLDisplay sEGLDisplay, EGLConfig FBConfig,
    					Colormap *pColormap, XVisualInfo **ppVisual)
	{
		int visualID;
		int num;
		XSizeHints sh;
		XEvent e;
		XVisualInfo *visual, temp;
		unsigned long mask;
		long screen;
		XSetWindowAttributes winattrib;
		Colormap colormap;

		screen = DefaultScreen(display);
		eglGetConfigAttrib(sEGLDisplay, FBConfig, EGL_NATIVE_VISUAL_ID, &visualID);
		temp.visualid = visualID;
		visual = XGetVisualInfo(display, VisualIDMask, &temp, &num);
		colormap = XCreateColormap(display, RootWindow(display, screen),
					   visual->visual, AllocNone);
		winattrib.colormap = colormap;
		winattrib.background_pixel = 0xFFFFFFFF;
		winattrib.border_pixel = 0;
		winattrib.event_mask = StructureNotifyMask | ExposureMask;

		mask = CWBackPixel | CWBorderPixel | CWEventMask | CWColormap;

		win = XCreateWindow(display, RootWindow(display, screen), 0, 0,
				   width, height, 0, visual->depth, InputOutput,
				   visual->visual, mask, &winattrib);

		sh.flags = USPosition;
		sh.x = 10;
		sh.y = 10;
		XSetStandardProperties(display, win, title, title, None, 0, 0, &sh);
	    
		XMapWindow(display, win);
		XIfEvent(display, &e, PlatformContext::WaitForMapNotify, (XPointer)&win);

		XSetWMColormapWindows(display, win, &win, 1);

		XFlush(display);

		*pColormap = colormap;
		*ppVisual = visual;

		
	}

	PlatformContext::PlatformContext(unsigned int width, unsigned int height)
	{
		
		EGLint		NumConfigs;
		this->width = width;
		this->height = height;
		
		EGLint Attributes[] = {
					EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
					EGL_RED_SIZE, 8,
					EGL_GREEN_SIZE, 8,
					EGL_BLUE_SIZE, 8,
					EGL_DEPTH_SIZE, 16,
					EGL_NONE
		};
		
		x11Display = XOpenDisplay(NULL);
		if (NULL == x11Display)
		{
			/* display env var is not set */
        
			MDE_GENERAL_ERROR("Display not set");
			return;
		}
		XSynchronize(x11Display, True);

		/* EGL init */
		display = eglGetDisplay(x11Display);
		if (EGL_NO_DISPLAY == display)
		{
			MDE_GENERAL_ERROR("Unable to create EGL display");
			return;
		}

		if(!eglInitialize(display, NULL, NULL))
		{
			MDE_GENERAL_ERROR("Unable to initialize EGL");
			return;
		}
		
		if(EGL_FALSE == eglChooseConfig(display, Attributes, &Config, 1, &NumConfigs))
		{
			MDE_GENERAL_ERROR("Unable to find a suitable EGL configuration");
			return;
		}
		

		CreateXWindow("ARM Mali Demo Engine on OGLES20Emulation", width, height, x11Display, display, Config, &colormap, &pVisual);
		if (!win) MDE_GENERAL_ERROR("Failed to create window");
		

		createGLContext();
		
		XSelectInput(x11Display, win,
        			KeyPressMask | ExposureMask | EnterWindowMask | LeaveWindowMask | PointerMotionMask | VisibilityChangeMask |
				ButtonPressMask | ButtonReleaseMask | StructureNotifyMask);
	}

	PlatformContext::PlatformContext(void* window)
	{

		MDE_GENERAL_ERROR("Can not create context from a window on linux since the context should have been created before the window)");
		return;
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
		
		XDestroyWindow(x11Display, win);		/*Destroy X11 window and the color map*/
		XFreeColormap(x11Display, colormap);
		
		XFree(pVisual);					/*Destroy the X11 display*/
		XCloseDisplay(x11Display);

	}


	void PlatformContext::setWindowStyle(bool maxButton, bool minButton)
	{
		
		//Setting whether to disable the max-min buttons.
		MDE_NOT_IMPLEMENTED
		return;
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
		return x11Display;
	}
	
	void* PlatformContext::getWindow()
	{
		return (void*)win;
	}

	bool PlatformContext::update()
	{
		XEvent e;
		while (XPending(x11Display) > 0)
        {
            XNextEvent(x11Display, &e);
            if (e.type == ButtonPress)
            {
                return false;
            }
        }
		eglSwapBuffers(display, surface);
		return true;
		
	}

	MDE::String PlatformContext::getClassName()
	{
		return "PlatformContext (MDE_OGLES20Emul implementation)";
	}
}
