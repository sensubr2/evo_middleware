/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#ifndef _MDE_FILENOTFOUNDEXCEPTION_H_
#define _MDE_FILENOTFOUNDEXCEPTION_H_

#include <mde/exceptions/ioexception.h>

namespace MDE
{
	/**
		Exception class for reporting files not found.
		@ingroup System
	*/
	class FileNotFoundException: public IOException
	{
	public:
		/**
			Default constructor.
			@param fileName name of the file that couldn't be found.
		*/
		FileNotFoundException(String fileName);

		/**
			Virtual destructor
		*/
		virtual ~FileNotFoundException();
	};

}
#endif //_MDE_FILENOTFOUNDEXCEPTION_H_
