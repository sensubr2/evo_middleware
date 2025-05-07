/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_LIBC_OUTPUT_STREAM_H_
#define _MDE_LIBC_OUTPUT_STREAM_H_

#include <mde/system/output_stream.h>

#include <stdio.h>

namespace MDEImpl
{	
	class LIBCOutputStream: public MDE::OutputStream
	{
#ifdef BRB_USE_POSIX_FILE_OP
        int file;
#else
		FILE* file;
#endif /* BRB_USE_POSIX_FILE_OP */
	protected:
		~LIBCOutputStream();
	public:
		LIBCOutputStream(MDE::String fileName);
		virtual void write_libc(void* src, unsigned int size1, unsigned int size2);
		virtual void flush();
		virtual MDE::String getClassName();
	};	
}

#endif //_MDE_LIBC_OUTPUT_STREAM_H_
