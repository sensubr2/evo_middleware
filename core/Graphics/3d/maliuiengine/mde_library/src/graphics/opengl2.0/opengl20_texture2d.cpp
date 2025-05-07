/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "opengl20_texture2d.h"
#include "type.h"
#include "davincidebug.h"
#include <math.h>

typedef void* DAVINCI_MEM_HANDLE;
typedef unsigned int STATUS;
#define DAVINCI_HEAP_USER_BITMAP_LOADER_3D (26)
extern "C"  STATUS daVinciHEAP_releaseMoveableBlock(DAVINCI_MEM_HANDLE h);
extern "C" DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock(int size, int user);
extern "C" void *daVinciHEAP_lock(DAVINCI_MEM_HANDLE h);

namespace MDEImpl
{
    OpenGL20Texture2D::OpenGL20Texture2D()
    {
        glGenTextures(1, &handle);
        target = GL_TEXTURE_2D;
#ifdef MDE_ENABLE_MIPMAP_TEXTURE_MODEL        
        setFilterMode(GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR);
#else
        setFilterMode(GL_LINEAR, GL_LINEAR);
#endif

        MDE_CHECK_GL_ERROR
    }

    OpenGL20Texture2D::~OpenGL20Texture2D()
    {
        glDeleteTextures(1, &handle);
        glFlush();
        MDE_CHECK_GL_ERROR
    }

    GLuint OpenGL20Texture2D::getTarget()
    {
        return target;
    }

    GLuint OpenGL20Texture2D::getHandle()
    {
        return handle;
    }

    GLuint OpenGL20Texture2D::replaceHandle(GLuint newHandle)
    {
        GLuint replaced = handle;
        handle = newHandle;
        return replaced;
    }

    void OpenGL20Texture2D::setData(unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data)
    {
        glBindTexture(target, handle);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(target, mipLevel, pixelFormat, width, height, 0, pixelFormat, GL_UNSIGNED_BYTE, data);
        MDE_CHECK_GL_ERROR
    }

    void OpenGL20Texture2D::setFilterMode(GLenum magFilter, GLenum minFilter)
    {
        glBindTexture(target, handle);
        glTexParameteri(target, GL_TEXTURE_MAG_FILTER, magFilter);
        glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minFilter);
        glBindTexture(target, 0);
        MDE_CHECK_GL_ERROR
    }

    void OpenGL20Texture2D::setWrapMode(GLenum wrapMode)
    {
        glBindTexture(target, handle);
        glTexParameteri(target, GL_TEXTURE_WRAP_S, wrapMode);
        glTexParameteri(target, GL_TEXTURE_WRAP_T, wrapMode);
        glBindTexture(target, 0);
        MDE_CHECK_GL_ERROR
    }

    extern void build_mipmap(unsigned int& width, unsigned int& height, GLenum pixelFormat, void*& data);

    void OpenGL20Texture2D::buildMipmaps(unsigned int mipLevel, unsigned int width, unsigned int height,
                                            GLenum pixelFormat, void* data)
    {
        int level = mipLevel;
        setData(level, width, height, pixelFormat, data);
    
#ifdef MDE_ENABLE_MIPMAP_TEXTURE_MODEL   
        while (!((width == 1) && (height == 1))) 
        {
            level++;
            void* oldData = data;
            build_mipmap(width, height, pixelFormat, data);
            setData(level, width, height, pixelFormat, data);
            if (level > 1)
            {
                DBG((CVR_WRN, MOD_DV3D, "This needs to released ideally by pixmgr_dealloc()!!! Warning!!! oldData[0x%x] width[%d] height[%d]",
                                        oldData, width, height));
                //delete[] (char*) oldData;

            }
        }
#endif /* MDE_ENABLE_MIPMAP_TEXTURE_MODEL */        
    }

    MDE::String OpenGL20Texture2D::getClassName()
    {
        return "Texture2D (OpenGL20Texture2D)";
    }

}
