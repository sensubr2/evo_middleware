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
#include "x37_ctlg.h"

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

#ifdef __cplusplus
#endif
#ifndef XTVSER_FEATURE_PDL
#endif                                  
#ifdef RECORD_EXTENSIONS
#else
#endif 
#ifdef XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY
#else 
#endif 
#ifdef XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY
#endif  

/*===========================================================================*/
PUBFUNC void X37_CTLG_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle                 ,
			        _in_ const XUCHAR *cat_name                             )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_Open)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_Open(pCat_handle, cat_name);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_Close)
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
PUBFUNC XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetClient)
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
PUBFUNC XSTATUS XCATALOG_GetClient(_in_ XCATHANDLE catHandle                            ,
                                   _out_ XCLIENT_ID *pClientId                           )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetClient)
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
PUBFUNC XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_Lock)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_Lock(cat_handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
#ifdef SEM_DEBUG

/*===========================================================================*/
PUBFUNC XSTATUS DEBUG_XCATALOG_Lock (_in_ char       *File,
                                        _in_ XLONG      Line,
                                        _in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(DEBUG_XCATALOG_Lock)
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
PUBFUNC XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_Unlock)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_Unlock(cat_handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
#ifdef SEM_DEBUG

/*===========================================================================*/
PUBFUNC XSTATUS DEBUG_XCATALOG_Unlock (_in_ char       *File,
                                          _in_ XLONG      Line,
                                          _in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(DEBUG_XCATALOG_Unlock)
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
PUBFUNC XSTATUS XCATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,
                                     _out_ XULONG     *pNumEntries                  )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetNumItems)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetNumItems(cat_handle, pNumEntries);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetItem( _in_  XCATHANDLE     cat_handle,
                                 _out_ XPROGHANDLE *pProg_handle                  ,
                                 _in_  XULONG         item_index)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetItem)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetItem(cat_handle, pProg_handle, item_index);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetIndex( _in_  XCATHANDLE     cat_handle,
                                  _in_  XPROGHANDLE prog_handle,
                                  _out_ XULONG         *pIndex                   )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetIndex)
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
PUBFUNC XSTATUS XCATALOG_AddItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle                                ,
            _in_  XLOCATOR_EVENT    *pEvent_ref                               ,
            _in_  XTIME             *pTime                                    ,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_AddItem)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_AddItem(cat_handle, pProg_handle, pEvent_ref, pTime, duration, strategy);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddManualItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle                                   ,
            _in_  XLOCATOR_EVENT    *pEvent_ref                                  ,
            _in_  XTIME             *pTime                                       ,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy,
            _in_  XRECORD_MAN_FREQUENCY Frequency)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_AddManualItem)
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
XSTATUS XCATALOG_AddItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XPROGHANDLE *pNew_prog_handle                                    )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_AddItemFromRB)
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
PUBFUNC XSTATUS XCATALOG_AddIpProgramItem (
	   _in_  XCATHANDLE			cat_handle,
	   _out_ XPROGHANDLE		*pProg_handle		,
	   _in_  XLOCATOR_IP_PROGRAM    *pIp_program		 ,
	   _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_AddIpProgramItem)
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
PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_StartProcess)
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
PUBFUNC XSTATUS XCATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FinishProcess)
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
PUBFUNC XSTATUS XCATALOG_FinishProcessAll (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FinishProcessAll)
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
PUBFUNC XSTATUS XCATALOG_FreeProgramHandle (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FreeProgramHandle)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = X_OK;
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FilterSortType)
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
PUBFUNC XSTATUS XCATALOG_FindFirstType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _out_ XPROGHANDLE   *pProg_handle                                      )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindFirstType)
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
PUBFUNC XSTATUS XCATALOG_FindNextType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _in_  XPROGHANDLE   prog_old,
            _out_ XPROGHANDLE   *pProg_new                                       )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindNextType)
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
PUBFUNC XSTATUS XCATALOG_FindPrevType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XPROGHANDLE *pProg_new                    )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindPrevType)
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
PUBFUNC XSTATUS XCATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,
                                      _in_ XULONG data)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetFilterData)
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
PUBFUNC XSTATUS XCATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,
                                      _out_ XULONG *pData                      )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetFilterData)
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
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ const XUCHAR*  filter_param_str ,
													_in_ XBOOL is_last)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_AddFilterParamString)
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
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XULONG  filter_param_ulong,
													_in_ XBOOL is_last)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_AddFilterParamUlong)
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
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XBOOL filter_param_bool,
													_in_ XBOOL is_last)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_AddFilterParamBool)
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
PUBFUNC XSTATUS XCATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,
												_in_ XCATALOG_FILTER_PARAM filter_param,
												_in_ XBOOL is_last)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_VIEW_RemoveFilterParam)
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
PUBFUNC XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                                   _out_ XPROGHANDLE *pProg_handle                ,
                                   _in_  XPROGRAM_ID    id)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindById)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_FindById(cat_handle, pProg_handle, id);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByRef (
        _in_  XCATHANDLE     cat_handle,
        _out_ XPROGHANDLE *pProg_handle                                          ,
        _in_  XLOCATOR_EVENT *pEvent_ref                                        ,
        _in_  XTIME          *pTime                                              )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByRef)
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
PUBFUNC XSTATUS XCATALOG_FindByRefAll(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR_EVENT *pEvent_ref                                           ,
        _in_  XTIME          *pTime                                                ,
        _out_ int            *pNum_items_found                                     ,
        _out_ XPROGHANDLE    *pProg_handle                                          )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByRefAll)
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
PUBFUNC XSTATUS XCATALOG_FindByIpProgramLoc(
	_in_  XCATHANDLE		cat_handle,
	_in_  XLOCATOR_IP_PROGRAM	*pIp_program			 ,
	_out_ int				*pNum_items_found		,
	_out_ XPROGHANDLE		*pProg_handle			)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByIpProgramLoc)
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
PUBFUNC XSTATUS XCATALOG_FindByPropSubstring(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle                                             ,
	 _in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pSub_string                                              ,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByPropSubstring)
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
PUBFUNC XSTATUS XCATALOG_FindByPropMatchString(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle ,
	_out_ XCATALOG_STRING_SEARCH_RESULT *match ,
	_in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pMatch_string   ,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindByPropMatchString)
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
PUBFUNC XSTATUS XCATALOG_FindRecordingByDest(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest                                                     ,
        _out_ int            *pNum_items_found                                          ,
        _out_ XPROGHANDLE    *pProg_handle                                              )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindRecordingByDest)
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
PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
			_in_ XCATALOG_PROP prop_num,
			_out_ XUSHORT *pNum_items                             ,
			_out_ XPROP_TYPE *pProp_type                          )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropertyInfo)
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
PUBFUNC XSTATUS XCATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_out_ XCDATA         *pData                                             )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropData)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_SetPropData(cat_handle, prog_handle, prop_num, pData);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str                                              )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropString)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_SetPropString(cat_handle, prog_handle, prop_num, str);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropNumber)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_SetPropNumber(cat_handle, prog_handle, prop_num, val);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropBool)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_SetPropBool(cat_handle, prog_handle, prop_num, val);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropChar(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropChar)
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
PUBFUNC XSTATUS XCATALOG_SetPropShort(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropShort)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_SetPropShort(cat_handle, prog_handle, prop_num, val);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropLong(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XULONG         val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropLong)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_SetPropLong(cat_handle, prog_handle, prop_num, val);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropXI64(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP  prop_num,
									 _in_ XI64* pVal	 )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropXI64)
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
PUBFUNC XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData                                          )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropData)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetPropData(cat_handle, prog_handle, prop_num, pData);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str                                           )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropString)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetPropString(cat_handle, prog_handle, prop_num, str);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal                                        )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropNumber)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetPropNumber(cat_handle, prog_handle, prop_num, pVal);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal                                           )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropBool)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetPropBool(cat_handle, prog_handle, prop_num, pVal);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropChar(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ XUCHAR         *pVal  )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropChar)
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
PUBFUNC XSTATUS XCATALOG_GetPropShort(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XUSHORT         *pVal  )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropShort)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetPropShort(cat_handle, prog_handle, prop_num, pVal);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropLong(
									  _in_  XCATHANDLE		cat_handle,
									  _in_  XPROGHANDLE		prog_handle,
									  _in_  XCATALOG_PROP	prop_num,
									  _out_ XULONG			*pVal  )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropLong)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_GetPropLong(cat_handle, prog_handle, prop_num, pVal);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropXI64 (
									  _in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _out_ XI64 *pVal		)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropXI64)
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
PUBFUNC XSTATUS XCATALOG_IsPropInitialized(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL          *pVal                                       )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_IsPropInitialized)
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
PUBFUNC XSTATUS XCATALOG_CopyProperties(XCATHANDLE cat_handle,
										XPROGHANDLE from_prog_handle,
										XPROGHANDLE to_prog_handle,
										XCATALOG_COPY_PROP_OPTIONS options)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_CopyProperties)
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
PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_CommitDeleteItem)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XCATALOG_TR_STUB_CommitDeleteItem(cat_handle, prog_handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_DeleteAll (_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_DeleteAll)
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
PUBFUNC XSTATUS XCATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name   , _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle   )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_RegisterConfirmDeletion)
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
PUBFUNC XSTATUS XCATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_UnregisterConfirmDeletion)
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
PUBFUNC XSTATUS XCATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
							              _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ContinueDeletion)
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
PUBFUNC XSTATUS XCATALOG_GetProgramSizeInPercentage (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XUCHAR         *pSize                                          )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetProgramSizeInPercentage)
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
PUBFUNC XSTATUS XCATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize                )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetProgramSize)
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
PUBFUNC XSTATUS XCATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration                                 )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetRealDuration)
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
PUBFUNC XSTATUS XCATALOG_GetNumSamePPVItems (
					_in_ 	XCATHANDLE cat_handle,
 					_in_ 	XPROGHANDLE prog_handle,
					_out_ 	XULONG *pNum_items                                  )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetNumSamePPVItems)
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
PUBFUNC XSTATUS XCATALOG_SetMultiEventPPV (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XDURATION corrected_grace_period _in_)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetMultiEventPPV)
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
PUBFUNC XSTATUS XCATALOG_GetGuardTimeState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_GUARD_TIME *pProgram_guard_time                 )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetGuardTimeState)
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
PUBFUNC XSTATUS XCATALOG_GetSubtotalSizeinKB (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _out_ XULONG        *pAggregate_capacity                               )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetSubtotalSizeinKB)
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
PUBFUNC XSTATUS XCATALOG_ApproxedFreeDisk (
            _in_  XCATHANDLE cat_handle,
            _in_  XBOOL      addDeleted,
            _in_  XBOOL      removeBooked,
            _out_ XULONG     *pSize                                               )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ApproxedFreeDisk)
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
PUBFUNC XSTATUS XCATALOG_GetLastCopyIndex (
                _in_  XCATHANDLE cat_handle,
                _out_ XUCHAR     *pLastIndex                                      )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetLastCopyIndex)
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
PUBFUNC XSTATUS XCATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix                      ,
                                              XUCHAR *file_prefix                       ,
                                              XULONG *num_records                      ,
                                              XULONG *recording_size                   ,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_CreateTestRecordings)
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
PUBFUNC XSTATUS XCATALOG_SkipPointGetNum(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG         *pNumPoints                                    )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetNum)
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
PUBFUNC XSTATUS XCATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         item_index,
            _out_ XDURATION     *pDuration                                      )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGet)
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
PUBFUNC XSTATUS XCATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         item_index)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointRemove)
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
PUBFUNC XSTATUS XCATALOG_SkipPointAdd(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XDURATION      current)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointAdd)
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
PUBFUNC XSTATUS XCATALOG_SkipPointGetNext(
            _in_ XCATHANDLE      cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset                                          ,
            _out_ XLONG          *pPoint_index                                     )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetNext)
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
PUBFUNC XSTATUS XCATALOG_SkipPointGetPrevious(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset                                          ,
            _out_ XLONG          *pPoint_index                                     )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SkipPointGetPrevious)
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
#ifdef __cplusplus
#endif

                                                                
