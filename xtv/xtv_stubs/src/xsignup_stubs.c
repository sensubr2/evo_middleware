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
#include "xsignup.h"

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

#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
#endif 
#ifdef XPUSH_CONFIG_NO_PUSH_TASK
#else
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetReadyFunc (XSIGNUP_READY_FUNC func                                 )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetReadyFunc)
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
PUBFUNC XSTATUS XSIGNUP_Term (void)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Term)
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
PUBFUNC XSTATUS XSIGNUP_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle                           , 
                               _in_ XSTRING app_name                                       )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Open)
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
PUBFUNC XSTATUS XSIGNUP_Close ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Close)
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
PUBFUNC XSTATUS XSIGNUP_StartProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_StartProcess)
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
PUBFUNC XSTATUS XSIGNUP_FinishProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle,
										_in_ XBOOL do_commit)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FinishProcess)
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
PUBFUNC XSTATUS XSIGNUP_FilterSortType(
            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
            _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
            _in_ XSIGNUP_SORT_FUNC_TYPE   sort_type)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FilterSortType)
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
PUBFUNC XSTATUS XSIGNUP_FilterSortDynamic(
                                          _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                          _in_ void* prop, 
                                          _in_ void* sort)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FilterSortDynamic)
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
PUBFUNC XSTATUS XSIGNUP_FindFirst (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _out_ XSIGNUP_HANDLE   *pSignup_handle                                               )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindFirst)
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
PUBFUNC XSTATUS XSIGNUP_FindNext (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _in_  XSIGNUP_HANDLE   signup_old,
            _out_ XSIGNUP_HANDLE   *pSignup_new                                                   )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindNext)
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
PUBFUNC XSTATUS XSIGNUP_Add (
								  _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                  _in_ XPUSH_CRID		*crid                           ,
                                  _out_ XSIGNUP_HANDLE 	        *pSignup_handle                
)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Add)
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
PUBFUNC XSTATUS XSIGNUP_FindById ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                   _out_ XSIGNUP_HANDLE *pSignup_handle                         ,
                                   _in_  XSIGNUP_ID    id)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindById)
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
PUBFUNC XSTATUS XSIGNUP_FindByCrid (
        _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
        _out_ XSIGNUP_HANDLE	*pSignup_handle                                     ,
        _in_  XPUSH_CRID          *crid                                             )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindByCrid)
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
#ifdef XPUSH_CONFIG_SUPPORT_MATERIAL_ID

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindByMID(
						_in_   XSIGNUP_HANDLE  signup_handle,
						_in_   XCATHANDLE      catalog_handle,
						_in_   XUSHORT         material_id,
						_in_   XUCHAR		   version,
						_out_  XPROGHANDLE     *pProgram_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_FindByMID)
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
PUBFUNC XSTATUS XSIGNUP_SetPropData(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _in_ XDATA         *data                                                         )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropData)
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
PUBFUNC XSTATUS XSIGNUP_SetPropString(
            _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _in_ XSTRING				str                                              )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropString)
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
PUBFUNC XSTATUS XSIGNUP_SetPropNumber(
        _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XULONG					val)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropNumber)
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
PUBFUNC XSTATUS XSIGNUP_SetPropBool(
        _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XBOOL					val)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetPropBool)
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
PUBFUNC XSTATUS XSIGNUP_GetPropData(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE			signup_handle,
            _in_  E_XSIGNUP_PROP    prop_num,
            _out_ XDATA					*pData                           )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropData)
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
PUBFUNC XSTATUS XSIGNUP_GetPropString(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str                                                                  )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropString)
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
PUBFUNC XSTATUS XSIGNUP_GetPropNumber(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         *pVal                                                       )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropNumber)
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
PUBFUNC XSTATUS XSIGNUP_GetPropBool(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL         *pVal                                                        )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropBool)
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
PUBFUNC XSTATUS XSIGNUP_IsPropInitilized(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL          *pVal                                               )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_IsPropInitilized)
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
PUBFUNC XSTATUS XSIGNUP_CommitDeleteItem(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE signup_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_CommitDeleteItem)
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
PUBFUNC XSTATUS XSIGNUP_DeleteAll (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteAll)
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
#ifdef XPUSH_CONFIG_SUPPORT_MATERIAL_ID

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DeleteContentByCrid( 
						_in_ XSIGNUP_LIST_HANDLE     signup_list_handle, 
						_in_ XSIGNUP_HANDLE	         signup_handle,
						_in_ XUSHORT		         material_id,
						_in_ XUCHAR			         version,
						_in_ E_XSIGNUP_DELETION_ACTION deletion_action)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DeleteContentByCrid)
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
PUBFUNC XSTATUS XSIGNUP_Cleanup (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Cleanup)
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
PUBFUNC XSTATUS XSIGNUP_GetPropertyInfo (
								_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ E_XSIGNUP_PROP prop_num,
								_out_ XUSHORT *pNum_items                                                           ,
								_out_ XPROP_TYPE *pProp_type                                                        )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetPropertyInfo)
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
PUBFUNC XSTATUS XSIGNUP_PropagateProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ E_XSIGNUP_PROP prop)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagateProperty)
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
PUBFUNC XSTATUS XSIGNUP_PropagatePriorities (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_PropagatePriorities)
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
PUBFUNC XSTATUS XSIGNUP_OverrideBooking (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_OverrideBooking)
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
PUBFUNC XSTATUS XSIGNUP_TrimToDoList(_in_ XULONG max_todo_size)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_TrimToDoList)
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
PUBFUNC XSTATUS XSIGNUP_GetNumItems ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
				      _out_ XULONG *pNum                                                                                                          )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_GetNumItems)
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
#ifndef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON  	

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_CheckContentConflict (
									_in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
									_in_ XCATHANDLE cat_handle, 
									_in_ XPROGHANDLE new_prog_handle,
									_in_ XPUSH_UCRID new_ucrid,
									_out_ XBOOL *is_conf                                                    )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_CheckContentConflict)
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
#ifndef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON  	

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DelContentConflict (
									_in_ XCATHANDLE cat_handle, 
									_in_ XPROGHANDLE new_prog_handle,
			                        _in_ XPUSH_UCRID new_ucrid)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DelContentConflict)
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
#ifndef XPUSH_CONFIG_BRIDGE

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetBestEventFunc (XSIGNUP_BEST_EVENT_FUNC func)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetBestEventFunc)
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
PUBFUNC XSTATUS XSIGNUP_SetResolveFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC func)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SetResolveFilterFunc)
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
PUBFUNC XSTATUS XSIGNUP_CheckContentConflictEx (
											_in_ XSIGNUP_LIST_HANDLE signup_list_handle						,
											_in_ XCATHANDLE          cat_handle								, 
											_in_ XPROGHANDLE         new_prog_handle,
						_in_ XPUSH_CONTENT_REF *new_content_ref                                             ,
						_out_ XBOOL *is_conf                                                                )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_CheckContentConflictEx)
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
PUBFUNC XSTATUS XSIGNUP_DelContentConflictEx (	_in_ XCATHANDLE cat_handle, 
											  _in_ XPROGHANDLE new_prog_handle,
						_in_ XPUSH_CONTENT_REF *new_content_ref                                          )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_DelContentConflictEx)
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
XSTATUS CRIDChannelToXLocator(XUCHAR* sub_str                                                           ,
			      XLOCATOR_EVENT* locator                                                    )
{
	XDEBUG_DEFINE_FUNC(CRIDChannelToXLocator)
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
PUBFUNC XSTATUS XSIGNUP_SignupRefresh (
						_in_ XSIGNUP_LIST_HANDLE signup_list_handle, 
						_in_ XSIGNUP_HANDLE      signup_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_SignupRefresh)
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
PUBFUNC XSTATUS XSIGNUP_LockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_LockDB)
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
PUBFUNC XSTATUS XSIGNUP_UnlockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_UnlockDB)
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
 PUBFUNC XSTATUS XSIGNUP_MakeContentRef (_in_ XPUSH_UCRID            ucrid,
									      _in_ XTIME                  *ucrid_expiration_time                          ,
									      _in_ XLOCATOR               *locator                                        ,
									      _in_ XTIME                  *locator_expiration_time                        ,
									      _out_ XPUSH_CONTENT_REF     *content_ref                                    )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_MakeContentRef)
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
#ifdef XPUSH_CONFIG_PVOD

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_RegisterPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
				      _in_ XPUSH_XSIGNUP_INFO	* signup_info                                         ,
				      _out_ XSIGNUP_HANDLE *pSignup_handle                                            )
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_RegisterPVOD)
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
PUBFUNC XSTATUS XSIGNUP_UnRegisterPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_UnRegisterPVOD)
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

                                                                
