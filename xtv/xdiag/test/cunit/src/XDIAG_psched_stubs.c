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
#include "x37_psched.h"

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

#ifdef __cplusplus
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(_in_ XQUOTA_ID id,
				      _out_ XULONG* pSize                                       )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_GetMaxSizeInKB)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			*pSize = 1000;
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
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(_in_ XQUOTA_ID id,
				       _out_ XULONG* pSize                                     )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_GetFreeSizeInKB)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			*pSize = 5000000;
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
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(_in_ XQUOTA_ID id,
				       _out_ XULONG* pSize                                     )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_GetUsedSizeInKB)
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
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* pDuration                         )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_GetMaxSizeInSeconds)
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
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_ID id,
		       		  	    _out_ XDURATION* pDuration                         )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_GetFreeSizeInSeconds)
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
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(_in_ XQUOTA_ID id,
				  	    _out_ XDURATION* pDuration                        )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_GetUsedSizeInSeconds)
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
PUBFUNC XSTATUS XQUOTA_IsPresent (_in_ XQUOTA_ID quota_id,
                                  _out_ XBOOL* pIs_present                              )
{
	XDEBUG_DEFINE_FUNC(XQUOTA_IsPresent)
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
PUBFUNC XSTATUS XQUOTA_GetPartHandle(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_in_ XQUOTA_ID id,
									_out_ XQUOTA_PART_HANDLE *part)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetPartHandle)
		XSTATUS ret;
		
		memset(&ret, 0, sizeof(ret));
		
		XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
		switch (StubType)
		{
			case E_XTV_STUBS_TYPE_ASSERT:
				XDEBUG_ASSERT(0);
				break;
			case E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION:
				*part = 12345;
				break;
			default :
				XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
				XDEBUG_ASSERT(0);
				break;
		}
		
		return ret;
}

#ifdef __cplusplus
#endif

                                                                
