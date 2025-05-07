/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_LIBC_FILE_SYSTEM_H_
#define _MDE_LIBC_FILE_SYSTEM_H_

#include <mde/system/file_system.h>



namespace MDEImpl
{
	class LIBCFileSystem: public MDE::FileSystem
	{
		MDE::String root;
	public:
		LIBCFileSystem(MDE::String root);
		virtual MDE::InputStream* createInputStream(MDE::String fileName);
		virtual MDE::OutputStream* createOutputStream(MDE::String fileName);
		virtual MDE::String getClassName();
	};
}

#endif //_MDE_LIBC_FILE_SYSTEM_H_
