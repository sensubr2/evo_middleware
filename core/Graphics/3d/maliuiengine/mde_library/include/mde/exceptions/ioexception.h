/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#ifndef _MDE_IOEXCEPTION_H_
#define _MDE_IOEXCEPTION_H_

#include <mde/exceptions/exception.h>

namespace MDE
{

	/**
		Exception class for reporting general IO errors.
		@ingroup System
	*/
	class IOException: public Exception
	{
	public:
		/**
			Constructor, creates an exception that indicates an IO error.
			@param details Exception text message
		*/
		IOException(String details);

		/**
			Virtual destructor
		*/
		virtual ~IOException();
	};
}

#endif //_MDE_IOEXCEPTION_H_
