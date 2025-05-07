/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_FILE_SYSTEM_H_
#define _MDE_FILE_SYSTEM_H_

#include <mde/system/object.h>
#include <mde/system/input_stream.h>
#include <mde/system/output_stream.h>
#include <mde/templates/string.h>

namespace MDE
{
	/**
		Abstract interface for a virtual or native file system.
		Can be created through System::createFileSystem() or implemented by the user.
		@ingroup System
	*/
	class FileSystem: public Object
	{
	public:
		/**
			Creates a input stream for reading a specific file.
			@param fileName The file to open for reading.
			@return A pointer to a InputStream using the file.
		*/
		virtual InputStream* createInputStream(String fileName) = 0;

		/**
			Creates a output stream for writing a specific file.
			@param fileName The file to open for writing.
			@return A pointer to a OutputStream using the file.
		*/
		virtual OutputStream* createOutputStream(String fileName) = 0;

		/**
			Returns an interface to a subset of this file system, typically a subfolder.
			The default implementation of this function creates a file system which simply
			adds the path to the start of the file names requsted through it.
			@param path Path to subset/subfolder.
		*/
		virtual FileSystem* createSubsetFileSystem(String path);
	};
}

#endif //_MDE_FILE_SYSTEM_H_
