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
#include "ctlg.h"

#include "ctlg_tr_stubs.h"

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

#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
#endif
#ifndef CATALOG_SIM_EXPOSE_FILE_NAME
#endif 
#ifdef RECORD_EXTENSIONS
#endif
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
#endif
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
#ifdef SKY_TEMPORARY_PROPERTIES
#endif
#endif
	 #ifndef E_XCATALOG_PROP_IS_QUOTA_RESERVED
#endif 
#ifdef RECORD_EXTENSIONS
#endif
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#endif
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#endif	
#ifdef CATALOG_TEST
#endif 
 #ifndef E_XFILTER_STRATEGY_CIMP
#endif 

/*===========================================================================*/
PUBFUNC void CTLG_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_Init (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_Init)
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
PUBFUNC  XSTATUS CATALOG_Term (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_Term)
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
PUBFUNC XSTATUS CATALOG_ReceiveMessage (XMSG *msg,
										XBOOL *b_used)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ReceiveMessage)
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
PUBFUNC XSTATUS CATALOG_AddItemInternal (_in_  XCATHANDLE			cat_handle,
										 _out_ XPROGHANDLE			*pProg_handle,
										 _in_  XLOCATOR_EVENT		*pEvent_ref,
										 _in_  XTIME				*pTime,
										 _in_  XDURATION			duration,
										 _in_  XBOOKING_STRATEGY	strategy,
                                         _in_  XPVR_RB_HANDLE		pvrRbHandle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_AddItemInternal)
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
PUBFUNC XSTATUS XCATALOG_SetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ const MW_CACHED_PRIVATE_DATA *pData)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetCachedData)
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
PUBFUNC XSTATUS XCATALOG_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetExtendedData)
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
PUBFUNC XSTATUS XCATALOG_GetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _out_ MW_CACHED_PRIVATE_DATA *pData)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetCachedData)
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
PUBFUNC XSTATUS XCATALOG_GetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _out_ MW_EXTENDED_PRIVATE_DATA *pData )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetExtendedData)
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
PUBFUNC  XSTATUS CATALOG_SetPropDataInternal(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XCDATA *data,
											 XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropDataInternal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			CATALOG_TR_STUB_SetPropDataInternal(cat_handle, prog_handle, prop_num, data, do_commit);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropStringInternal(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XUCHAR *str,
											  XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropStringInternal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			CATALOG_TR_STUB_SetPropStringInternal(cat_handle, prog_handle, prop_num, str, do_commit);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropNumberInternal (XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XCATALOG_PROP prop_num _in_,
											   XULONG val _in_,
											   XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropNumberInternal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			CATALOG_TR_STUB_SetPropNumberInternal(cat_handle, prog_handle, prop_num, val, do_commit);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropBooleanInternal(XCATHANDLE cat_handle _in_,
                                               XPROGHANDLE prog_handle _in_,
                                               XCATALOG_PROP prop_num _in_,
                                               XBOOL val _in_,
                                               XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropBooleanInternal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			CATALOG_TR_STUB_SetPropBooleanInternal(cat_handle, prog_handle, prop_num, val, do_commit);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropXI64Internal(XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XCATALOG_PROP prop_num _in_,
											   XI64*	pVal _in_,
											   XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropXI64Internal)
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
PUBFUNC  XSTATUS CATALOG_CommitDeleteItemInternal(XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG delete_strategy)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CommitDeleteItemInternal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			CATALOG_TR_STUB_CommitDeleteItemInternal(cat_handle, prog_handle, delete_strategy);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS CATALOG_ApproxedFreeQuotaInternal (XCATHANDLE cat_handle,
                                           XBOOL addDeleted,
                                           XBOOL removeBooked,
                                           XQUOTA_ID quota_id,
                                           XULONG *size)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ApproxedFreeQuotaInternal)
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
PUBFUNC XSTATUS CATALOG_IsSaveRequestFromRBInternal (_in_ XCATHANDLE    hCatalog ,
													 _in_ XPROGHANDLE hProgram ,
													 _out_ XBOOL	*pbRecordRequested)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsSaveRequestFromRBInternal)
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
PUBFUNC XSTATUS CATALOG_SetTempSRBInternal (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											_in_ XBOOL bTempSRB )
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetTempSRBInternal)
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
PUBFUNC  XSTATUS CATALOG_IsTempSRBInternal (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XBOOL *b_TempSaveReviewBuffer)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsTempSRBInternal)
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
PUBFUNC  XSTATUS CATALOG_Run (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_Run)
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
PUBFUNC XSTATUS CATALOG_TimeArrived(void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_TimeArrived)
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
PUBFUNC XSTATUS CATALOG_DeleteCleanup (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DeleteCleanup)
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
PUBFUNC XSTATUS CATALOG_DeleteFailedAndHideEventsFile (void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DeleteFailedAndHideEventsFile)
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
PUBFUNC  XSTATUS CATALOG_IsToBeDeletedItem(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOL *is_to_del)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsToBeDeletedItem)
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
PUBFUNC  XSTATUS CATALOG_FilterSort(XCATHANDLE cat_handle,
									filterFUNC filter,
									sortFUNC sort)
{
	XDEBUG_DEFINE_FUNC(CATALOG_FilterSort)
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
PUBFUNC XSTATUS CATALOG_GetFilterSort (XCATHANDLE cat_handle,
									   filterFUNC *filter,
									   sortFUNC *sort)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetFilterSort)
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
PUBFUNC XSTATUS CATALOG_CleanFilterSort (XCATHANDLE cat_handle,
										 XBOOL b_filter,	
										 XBOOL b_sort)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CleanFilterSort)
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
PUBFUNC  XSTATUS CATALOG_FindFirst (XCATHANDLE cat_handle,
									sortFUNC sort,
									XPROGHANDLE *prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_FindFirst)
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
PUBFUNC  XSTATUS CATALOG_FindNext (XCATHANDLE cat_handle,
								   sortFUNC sort,
								   XPROGHANDLE prog_old,
								   XINFOPROGHANDLE *prog_new)
{
	XDEBUG_DEFINE_FUNC(CATALOG_FindNext)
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
PUBFUNC XSTATUS CATALOG_FindPrev (XCATHANDLE cat_handle,
								  sortFUNC sort,
								  XPROGHANDLE prog_old,
								  XINFOPROGHANDLE *prog_new)
{
	XDEBUG_DEFINE_FUNC(CATALOG_FindPrev)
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
PUBFUNC XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetChangesLoop)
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
PUBFUNC XSTATUS CATALOG_IsChangesLoop (XBOOL *is_loop)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsChangesLoop)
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
PUBFUNC XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ChangeLoopCommit)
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
PUBFUNC XSTATUS  CATALOG_CommitItem (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 E_COMMIT_TYPE type)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CommitItem)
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
PUBFUNC  XSTATUS CATALOG_IsHiddenItem  (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XBOOL *ishidden)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsHiddenItem)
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
PUBFUNC  XSTATUS CATALOG_IsDisappearedItem  (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XBOOL *is_disappeared)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsDisappearedItem)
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
#ifdef RECORD_EXTENSIONS

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetREXState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_REX_STATE *pProgram_rex_state)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetREXState)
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
 #endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetHandle)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = CATALOG_TR_STUB_GetHandle(cat_handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ComputeBitrates (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *max_bitrate,
											XULONG *ave_bitrate)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ComputeBitrates)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = CATALOG_TR_STUB_ComputeBitrates(cat_handle, prog_handle, max_bitrate, ave_bitrate);
			break;


		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_OpenPSCCatalog (XCATHANDLE *cat_handle,
										filterFUNC filter,
										sortFUNC sort,
										XUCHAR *cat_name)
{
	XDEBUG_DEFINE_FUNC(CATALOG_OpenPSCCatalog)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			CATALOG_TR_STUB_OpenPSCCatalog(cat_handle, filter, sort, cat_name);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddLinkedEvent (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										CATALOG_LINKED_INFO *info)
{
	XDEBUG_DEFINE_FUNC(CATALOG_AddLinkedEvent)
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
PUBFUNC XSTATUS CATALOG_deleteRecordFile (XCATHANDLE cat_handle _in_ ,
										  XPROGHANDLE prog_handle _in_,
										  XBOOL			ignoreRB)
{
	XDEBUG_DEFINE_FUNC(CATALOG_deleteRecordFile)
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
PUBFUNC XSTATUS CATALOG_DisplayInternal (XCATHANDLE cat_handle,
										 XBOOL is_full)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DisplayInternal)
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
PUBFUNC XSTATUS CATALOG_DisplayProg (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DisplayProg)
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
PUBFUNC XSTATUS CATALOG_ShortDisplayProg (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ShortDisplayProg)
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
PUBFUNC  XSTATUS CATALOG_GetSize(XCATHANDLE cat_handle,
								 XULONG *num)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetSize)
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
PUBFUNC XSTATUS CATALOG_CloseClientCatalogs(XCLIENT_ID clientID _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CloseClientCatalogs)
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
PUBFUNC XSTATUS CATALOG_GetItemBookingClient(XPROGRAM_ID prog_id,
											 XCLIENT_ID *client_id)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetItemBookingClient)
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
PUBFUNC XSTATUS CATALOG_SetEventRef (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_,
									 XLOCATOR_EVENT event_ref _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetEventRef)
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
PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XLOCATOR_EVENT *event_ref)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetEventRef)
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
#ifdef PURCHASE_FROM_DISK

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetCAPurchasePacket (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XUCHAR *purchase_packet,
											 XULONG purchase_packet_length)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetCAPurchasePacket)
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
PUBFUNC XSTATUS CATALOG_GetCAPurchasePacket (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XUCHAR *purchase_packet,
											 XULONG *purchase_packet_length)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetCAPurchasePacket)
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
 #endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetLinkedNetworkIDs (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XPROGHANDLE next_prog_handle _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetLinkedNetworkIDs)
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
PUBFUNC XSTATUS CATALOG_WriteToDisk (XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_WriteToDisk)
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
PUBFUNC XSTATUS CATALOG_GetManualRecordLinkedInfo (XCATHANDLE cat_handle,
												   XPROGHANDLE prog_handle,
												   CATALOG_LINKED_INFO *info)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetManualRecordLinkedInfo)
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
PUBFUNC XSTATUS CATALOG_AdjustManualRecordItemsTimeZone(XDURATION dst _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_AdjustManualRecordItemsTimeZone)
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
PUBFUNC XSTATUS CATALOG_AddManualLinkedEvent (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_AddManualLinkedEvent)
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
PUBFUNC  XBOOL CATALOG_IsReviewBuffer (XCATHANDLE cat_handle _in_,
									   XPROGHANDLE prog_handle _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsReviewBuffer)
	XBOOL ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = CATALOG_TR_STUB_IsReviewBuffer(cat_handle, prog_handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC  XBOOL CATALOG_IsReviewBufferItemByProgId (XPROGRAM_ID prog_id _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsReviewBufferItemByProgId)
	XBOOL ret;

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
PUBFUNC XSTATUS CATALOG_AddReviewBuffer(XCATHANDLE		cat_handle,
                                        XPROGHANDLE		*prog_handle,
                                        XLOCATOR_EVENT	*event_ref,
										XPVR_RB_HANDLE	pvrRbHandle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_AddReviewBuffer)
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
PUBFUNC  XSTATUS CATALOG_SetTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XBOOL	TempPlayedRb _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetTempPlayedRbItem)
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
PUBFUNC  XSTATUS CATALOG_IsTempPlayedRbItem (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XBOOL * TempPlayedRb)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsTempPlayedRbItem)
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
PUBFUNC XSTATUS CATALOG_SetDefaultBGStrategy (_in_ XCATHANDLE		cat_handle,
										   _in_ XPROGHANDLE		prog_handle  )
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetDefaultBGStrategy)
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
PUBFUNC XSTATUS CATALOG_SetIsReviewBuffer (_in_ XCATHANDLE hCatalog ,
										   _in_ XPROGHANDLE hProgram ,
										   _in_ XPVR_RB_HANDLE pvrRbHandle,
										   _in_ XBOOL bIsReviewBuffer)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetIsReviewBuffer)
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
PUBFUNC XSTATUS CATALOG_SetSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _in_ XBOOL bRecordRequested )
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetSaveRequestFromRB)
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
PUBFUNC  XSTATUS CATALOG_IsSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _out_ XBOOL *pbRecordRequested )
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsSaveRequestFromRB)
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
PUBFUNC XSTATUS CATALOG_IsLiveItem (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL *isLive)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsLiveItem)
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
PUBFUNC XSTATUS CATALOG_GetProgStartGuardTime (XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XDURATION* start_guard_time)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgStartGuardTime)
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
PUBFUNC XSTATUS CATALOG_GetProgStopGuardTime (XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XDURATION* stop_guard_time)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgStopGuardTime)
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
PUBFUNC XSTATUS CATALOG_GetProgStartAutoGuardTime(
	_in_  XCATHANDLE cat_handle,
	_in_  XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_start_guard_time)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgStartAutoGuardTime)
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
PUBFUNC XSTATUS CATALOG_GetProgEndAutoGuardTime(
    _in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_end_guard_time)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgEndAutoGuardTime)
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
PUBFUNC XSTATUS CATALOG_GetProgramFileName(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgramFileName)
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
PUBFUNC XSTATUS CATALOG_IsPscCatalog(XCATHANDLE cat_handle,
									 XBOOL *is_psc)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsPscCatalog)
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
PUBFUNC XSTATUS CATALOG_CloseProgramHandles (XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CloseProgramHandles)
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
PUBFUNC XSTATUS CATALOG_DeleteItem(XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DeleteItem)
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
PUBFUNC XSTATUS CATALOG_UndeleteItem(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_UndeleteItem)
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
PKGFUNC XSTATUS CATALOG_SetFailedEvent(_in_ XCATHANDLE cat_handle ,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ XRECORD_REASON reason,
									   _in_	XREC_REASON_POLICY	policy)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetFailedEvent)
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
PKGFUNC XSTATUS CATALOG_ConvertProgramIdToFileName (_in_  XPROGRAM_ID prog_id,
                                                    _out_ XSTRING file_name)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ConvertProgramIdToFileName)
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
PUBFUNC XSTATUS CATALOG_IsSavedOrSaveingItemFromRB (_in_ XCATHANDLE         hCatalog ,
													_in_ XPROGHANDLE		hProgram ,
													_out_ XBOOL				*pbRecordRequested )
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsSavedOrSaveingItemFromRB)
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
PUBFUNC XSTATUS CATALOG_IsFileNameInCatalog(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGRAM_ID prog_id,
                                            _in_ XUCHAR * FileName,
                                            _out_ XBOOL * b_isFileInUse)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsFileNameInCatalog)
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
PUBFUNC XSTATUS CATALOG_IsFileNameInViewedCatalog(_in_ XCATHANDLE cat_handle,
                                                  _in_ XPROGRAM_ID prog_id,
                                                  _in_ XUCHAR * FileName,
                                                  _out_ XBOOL * b_isFileInUse)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsFileNameInViewedCatalog)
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
PUBFUNC XSTATUS CATALOG_DeleteGhostFiles(_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_DeleteGhostFiles)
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
PUBFUNC XBOOL CATALOG_GetIsBookingDisabled(void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetIsBookingDisabled)
	XBOOL ret;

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
PUBFUNC XSTATUS CATALOG_SetIsBookingDisabled( _in_ XBOOL new_value)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetIsBookingDisabled)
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
PUBFUNC XSTATUS CATALOG_UpdateRecReason(_in_	XCATHANDLE			cat_handle,
										_in_	XPROGHANDLE			prog_handle,
										_in_	XRECORD_REASON		new_reason,
										_in_	XREC_REASON_POLICY	policy,
										_in_	XBOOL				do_commit)
{
	XDEBUG_DEFINE_FUNC(CATALOG_UpdateRecReason)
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
PUBFUNC XSTATUS CATALOG_RefreshProgram(
        _in_  XCATHANDLE  cat_handle,
        _in_  XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_RefreshProgram)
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
PUBFUNC XSTATUS XCATALOG_ConvertDestLocatorToDestId(
    _in_ XLOCATOR *pFgDestLocator,
    _out_ XULONG  *pFgDestId)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ConvertDestLocatorToDestId)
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
PUBFUNC XSTATUS XCATALOG_ConvertDestIdToDestLocator(
    _in_ XULONG fgDestId,
    _out_ XLOCATOR *pFgDestLocator)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ConvertDestIdToDestLocator)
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
PUBFUNC XSTATUS CATALOG_GetNumOfProgsWithSameRef(
        _in_  XCATHANDLE  cat_handle,
        _in_  XLOCATOR_EVENT *pEventRef,
        _in_  XTIME *pEventTime,
        _out_ int *pNumItemsFound)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetNumOfProgsWithSameRef)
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
PUBFUNC XSTATUS XCATALOG_CalculateExpirationDate(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_CalculateExpirationDate)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			XCATALOG_TR_STUB_CalculateExpirationDate(cat_handle, prog_handle);
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XCATALOG_GetProgramId (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XPROGRAM_ID    *pProg_id)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetProgramId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			XCATALOG_TR_STUB_GetProgramId(cat_handle, prog_handle, pProg_id);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsTempItem ( _in_  XCATHANDLE     cat_handle,
                                     _in_  XPROGHANDLE prog_handle,
                                     _out_ XBOOL          *pIs_temp)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsTempItem)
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
PUBFUNC XBOOL CATALOG_IsManualRecordItem (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsManualRecordItem)
	XBOOL ret;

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
PUBFUNC  XSTATUS CATALOG_IsPPVItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *b_live)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsPPVItem)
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
PUBFUNC  XSTATUS CATALOG_IsDeletedItem (
							    XCATHANDLE cat_handle,
							    XPROGHANDLE prog_handle,
							  XBOOL *pIsDeleted)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsDeletedItem)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = CATALOG_TR_STUB_IsDeletedItem(cat_handle, prog_handle, pIsDeleted);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_GetProgramRealSize (
							     XCATHANDLE cat_handle,
							     XPROGHANDLE prog_handle,
							   XULONG *pSize)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgramRealSize)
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
PUBFUNC  XSTATUS CATALOG_IsManualRecordingItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *pB_ManualRec)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsManualRecordingItem)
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
PUBFUNC  XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *b_ReviewBuffer)
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsReviewBufferItem)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = CATALOG_TR_STUB_IsReviewBufferItem(cat_handle, prog_handle, b_ReviewBuffer);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PKGFUNC XSTATUS CATALOG_GetProgramSizeInKB (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *size)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetProgramSizeInKB)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = CATALOG_TR_STUB_GetProgramSizeInKB(cat_handle, prog_handle, size);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetApproxRemainProgSize (XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetApproxRemainProgSize)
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
PUBFUNC XSTATUS CATALOG_getDefaultFG(_in_out_  XBOOKING_STRATEGY    *bookingStrategy)
{
	XDEBUG_DEFINE_FUNC(CATALOG_getDefaultFG)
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
#ifdef TYPE_TO_STRING_ON

/*===========================================================================*/
PUBFUNC char *TYPE2STR_Xprop( _in_ 
							  const int prop_num )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_Xprop)
	char* ret;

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
#else
#endif 


