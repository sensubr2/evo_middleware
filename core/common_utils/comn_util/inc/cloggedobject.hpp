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
*  File Name			:	cloggedobject.hpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Definition of class CLoggedObject.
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

#ifndef CLOGGEDOBJECT_HPP
#define CLOGGEDOBJECT_HPP

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#include "basictypes.h"

extern "C" {

#ifndef MW_OTV
#include "apirtc.h"
#endif

#include "xporting.h"
#include "xdebug_external.h"
}


#ifdef WIN32
#include <time.h>
#else
#include "xt_t048.h"
#endif
#include "memhelper.h"
#include "cobject.hpp"

typedef enum LOG_LEVEL_ {

	E_LEVEL_OFF = 0,
	E_LEVEL_NOISE,
	E_LEVEL_INFO,
	E_LEVEL_SEVERE,
	E_LEVEL_FATAL

} LOG_LEVEL;

class CLoggedObject : public CObject {

public:

	CLoggedObject ();

	CLoggedObject (const char *pchName);

	CLoggedObject (const char *pchName, LOG_LEVEL level);

	CLoggedObject (LOG_LEVEL level);

	virtual ~CLoggedObject ();

	ULONG GetXDEBUGLevel (LOG_LEVEL level);

	// Print hex dump of buffer
	void PrintBuff (LOG_LEVEL level, unsigned char *pBuffer, ULONG size);

	// This method allows the caller to set the log level desired.
	void Log (LOG_LEVEL level, const char *format, ... );

	void Abort (char *fileName, int lineNum, const char *format, ...);

	// To set individual logging levels for each object
	void SetLogLevel (LOG_LEVEL level);

private:

	const char	*m_pObjName;
	LOG_LEVEL	m_currLogLevel;

	void GetCurrentLocalTimeString (char *str);

};

#endif
