/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef __PANOS_PRIVATE_H__
#define __PANOS_PRIVATE_H__

#ifdef WIN32
/* handle WIN32 when there will be a project */
#ifndef _HAVE_HANDLE
typedef void * HANDLE;
#define _HAVE_HANDLE
#endif

struct PANOS_SEM_t_tag {
	HANDLE sem;
};

#else

#include <sys/types.h>
#if defined(_DARWIN_C_SOURCE)
#include <semaphore.h>

struct PANOS_SEM_t_tag {
	sem_t *pSem;
	char *sem_name;
};

#else 
#include <semaphore.h>

struct PANOS_SEM_t_tag {
	sem_t sem;
};

#endif

#endif


#endif /* __PANOS_PRIVATE_H__ */
