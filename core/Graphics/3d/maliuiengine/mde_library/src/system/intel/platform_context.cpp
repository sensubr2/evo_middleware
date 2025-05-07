/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <sys/types.h>
#include "platform_context.h"
#include "egladapter.h"
#include <iostream>

namespace MDEImpl
{
    void PlatformContext::createGLContext(EGLContext l_context)
    {
		EGLContext rendering_context = EGLAdapter_GetDefaultEGLContext();
		if (EGLAD_STATUS_OK != EGLAdapter_CreateCtx(EGLAdapter_GetDefaultDisplay(), &context, EGLAdapter_GetDefaultConfig(), &rendering_context))
		{
			MDE_GENERAL_ERROR(( "PlatformContext::createGLContext: Error creating shared context \n"));
		}
    }


    PlatformContext::PlatformContext(unsigned int width, unsigned int height)
    {

//        static DV3_DALSurface * s_gfx_surface = NULL;
        static EGLSurface s_egl_surface = EGL_NO_SURFACE;
        this->width = width;
        this->height = height;


        EGLint configId = 0;

        eglBindAPI(EGL_OPENGL_ES_API);

        /* EGL init */
        display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (EGL_NO_DISPLAY == display)
        {
            MDE_GENERAL_ERROR("Unable to create EGL display");
            return;
        }

		surface = EGLAdapter_GetPrimaryEGLSurface();
        createGLContext(EGL_NO_CONTEXT);
    }

    PlatformContext::PlatformContext(void* window)
    {
        return;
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


        }

    }


    void PlatformContext::setWindowStyle(bool maxButton, bool minButton)
    {

        //Setting whether to disable the max-min buttons.
        MDE_NOT_IMPLEMENTED
        return;
    }

    void PlatformContext::makeCurrent()
    {

		if(surface != NULL)
        {
            if(!eglMakeCurrent (display, surface, surface, context))
            {
                MDE_GENERAL_ERROR("Cna't make current context 1");
                return;
            }
        }
        else
        {
            surface = eglGetCurrentSurface(EGL_DRAW);
            if(surface == NULL)
            {
                MDE_GENERAL_ERROR("Can't create the current surface");
                return;
            }
            if(!eglMakeCurrent (display, surface, surface, context))
            {
                MDE_GENERAL_ERROR("Cna't make current context 2");
                return;
            }
        }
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
        return NULL;
    }

    void* PlatformContext::getWindow()
    {
        return (void*)NULL;
    }

    bool PlatformContext::update()
    {

		EGLAdapter_SwapBuffers(display, surface);
        return true;

    }

    MDE::String PlatformContext::getClassName()
    {
        return "PlatformContext (MDE_OGLES20Emul implementation)";
    }
}
