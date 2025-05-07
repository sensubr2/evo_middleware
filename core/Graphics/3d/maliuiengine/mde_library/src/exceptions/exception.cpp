/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include <mde/exceptions/exception.h>
#include <stdio.h>

extern "C"  void  exit(int);



namespace MDE
{
	Exception::Exception(String msg, String function, String file, int line)
	{
		message = msg + ": function '" + function + "' in file '" + file + "' at line '" + line + "'";
		#ifndef MDE_DISABLE_EXCEPTIONS
		printf("MaliError : %s, in function %s, file %s, line %d \n********************************\n", message.getCharString(), function.getCharString(), file.getCharString(), line);
		#endif

	}


	Exception::Exception(String msg)
	{
		message = msg;
		#ifndef MDE_DISABLE_EXCEPTIONS
		printf("MaliError : %s\n*********************************\n\n", message.getCharString());
		#endif

	}

	Exception::~Exception()
	{

	}

	String Exception::getMessage()
	{
		return message;
	}
}
