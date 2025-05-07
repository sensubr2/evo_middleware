/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

/*
	This file contains all platform/api/compiler specific declaratons and
	definitions. This is the only file in the library where it is allowed
	with #ifdef	based on platform.
*/

#ifndef _MDE_PLATFORM_H_
#define _MDE_PLATFORM_H_

#define BRB_USE_POSIX_FILE_OP

//#define MDE_DEBUG_MODE


/**
	Win32 spesific code
*/
#ifdef MDE_OS_WIN32

	#define snprintf _snprintf

	#ifdef MDE_GL_OPENGL_2_0
		#ifndef _CRT_SECURE_NO_DEPRECATE
		#define _CRT_SECURE_NO_DEPRECATE
		#endif

		#include <windows.h>
		#include <khronos/EGL/egl.h>
		#include <khronos/GLES2/gl2.h>
		#include <khronos/GLES2/gl2ext.h>

	#endif //MDE_GL_OPENGL_2_0

	#ifdef GL_VERSION_1_1
		#error "OpenGL header file included - cannot guarantee that we won't call GL functions"
	#endif


	#ifdef MDE_GL_OPENGL_1_X
		#include <GL/gl.h>
		#include <GL/glu.h>
	#endif //MDE_GL_OPENGL_1_X

	#ifdef MDE_GL_OPENGLES_1_1
		#error "Unsupported MDE Configuration: OpenGLES not supported on Win32"
	#endif // MDE_GL_OPENGLES_1_1

	#ifdef MDE_GL_OPENGLES_2_0
		#error "Unsupported MDE Configuration: OpenGLES not supported on Win32"
	#endif // MDE_GL_OPENGLES_2_0
#endif

/**
	Linux specific code
*/
#ifdef MDE_OS_PC_LINUX

	#ifdef MDE_GL_OPENGL_2_0

		#include <X11/Xlib.h>
		#include <X11/Xutil.h>
		#include <X11/keysym.h>
		#include <khronos/EGL/egl.h>
		#include <khronos/GLES2/gl2.h>
		#include <khronos/GLES2/gl2ext.h>

		#ifndef GL_GLEXT_PROTOTYPES
			#define GL_GLEXT_PROTOTYPES
		#endif

	#endif //MDE_GL_OPENGL_2_0

#endif

/**
	Linux-based ARM-platform specific code
*/
// Added by ARU
#define MDE_PLATFORM_ARM_LINUX
#define MDE_GL_OPENGL_2_0

#ifdef MDE_PLATFORM_ARM_LINUX

	#include <cstdlib> // Needed by Khronos headers

	#ifdef MDE_GL_OPENGL_2_0
		#include <EGL/egl.h>
		#include <GLES2/gl2.h>
		#include <GLES2/gl2ext.h>

		#ifndef GL_GLEXT_PROTOTYPES
			#define GL_GLEXT_PROTOTYPES
		#endif

	#endif //MDE_GL_OPENGL_2_0

#endif

#include <mde/exceptions/exceptions.h>

#ifdef MDE_DISABLE_EXCEPTIONS
namespace MDE
{
	/**
		If exceptions are disabled, this global pointer will be set to non-NULL whenever an "exception" occurs.
		This is useful if you are using a compiler which doesn't support exceptions. You'll then need to check
		this pointer frequently (similar to frequently calling glGetError()). When the error is taken care of,
		set this pointer to NULL again. If exceptions are available and enabled, this ugly global pointer will
		not exist, and you can catch exceptions the regular way.
	*/
	extern Exception* last_exception;
}
#endif

#ifdef BRB_USE_POSIX_FILE_OP
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#endif /* BRB_USE_POSIX_FILE_OP */

/* BRB - 772 - Added type.h to suppress LONG, ULONG, etc datatype errors on compilation*/
//#include "type.h"
#if 0
typedef unsigned char       UBYTE;      /* Unsigned  8 bit quantity  */
typedef   signed char        BYTE;      /* Signed    8 bit quantity  */
typedef unsigned short int  USHORT;     /* Unsigned 16 bit quantity  */
typedef   signed short int   SHORT;     /* Signed   16 bit quantity  */
typedef unsigned long  int  ULONG;      /* Unsigned 32 bit quantity  */
typedef   signed long  int   LONG;      /* Signed   32 bit quantity  */
#endif /* #if 0 */

#ifndef MDE_DISABLE_EXCEPTIONS
#define MDE_THROW throw
#else
#define MDE_THROW MDE::last_exception =
#endif


#define MDE_DETAILED_ERROR(message) MDE_THROW MDE::Exception((message), __FUNCTION__, __FILE__, __LINE__);
#define MDE_GENERAL_ERROR(message) MDE_THROW MDE::Exception((message));
#define MDE_GL_ERROR(code) MDE_THROW MDE::GLException((code), __FUNCTION__, __FILE__, __LINE__);
#define MDE_FILE_NOT_FOUND(fileName) MDE_THROW MDE::FileNotFoundException((fileName));
#define MDE_IO_ERROR(message) MDE_THROW MDE::IOException((message));

#ifdef MDE_DEBUG_MODE
#define MDE_DEBUG_ASSERT(condition, message) if (!(condition)) MDE_GENERAL_ERROR(message);
#else
#define MDE_DEBUG_ASSERT(condition, message)
#endif

#define MDE_CHECK(condition, message) { if (!(condition)) MDE_GENERAL_ERROR(message); }

#define MDE_NOT_IMPLEMENTED MDE_DETAILED_ERROR("Function not implemented for this platform")

#ifdef MDE_DEBUG_MODE
#define MDE_CHECK_GL_ERROR { GLenum e = glGetError(); if (e != GL_NO_ERROR) MDE_GL_ERROR(e); }
#else
#define MDE_CHECK_GL_ERROR
#endif

#define MDE_PI 3.141593f

#define BRB_OVERRIDE_DEFAULT_ALLOCATOR_ddadsf
#ifdef __cplusplus
extern "C" {
#endif

	extern void *daVinciHEAP_allocate( int size, int user );
	extern void *daVinciHEAP_reallocate( void *base, int newsize );
	extern void daVinciHEAP_free( void *p );
    extern int printf ( const char * format, ... );
    extern  ssize_t write (int file, const void *buf,  size_t nbyte);
    extern  ssize_t read (int fildes, void *buf,   size_t nbyte);

#ifdef BRB_OVERRIDE_DEFAULT_ALLOCATOR

   inline void * operator new(size_t size)
   {
	   void *ptr = (void *)daVinciHEAP_allocate(size, 0);
	   return(ptr);
   };
   inline void operator delete(void *p)
   {
	   daVinciHEAP_free(p);
   };
#endif

#ifdef __cplusplus
   };
#endif


#endif //_MDE_PLATFORM_H_
