/* Copyright(c) 2006 EXPWAY
  author : Alexey Egiazarov
*/

#include "EwOSAL_memory.h"

#if defined(WIN32)
	#include <stdlib.h>
#else
	#include <stdlib.h>
#endif

//-------------------------------------------------------------------------------------

void * Ewmalloc(unsigned long size)
{
	return malloc(size);
}

//-------------------------------------------------------------------------------------

void Ewfree(void *buffer)
{
	free(buffer);
}

//-------------------------------------------------------------------------------------

void * Ewrealloc(void *buffer, unsigned long size)
{
	return realloc(buffer, size);
}

//-------------------------------------------------------------------------------------

void * Ewcalloc(unsigned long size1, unsigned long size2)
{
	return calloc(size1, size2);
}
//-------------------------------------------------------------------------------------
