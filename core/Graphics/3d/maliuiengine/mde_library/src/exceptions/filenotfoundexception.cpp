/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include <mde/exceptions/filenotfoundexception.h>

namespace MDE
{
	FileNotFoundException::FileNotFoundException(String fileName) : IOException(String("File not found: ") + fileName)
	{			
	
	}

	FileNotFoundException::~FileNotFoundException()
	{
	}
}
