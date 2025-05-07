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
*  File Name			:	csemaphore.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CSemaphore.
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

#ifndef CSEMAPHORE_HPP
#define CSEMAPHORE_HPP

extern "C" {
#include "xporting.h"
}
#include "cloggedobject.hpp"

class CSemaphore : public CLoggedObject {

	private:

	int	m_initStat;
	void *m_semHandle;
	unsigned long m_taskId;

	public:

	CSemaphore ();
	int Acquire ();
	int Release ();
};

#endif
