/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	CObject.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CObject.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#include "basictypes.h"
#include "memhelper.h"
#include "cobject.hpp"

CObject::CObject()
{
	;
}

CObject::~CObject()
{
	;
}

int CObject::operator == (const CObject &right) const
{
	return (&right == this);
}

int CObject::operator != (const CObject &right) const
{
	return (&right != this);
}

/* Add code for appropriate platform here */


void CObject::operator delete (void *rawMemory)
{
	free (rawMemory);
}

void CObject::operator delete[] (void *rawMemory)
{
	free (rawMemory);
}

#ifdef ENABLE_LP64_SUPPORT
void* CObject::operator new (unsigned long int size)
#else
void* CObject::operator new (unsigned int size)
#endif
{
	void *ptr = NULL;

	// Add specific check for '0' sized requests.

	if (0 == size)
		size = 1;

	ptr = malloc (size);

	return ptr;
}
#ifdef ENABLE_LP64_SUPPORT
void* CObject::operator new[] (unsigned long int size)
#else
void* CObject::operator new[] (unsigned int size)
#endif

{
	void *ptr = NULL;

	// Add specific check for '0' sized requests.

	if (0 == size)
		size = 1;

	ptr = malloc (size);

	return ptr;
}
