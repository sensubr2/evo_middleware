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
*  File Name			:	cobject.hpp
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

#ifndef COBJECT_HPP
#define COBJECT_HPP

#include "basictypes.h"

class CObject {


	public:

	CObject ();

	CObject (char const * name);

	virtual ~CObject();

	static void operator delete (void *rawMemory);

	static void operator delete[] (void *rawMemory);

#ifdef ENABLE_LP64_SUPPORT
        static void* operator new (unsigned long int size);

        static void* operator new[] (unsigned long int size);

#else
	static void* operator new (unsigned int size);

	static void* operator new[] (unsigned int size);
#endif
	int operator==(const CObject &right) const;

	int operator!=(const CObject &right) const;

};

#endif
