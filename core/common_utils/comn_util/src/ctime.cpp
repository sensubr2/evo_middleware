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
*  File Name			:	ctime.cpp
*  Author				:	R.Vijay
*  Originated			:	01/04/2008
*
*  Description			:	Implementation of class CTime
*							(To provide Add,Sub & Compare functionalities)
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  Apr 01, 2008		1.00		vijayr			Initial version
*
******************************************************************************/

#include "ctime.hpp"

#define MAX_TIME_STR	(15)
#define ABS(x)  ((x) < 0 ? -(x) : (x))


CTime CTime::GetCurrentTime ()
{
	CTime localTime;

#ifdef MW_CORE

	STATUS stat;
	NDS_TIME ndsTime = {0};
	ULONG ansiTime = 0;
	ULONG timeInMS = 0;
	USHORT date = 0;

	/* ULive02240310 - milli seconds resolution is also filled */
	do {
		stat = APIGetLocalNdsCurrentTimeInMs(&date, &timeInMS);

		if (stat != OK)
			break;

		localTime.m_xTime.milli = timeInMS % MILLI_PER_SEC;

		timeInMS /= MILLI_PER_SEC;

		ndsTime.mjd += date;
		ndsTime.mutc = timeInMS;

		if(timeInMS >= SECS_PER_DAY)
		{
			ndsTime.mjd += (timeInMS / SECS_PER_DAY);
			ndsTime.mutc = timeInMS % SECS_PER_DAY;
		}

		stat = APINdsTimeToAnsiTimeType(&ndsTime, &ansiTime);

		if (stat != OK) {
			localTime.m_xTime.milli = 0;	
			break;	
		}

		localTime.m_xTime.time = ansiTime;
	
	} while (FALSE);


#else

	XSTATUS status;

	do {
		
		status = XUTIL_TDATE_GetCurrent (&localTime.m_xTime);

		if (status != XSTATUS_OK) {
			localTime.m_xTime.time = 0;
			localTime.m_xTime.milli = 0;
			break;
		}

	} while (FALSE);

#endif

	return localTime;
}

CTime::CTime ()
{
	m_xTime.time = 0;
	m_xTime.milli = 0;
}

CTime::CTime (const XTIME initTime)
{
	m_xTime = initTime;

	// Assume XTIME always has millisecs rounded off..
}

CTime::CTime (const CTime& initTime)
{
	m_xTime = initTime.m_xTime;
}

CTime::CTime (ULONG secs, ULONG msecs)
{
	m_xTime.time = secs;
	m_xTime.milli = msecs;

	// Assume msecs is rounded off..
}

ULONG CTime::GetSeconds () const
{
	return m_xTime.time;
}

ULONG CTime::GetMilliSeconds () const
{
	return m_xTime.milli;
}

char* CTime::ToChar ()
{
	static char strTime[MAX_TIME_STR];

	ULONG hours, mins, secs;
	ULONG dayTime = m_xTime.time % SECS_PER_DAY;

	secs = dayTime % SECS_PER_MIN;
	dayTime /= SECS_PER_MIN;
	mins = dayTime % MINS_PER_HOUR;
	hours = dayTime / MINS_PER_HOUR;

	sprintf(strTime, "%02u:%02u:%02u", hours, mins, secs);

	return strTime;
}

CTime::operator XTIME () const
{
	return m_xTime;
}

CTime& CTime::operator += (XDURATION duration)
{
	XTIME orgTime = m_xTime;

	do {
		// duration is always in msecs.
		m_xTime.milli += (duration % MILLI_PER_SEC);
		m_xTime.time += (duration / MILLI_PER_SEC) + (m_xTime.milli / MILLI_PER_SEC);
		m_xTime.milli %= MILLI_PER_SEC;

		if (m_xTime.time >= orgTime.time)
			break;

	#ifdef DBG_MODE
		XDEBUG_Abort (1, "Overflow error on xduration addition!!!", __FILE__, __LINE__);
	#endif

		m_xTime.time = m_xTime.milli = 0;

	} while (FALSE);

	return (*this);
}

