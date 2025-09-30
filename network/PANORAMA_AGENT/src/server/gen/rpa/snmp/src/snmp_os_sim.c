/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Linux implementation of OS abstraction layer
	Created		: 03/03/2010
******************************************************************************/
#include <stdlib.h>
#include "snmp_os_abs.h"

#ifndef _PANORAMA_

#ifdef _MHA_

/**
 * @brief malloc wrapper
 */
void* abs_malloc (size_t size){
	return MhwMemAllocStatic (size);
}

/**
 * @brief free wrapper
 */
void abs_free (void* ptr){
	MhwMemFreeStatic (ptr);
}

#else // plain Linux

/**
 * @brief malloc wrapper
 */
void* abs_malloc (size_t size){
	return malloc(size);
}

/**
 * @brief free wrapper
 */
void abs_free (void* ptr){
	free(ptr);
}

#endif //_MHA_

#endif // _PANORAMA_

