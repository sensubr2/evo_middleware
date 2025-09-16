/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "tdate.h"

#include "tdate_mtu_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef XTYPE_H
#else
#endif

/*===========================================================================*/
PUBFUNC void TDATE_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
XSTATUS TDATE_TimeArrived (void)
{
	XDEBUG_DEFINE_FUNC(TDATE_TimeArrived)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_GetCurrent( _out_ XTIME *pDate_time )
{
	XDEBUG_DEFINE_FUNC(TDATE_GetCurrent)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_GetCurrent(pDate_time);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_GetTimeZone( _out_ XLONG *pOffset )
{
	XDEBUG_DEFINE_FUNC(TDATE_GetTimeZone)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_GetTimeZone(pOffset);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTIME TDATE_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration )
{
	XDEBUG_DEFINE_FUNC(TDATE_Add)
	XTIME ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_Add(date_time, duration);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XLONG TDATE_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 )
{
	XDEBUG_DEFINE_FUNC(TDATE_Diff)
	XLONG ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_Diff(date_time1, date_time2);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
int TDATE_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 )
{
	XDEBUG_DEFINE_FUNC(TDATE_Compare)
	int ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_Compare(date_time1, date_time2);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time )
{
	XDEBUG_DEFINE_FUNC(TDATE_FromGregorian)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_FromGregorian(pGregorian, pDate_time);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian )
{
	XDEBUG_DEFINE_FUNC(TDATE_ToGregorian)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_ToGregorian(date_time, pGregorian);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time )
{
	XDEBUG_DEFINE_FUNC(TDATE_FromMJD)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_FromMJD(pMjd, pDate_time);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd )
{
	XDEBUG_DEFINE_FUNC(TDATE_ToMJD)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_ToMJD(date_time, pMjd);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_GetDST_Diff( _in_  XTIME date_time,
                           _out_ XLONG *pDST_Diff )
{
	XDEBUG_DEFINE_FUNC(TDATE_GetDST_Diff)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_GetDST_Diff(date_time, pDST_Diff);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_GetDST( _in_  XTIME date_time,
                      _out_ XBOOL      *pIs_DST )
{
	XDEBUG_DEFINE_FUNC(TDATE_GetDST)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_GetDST(date_time, pIs_DST);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS TDATE_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time )
{
	XDEBUG_DEFINE_FUNC(TDATE_ConvertToLocal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS:
			ret = TDATE_MTU_STUB_ConvertToLocal(utc_date_time, pLocal_date_time);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

                                                                