CTime& CTime::operator -= (XDURATION duration)
{
	do {

		if ((m_xTime.time <= (duration / MILLI_PER_SEC)) &&
			(m_xTime.milli < (duration % MILLI_PER_SEC))) {

		#ifdef DBG_MODE
			XDEBUG_Abort (1, "Underflow error on xduration subtraction!!!", __FILE__, __LINE__);
		#endif

			m_xTime.time = m_xTime.milli = 0;
			break;
		}

		if (m_xTime.milli > (duration % MILLI_PER_SEC))
			m_xTime.milli -= (duration % MILLI_PER_SEC);
		else {
			m_xTime.time --;
			m_xTime.milli += MILLI_PER_SEC;
			m_xTime.milli -= (duration % MILLI_PER_SEC);
		}

		m_xTime.time -= (duration / MILLI_PER_SEC);

	} while (FALSE);

	return (*this);
}

const CTime CTime::operator + (XDURATION duration) const
{
	CTime result(m_xTime);

	result += duration;

	return result;
}

const CTime CTime::operator - (XDURATION duration) const
{
	CTime result(m_xTime);

	result -= duration;

	return result;
}

XDURATION CTime::operator - (CTime& rhs) const
{
	XDURATION offset = 0;

	do {

		if (ABS(m_xTime.time - rhs.GetSeconds ()) > (XDURATION_MAX / MILLI_PER_SEC)) {

		#ifdef DBG_MODE
			XDEBUG_Abort (1, "Underflow error!!!", __FILE__, __LINE__);
		#endif
			break;
		}

		offset = (m_xTime.time - rhs.GetSeconds ()) * MILLI_PER_SEC;
		offset += (m_xTime.milli - rhs.GetMilliSeconds ());

	} while (FALSE);

	return offset;
}

CTime& CTime::operator = (const CTime& rhs)
{
	m_xTime = (XTIME) rhs;
	return (*this);
}

BOOL CTime::operator == (const CTime& rhs) const
{
	BOOL retval = FALSE;

	do {

		if (m_xTime.time != rhs.GetSeconds ())
			break;

		if (m_xTime.milli != rhs.GetMilliSeconds ())
			break;

		retval = TRUE;

	} while (FALSE);

	return retval;
}

BOOL CTime::operator == (const ULONG rhs) const
{
	BOOL retval = FALSE;

	do {

		if (m_xTime.time != rhs)
			break;

		if (m_xTime.milli != 0)
			break;

		retval = TRUE;

	} while (FALSE);

	return retval;
}

BOOL CTime::operator >= (const CTime& rhs) const
{
	BOOL retval = TRUE;

	do {

		if (m_xTime.time > rhs.GetSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.time < rhs.GetSeconds ()) {

			retval = FALSE;
			break;
		}

		if (m_xTime.milli > rhs.GetMilliSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.milli < rhs.GetMilliSeconds ()) {

			retval = FALSE;
			break;
		}

	} while (FALSE);

	return retval;
}

BOOL CTime::operator <= (const CTime& rhs) const
{
	BOOL retval = TRUE;

	do {

		if (m_xTime.time < rhs.GetSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.time > rhs.GetSeconds ()) {

			retval = FALSE;
			break;
		}

		if (m_xTime.milli < rhs.GetMilliSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.milli > rhs.GetMilliSeconds ()) {

			retval = FALSE;
			break;
		}

	} while (FALSE);

	return retval;

}

BOOL CTime::operator > (const CTime& rhs) const
{
	BOOL retval = FALSE;

	do {

		if (m_xTime.time > rhs.GetSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.time < rhs.GetSeconds ()) {

			retval = FALSE;
			break;
		}

		if (m_xTime.milli > rhs.GetMilliSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.milli < rhs.GetMilliSeconds ()) {

			retval = FALSE;
			break;
		}

	} while (FALSE);

	return retval;
}

BOOL CTime::operator < (const CTime& rhs) const
{
	BOOL retval = FALSE;

	do {

		if (m_xTime.time < rhs.GetSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.time > rhs.GetSeconds ()) {

			retval = FALSE;
			break;
		}

		if (m_xTime.milli < rhs.GetMilliSeconds ()) {

			retval = TRUE;
			break;
		}

		if (m_xTime.milli > rhs.GetMilliSeconds ()) {

			retval = FALSE;
			break;
		}

	} while (FALSE);

	return retval;
}

CTime::~CTime ()
{
	;
}
