/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include <mde/exceptions/notsupportedexception.h>

namespace MDE
{
	NotSupportedException::NotSupportedException(String details)
			: Exception(String("Feature not supported by this implementation. ") + details)
		{

		}

	NotSupportedException::~NotSupportedException()
	{
	
	}
}
