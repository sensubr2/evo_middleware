/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_INPUT_STREAM_H_
#define _MDE_INPUT_STREAM_H_

#include <mde/system/object.h>
#include <mde/templates/string.h>

namespace MDE
{
	/**
		Abstract interace for readable streams of bytes.
		Can be created through FileSystem::createInputStream() or implemented by the user.
		@ingroup System
	*/
	class InputStream: public Object
	{
	public:
		/**
			Reads data from a input stream and writes it back to a buffer.
			@param dst Buffer to write the data to.
			@param size The size of each elements to read from the file.
			@param count The number of elements to read from the file.
			@returns The number of elements read.
			@throws Throws an FileNotFoundException if the file does not exist.
		*/
		virtual unsigned int read_libc(void* dst, unsigned int size, unsigned int count) = 0;

		/**
			Returns the length in bytes of the input stream.
			@return The length in bytes of the input stream.
		*/
		virtual unsigned int getLength() = 0;

		/**
			Returns the current position in the stream, in bytes.
			@return The current position in the stream, in bytes.
		*/
		virtual unsigned int getPosition() = 0;

		/**
			Moves current position to a specific byte position in the stream.
			@param position The position to move to.
		*/
		virtual void setPosition(unsigned int position) = 0;
	};
}

#endif //_MDE_INPUT_STREAM_H_
