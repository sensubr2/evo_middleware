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

#include <mde/platform.h>

#include <stdio.h>

namespace MDEImpl
{
	PlatformContext::PlatformContext(unsigned int width, unsigned int height)
	{
		this->width = width;
		this->height = height;
		this->display = EGL_NO_DISPLAY;
		this->context = NULL;
		this->surface = NULL;

		window = new fbdev_window;
		window->width  = width;
		window->height = height;
	
		display = eglGetDisplay(EGL_DEFAULT_DISPLAY);

		if (EGL_NO_DISPLAY == display) MDE_GENERAL_ERROR("Unable to create EGL display");
		EGLint major, minor;
		if (!eglInitialize(display, &major, &minor)) MDE_GENERAL_ERROR("Unable to initialize EGL");
		
		EGLint attribs[256];
		int attr;
		attr = 0;
		attribs[attr++] = EGL_RENDERABLE_TYPE;
		attribs[attr++] = EGL_OPENGL_ES2_BIT;
		
		attribs[attr++] = EGL_ALPHA_SIZE;
		attribs[attr++] = 0; 
		
		attribs[attr++] = EGL_SAMPLES;
		attribs[attr++] = 4;
		attribs[attr++] = EGL_NONE;
		
		/* check if there's any suitable configs... */
		EGLint num_configs;
		EGLConfig config;
		if (EGL_FALSE == eglChooseConfig(display, attribs, &config, 1, &num_configs))
		{
			MDE_GENERAL_ERROR("Unable to find a suitable EGL configuration");
			return;
		}
		
		if (1 != num_configs)
		{
			MDE_GENERAL_ERROR("More than one suitable EGL config was found");
			return;
		}
		
		/* try to create a window surface */
		surface = eglCreateWindowSurface(display, config, window, 0);
		if (EGL_NO_SURFACE == surface)
		{
			MDE_GENERAL_ERROR("Unable to create an EGL surface");
			return;
		}

		attr = 0;
		attribs[attr++] = EGL_CONTEXT_CLIENT_VERSION;
		attribs[attr++] = 2;
		attribs[attr++] = EGL_NONE;

		/* try to create a context */
		context = eglCreateContext(display, config, EGL_NO_CONTEXT, attribs);
		if (EGL_NO_CONTEXT == context)
		{
			MDE_GENERAL_ERROR("Unable to create an EGL context");
			return ;
		}
		
		/* bind it all  */
		if (!eglMakeCurrent(display, surface, surface, context))
		{
			MDE_GENERAL_ERROR("Unable to set the EGL context current");
			return;
		}

	
	}

	PlatformContext::PlatformContext(void* window)
	{
		MDE_GENERAL_ERROR("Creating contexts on an existing window does not make sense for this platform.");
	}

	PlatformContext::~PlatformContext()
	{
		eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	
		if (EGL_NO_DISPLAY != display)
		{
			if (NULL != context)
			{
				eglDestroyContext(display, context);
				context = NULL;
			}
			
			if (NULL != surface)
			{
				eglDestroySurface(display, surface);
				surface = NULL;
			}
			
			eglTerminate(display);
			display = EGL_NO_DISPLAY;
		}

		delete window;
	}

	void PlatformContext::setWindowStyle(bool maxButton, bool minButton)
	{
		// No windowing on arm-linux
		MDE_GENERAL_ERROR("Can not set window style on a window-less system (arm-linux)");
		return;
	}

	void PlatformContext::makeCurrent()
	{
		// Only one context can be valid at a time, this funciton doesn't need to do anything on arm-linux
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
		return (void*)display;
	}
	
	void* PlatformContext::getWindow()
	{
		return (void*)window;
	}
	
	bool PlatformContext::update()
	{
		eglSwapBuffers(display, surface);
		return true;
	}

	MDE::String PlatformContext::getClassName()
	{
		return "PlatformContext (ARM Linux implementation)";
	}
}
