/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _PLATFORM_CONTEXT_H_
#define _PLATFORM_CONTEXT_H_

#include <mde/graphics/context.h>
#include <mde/platform.h>


namespace MDEImpl
{
	
	/**
		Implements only the X11-specific parts of a context.
		Should be parameterized an api-specific context.
	*/
	class PlatformContext: public MDE::Context
	{
		Window win;
		Display* x11Display;
		Colormap colormap;
		XVisualInfo *pVisual;
		unsigned int width, height;

		EGLConfig  Config;
		EGLSurface surface;
		EGLContext context;
		EGLDisplay display;

		void createGLContext();
		static Bool WaitForMapNotify(Display *d, XEvent *e, char *arg);
		void CreateXWindow(const char *title, int width, int height,
		Display* display, EGLDisplay sEGLDisplay, EGLConfig FBConfig,
		Colormap *pColormap, XVisualInfo **ppVisual);

	public:
		PlatformContext(unsigned int width, unsigned int height);
		PlatformContext(void* window);

		virtual ~PlatformContext();
		virtual void makeCurrent();
		virtual unsigned int getWidth();
		virtual unsigned int getHeight();
		virtual void* getDisplay();
		virtual void* getWindow();
		virtual bool update();
		virtual MDE::String getClassName();
		virtual void setWindowStyle(bool maxButton, bool minButton);

	};
}

#endif // _PLATFORM_CONTEXT_H_
