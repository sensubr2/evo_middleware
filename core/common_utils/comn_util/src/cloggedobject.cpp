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
*  File Name			:	cloggedObject.cpp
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

#include "cloggedobject.hpp"

CLoggedObject::CLoggedObject ()
{
	m_pObjName = NULL;
	m_currLogLevel = E_LEVEL_INFO;
}

CLoggedObject::CLoggedObject (const char *pchName)
{
	m_pObjName = pchName;
	m_currLogLevel = E_LEVEL_INFO;
}

CLoggedObject::CLoggedObject (const char *pchName, LOG_LEVEL level)
{
	m_pObjName = pchName;
	m_currLogLevel = level;
}

CLoggedObject::CLoggedObject (LOG_LEVEL level)
{
	m_pObjName = NULL;
	m_currLogLevel = level;
}

CLoggedObject::~CLoggedObject ()
{
	;
}

ULONG CLoggedObject::GetXDEBUGLevel (LOG_LEVEL level)
{
	ULONG xdbgLevel = XDEBUG_LEVEL_LOW_REPORT;

	switch (level) {

	case E_LEVEL_NOISE:
		xdbgLevel = XDEBUG_LEVEL_MSG;
		break;
	case E_LEVEL_INFO:
		xdbgLevel = XDEBUG_LEVEL_LOW_REPORT;
		break;
	case E_LEVEL_SEVERE:
		xdbgLevel = XDEBUG_LEVEL_WARNING;
		break;
	case E_LEVEL_FATAL:
		xdbgLevel = XDEBUG_LEVEL_FATAL;
		break;
	default:
		break;
	}

	return xdbgLevel;
}

void CLoggedObject::PrintBuff (LOG_LEVEL level, unsigned char *pBuffer, ULONG size)
{
#ifdef DBG_MODE
	int i, j, adjustedSize;
	UBYTE *pTempBuffer = NULL;

	do {

		if ((E_LEVEL_OFF == m_currLogLevel) || (level < m_currLogLevel))
			break;

		adjustedSize = size + (8 - (size %8));

		pTempBuffer = (UBYTE *) calloc (adjustedSize, sizeof (UBYTE));

		if (!pTempBuffer)
			break;

		memcpy ((void *)pTempBuffer, (void *) pBuffer, size);

		Log (level, "---- Start Of Buffer (%d) ---\n", size);

		for (i = 0; i < (adjustedSize / 8); i++) {

			j = i * 8;
		#ifdef PRINTF_SUPPORTED
			printf (
		#else
			XDEBUG_Printf (XDEBUG_G_MSP, GetXDEBUGLevel (level),
		#endif
			"%02x %02x %02x %02x %02x %02x %02x %02x\n",
			pBuffer [j],
			pBuffer [j + 1],
			pBuffer [j + 2],
			pBuffer [j + 3],
			pBuffer [j + 4],
			pBuffer [j + 5],
			pBuffer [j + 6],
			pBuffer [j + 7]);
		}

		Log (level, "---- End of Buffer ---\n");

		free (pTempBuffer);

	} while (FALSE);
#endif
}

// This method allows the caller to set the log level desired.
void CLoggedObject::Log (LOG_LEVEL level, const char *format, ... )
{
#ifdef DBG_MODE
	char dbgBuffer[2048];
	va_list argptr;
	unsigned long xdbgLevel = XDEBUG_LEVEL_LOW_REPORT;

	do {

		if ((E_LEVEL_OFF == m_currLogLevel) || (level < m_currLogLevel))
			break;

		if (m_pObjName)
			sprintf (dbgBuffer, "DBG: %u: %s:", X_NDS_OS_Get_Task_Handle(), m_pObjName);
		else
			sprintf (dbgBuffer, "DBG: %u: ", X_NDS_OS_Get_Task_Handle());

		GetCurrentLocalTimeString(dbgBuffer + strlen (dbgBuffer));

		va_start(argptr, format);
		vsprintf(dbgBuffer + strlen (dbgBuffer), format, argptr);
		va_end(argptr);

		strcat (dbgBuffer, "\n");

	#ifdef PRINTF_SUPPORTED
		printf ("\n %s",dbgBuffer);
	#else

		// Older MSP versions relied on XMW_Printf ()
		//XMW_Printf((UBYTE *)dbgBuffer);

		XDEBUG_Printf(XDEBUG_G_MSP, GetXDEBUGLevel (level), "%s", dbgBuffer);
	#endif

	} while (FALSE);
#endif
}

void CLoggedObject::Abort (char *fileName, int lineNum, const char *format, ... )
{

#ifdef DBG_MODE
	char dbgBuffer[256];
	va_list argptr;

	va_start(argptr, format);
	vsprintf(dbgBuffer, format, argptr);
	va_end(argptr);

	XDEBUG_Abort (1, dbgBuffer, fileName, lineNum);
#endif

}

void CLoggedObject::GetCurrentLocalTimeString (char *str)
{
    static USHORT counter = 0;

#ifndef MW_OTV

	unsigned int hours, mins, secs;

#ifndef WIN32

	NDS_TIME currTime;

	if (OK == APIGetLocalNdsCurrentTime (&currTime)) {

		secs = currTime.mutc % 60;
		currTime.mutc /= 60;
		mins = currTime.mutc % 60;
		hours = currTime.mutc / 60;
	}
	else {

		hours = mins = secs = 0;
	}

#else

	time_t timer;
	struct tm *ptm;

	timer = time(NULL);
	ptm = localtime (&timer);

	hours = ptm->tm_hour;
	mins = ptm->tm_min;
	secs = ptm->tm_sec;

#endif

	sprintf(str, "%02u:%02u:%02u-%05u ", hours, mins, secs, ++counter);

#else

	sprintf (str, "%u-%05u ", X_NDS_OS_Get_Time_In_Ticks (), ++counter);

#endif

	return;
}

// To set individual logging levels for each object
void CLoggedObject::SetLogLevel (LOG_LEVEL level)
{
	m_currLogLevel = level;
}
