/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_LIBC_INPUT_STREAM_H_
#define _MDE_LIBC_INPUT_STREAM_H_

#include <mde/system/input_stream.h>

#include <stdio.h>

namespace MDEImpl
{
	class LIBCInputStream: public MDE::InputStream
	{
#ifdef BRB_USE_POSIX_FILE_OP
        int file;
#else
		FILE* file;
#endif /* BRB_USE_POSIX_FILE_OP */
	protected:
		~LIBCInputStream();
	public:
		LIBCInputStream(MDE::String fileName);		

		/**
		 * 
		 * @return the number of elements of size size1 read.
		 */
		virtual unsigned int read_libc(void* dst, unsigned int size1, unsigned int size2);
		virtual unsigned int getLength();
		virtual unsigned int getPosition();
		virtual void setPosition(unsigned int position);
		virtual MDE::String getClassName();
	};
}

#endif //_MDE_LIBC_INPUT_STREAM_H_
