/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_OUTPUT_STREAM_H_
#define _MDE_OUTPUT_STREAM_H_

#include <mde/system/object.h>
#include <mde/templates/string.h>

namespace MDE
{
	/**
		Abstract interface for writeable streams of bytes.
		Can be created through FileSystem::createOutputStream() or implemented by the user.
		@ingroup System
	*/
	class OutputStream: public Object
	{
	public:
		/**
			Reads data from a buffer and writes it to a output stream. 
			If the file does not exist, it will be created. If the file cannot
			be opened or created an exception is thrown.
			@param src The buffer to read data from.
			@param size The size of each element to write.
			@param count The number of elements to write.
			@throws Throws an IOException if the file cannot be opened. 
		*/
		virtual void write_libc (void* src, unsigned int size, unsigned int count) = 0;

		/**
			Flushes the interal data buffer if any. This forces a write to the file system.
		*/
		virtual void flush() = 0;
	};

}

#endif //_MDE_OUTPUT_STREAM_H_
