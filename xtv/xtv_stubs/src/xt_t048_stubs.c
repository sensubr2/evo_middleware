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
#include "xt_t048.h"

#include "xt_t048_ci_stubs.h"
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
PUBFUNC void XT_T048_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
XSTATUS X48_XTVServicesMWInit(void)
{
	XDEBUG_DEFINE_FUNC(X48_XTVServicesMWInit)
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
void X48_XTVServicesMWShutdown(_in_ void *reserved)
{
	XDEBUG_DEFINE_FUNC(X48_XTVServicesMWShutdown)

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

	return;
}

/*===========================================================================*/
void XMW_XTVServicesMWShutdownComplete(_in_ void *reserved)
{
	XDEBUG_DEFINE_FUNC(XMW_XTVServicesMWShutdownComplete)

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

	return;
}

/*===========================================================================*/
void X48_Notify_Record_Permitted (void)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_Record_Permitted)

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

	return;
}

/*===========================================================================*/
void X48_Notify_Application_Starting (_in_ const MW_APPLICATION_DESC *pMW_appl_desc             )
{
	XDEBUG_DEFINE_FUNC(X48_Notify_Application_Starting)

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

	return;
}

/*===========================================================================*/
void X48_Notify_Application_Stopped (_in_ const MW_APPLICATION_DESC *pMW_appl_desc             )
{
	XDEBUG_DEFINE_FUNC(X48_Notify_Application_Stopped)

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

	return;
}

/*===========================================================================*/
XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info)
{
	XDEBUG_DEFINE_FUNC(XMW_GetPlatformInfo)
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
void XMW_Printf (_in_ XUCHAR*	string                                           )
{
	XDEBUG_DEFINE_FUNC(XMW_Printf)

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

	return;
}

/*===========================================================================*/
void XMW_WarmBoot(void)
{
	XDEBUG_DEFINE_FUNC(XMW_WarmBoot)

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

	return;
}

/*===========================================================================*/
XSTATUS XMW_CreateVirtualPMT (_in_ XCDATA *pOriginal_pmt   , _in_out_ XDATA *pVirtual_pmt  )
{
	XDEBUG_DEFINE_FUNC(XMW_CreateVirtualPMT)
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
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(_in_out_ XDATA* pLangs                       )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_SetFavoriteAudioLangs)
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
XSTATUS XMW_SETUP_GetFavoriteAudioLangs(_in_out_ XDATA *pLangs                        )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_GetFavoriteAudioLangs)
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
XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(_in_out_ XDATA* pLangs                    )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_SetFavoriteSubtitleLangs)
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
XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(_in_out_ XDATA *pLangs                   )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_GetFavoriteSubtitleLangs)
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
XSTATUS XMW_SETUP_SetClosedCaptions(_in_ XBOOL on)
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_SetClosedCaptions)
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
XSTATUS XMW_SETUP_GetClosedCaptions(_out_ XBOOL *pOn                                )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_GetClosedCaptions)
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
XSTATUS XMW_SETUP_SetShowRedundantSubtitle(_in_ XBOOL show)
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_SetShowRedundantSubtitle)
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
XSTATUS XMW_SETUP_GetShowRedundantSubtitle(_out_ XBOOL *pShow                      )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_GetShowRedundantSubtitle)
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
XSTATUS XMW_SETUP_SetLangsInfo(_in_out_ XUCHAR* pLangs )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_SetLangsInfo)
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
XSTATUS XMW_SETUP_GetLangsInfo(_in_out_ XUCHAR* pLangs )
{
	XDEBUG_DEFINE_FUNC(XMW_SETUP_GetLangsInfo)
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
XSTATUS XMW_CONN_Configure (_in_ XCONNID       conn_id,
                             _in_ const XLOCATOR      *src_cfg                      ,
                             _in_ const XLOCATOR      *dest_cfg                     ,
                             _out_ XCONNECTION   *pNew_connection                   ,
                             _in_ XCONNECTION   existing_connection,
                             _in_ XRESOURCE_TYPE resource_to_share)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Configure)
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
XSTATUS XMW_CONN_ConfigConn (_in_ const XLOCATOR *src_cfg,
        					_in_ const XLOCATOR *dest_cfg,
        					_in_ XCONN_CONFIG_INFO *pConfig_info,
        					_out_ XCONNECTION *pNew_connection)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_ConfigConn)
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
XSTATUS XMW_CONN_Id_Possible (_in_ XCONNID   conn_id,
                              _out_ XBOOL     *pPossible                             )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Id_Possible)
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
XSTATUS XMW_CONN_GetConnID (_in_ XCONNECTION   connection,
                            _out_ XCONNID       *pConn_id                           )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetConnID)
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
XSTATUS XMW_CONN_Run (_in_ XCONNECTION connection)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Run)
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
XSTATUS XMW_CONN_IsRunning (_in_ XCONNECTION   connection,
                            _out_ XBOOL         *pRunning                          )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_IsRunning)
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
XSTATUS XMW_CONN_Stop (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Stop)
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
XSTATUS XMW_CONN_FreeConn (_in_ XCONNECTION    connection)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_FreeConn)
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
XSTATUS XMW_CONN_IsPending (_in_ XCONNECTION   connection,
                            _in_ XBOOL         *pPending                             )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_IsPending)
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
XSTATUS XMW_CONN_GetAvailableAudioLangs(_in_ XCONNECTION   connection,
                                         _in_out_ XDATA         *pLangs             )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetAvailableAudioLangs)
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
XSTATUS XMW_CONN_GetAvailableSubtitleLangs(_in_ XCONNECTION   connection,
                                           _in_out_ XDATA         *pLangs          )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetAvailableSubtitleLangs)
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
XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(_in_ XCONNECTION connection,
                                                _in_out_ XDATA       *pLangs       )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetAvailableClosedCaptionLangs)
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
XSTATUS XMW_CONN_QueryStreamComponent (_in_	XCONNECTION					connection,
								  		_in_ const MW_STREAM_COMPONENT_REF 	*component_ref        ,
										_out_ XBOOL        				*pIs_running              ,
										_out_ MW_STREAM_COMPONENT_DATA	*pComponent_data          )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_QueryStreamComponent)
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
XSTATUS XMW_CONN_GetMWInfo (_in_ XCONNECTION		connection,
							_out_ MW_XCONN_INFO	*pMw_xconn_info                                )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetMWInfo)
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
XSTATUS XMW_CONN_GetFromTag (_in_ XCONN_MW_TAG tag,
							_out_ XCONNECTION	*pConnection                                   )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetFromTag)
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
XSTATUS XMW_CONN_GetTag (_in_ XCONNECTION connection,
							_out_ XCONN_MW_TAG	*pTag                                         )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetTag)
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
XSTATUS XMW_CONN_AllowMWStop (_in_ XCONNECTION		connection,
							  _in_ XBOOL				is_stop_allowed)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_AllowMWStop)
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
XSTATUS XMW_CONN_SetPosition(_in_ XCONNECTION       connection,
                             _in_ XPOSITION_OFFSET  from_where,
                             _in_ XDURATION         position_milli,
							 _in_ XULONG			request_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_SetPosition)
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
XSTATUS XMW_CONN_GetPosition(_in_ XCONNECTION       connection,
							 _in_ XULONG			request_tag,
                             _out_ XDURATION        *pPosition_milli                          )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetPosition)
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
XSTATUS XMW_CONN_SetSpeed(_in_ XCONNECTION  connection,
                          _in_ XLONG        speed,
					      _in_ XULONG		request_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_SetSpeed)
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
XSTATUS XMW_CONN_GetSpeed(_in_ XCONNECTION connection,
					      _in_ XULONG		request_tag,
                          _out_ XLONG       *pSpeed                                         )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetSpeed)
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
XSTATUS XMW_CONN_IsSpeedSupported(_in_ XCONNECTION   connection,
                                  _in_out_ XLONG         *pSpeed                                ,
                                  _out_ XBOOL         *pIs_supported                            )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_IsSpeedSupported)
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
XSTATUS XMW_CONN_GetDuration (_in_ XCONNECTION connection,
							  _out_ XDURATION *pPosition_milli                                  )
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetDuration)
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
XSTATUS X48_CONN_Notify_Connected(_in_ XCONNECTION          connection,
                                  _in_ XCONN_CONNECT_RESULT reason)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Connected)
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
XSTATUS X48_CONN_Notify_Running(_in_ XCONNECTION        connection,
                                _in_ XCONN_RUN_RESULT   reason)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Running)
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
XSTATUS X48_CONN_Notify_Stopped(_in_ XCONNECTION       connection,
                                _in_ XCONN_STOP_RESULT reason)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Stopped)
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
XSTATUS X48_CONN_Notify_Disconnected(_in_ XCONNECTION connection,
									 _in_ XCONN_DISCONNECT_RESULT reason)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Disconnected)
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
XSTATUS X48_CONN_Notify_Eof(_in_ XCONNECTION     connection,
                            _in_ XEOF_POSITION   begin_or_end)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Eof)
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
XSTATUS X48_CONN_Notify_Speed(_in_ XCONNECTION connection,
                              _in_ XLONG       speed,
					      	  _in_ XULONG		request_tag)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Speed)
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
XSTATUS X48_CONN_Notify_Position(_in_ XCONNECTION    connection,
                                 _in_ XDURATION      position_milli,
					      		 _in_ XULONG		request_tag)
{
	XDEBUG_DEFINE_FUNC(X48_CONN_Notify_Position)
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
XSTATUS XMW_XCONN_EVENT_Monitor(_in_ XCONNECTION    connection)
{
	XDEBUG_DEFINE_FUNC(XMW_XCONN_EVENT_Monitor)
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
XSTATUS X48_XCONN_EVENT_Notify_Status(_in_ XCONNECTION 		connection,
								  	_in_ XLOCATOR_EVENT  	*pEvent_reference                    ,
								  	_in_ XCONN_EVENT_STATUS 	event_status)
{
	XDEBUG_DEFINE_FUNC(X48_XCONN_EVENT_Notify_Status)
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
XSTATUS X48_XCONN_EVENT_Notify_Info(_in_ XCONNECTION    connection,
                                _in_ const XCONN_EVENT_INFO* info                           )
{
	XDEBUG_DEFINE_FUNC(X48_XCONN_EVENT_Notify_Info)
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
XSTATUS X48_XCONN_EVENT_Notify_LinkedInfo(_in_ XCONNECTION     connection,
                                      _in_ const XLOCATOR_EVENT* linked_event              ,
                                      _in_ const XCONN_EVENT_INFO*  event_info             )
{
	XDEBUG_DEFINE_FUNC(X48_XCONN_EVENT_Notify_LinkedInfo)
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
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(_out_ XUSHORT    *pMax                      )
{
	XDEBUG_DEFINE_FUNC(XMW_SEMS_GetMaxTotalMonitoredEvents)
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
XSTATUS XMW_SEMS_GetTotalMonitoredEvents(_out_ XUSHORT    *pNum                         )
{
	XDEBUG_DEFINE_FUNC(XMW_SEMS_GetTotalMonitoredEvents)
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
XSTATUS XMW_SEMS_MonitorOn (_in_ const XLOCATOR_EVENT 		*event_ref                  ,
                            _in_ const XSEMS_WINDOW   		*nominal_schedule           ,
                            _in_ XSEMS_MONITOR_TYPE		monitor_type,
                            _out_ MW_SEMS_HANDLE        *pMw_event_handle               )
{
	XDEBUG_DEFINE_FUNC(XMW_SEMS_MonitorOn)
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
XSTATUS XMW_SEMS_GetChangedEventInfo(_out_ MW_SEMS_HANDLE   *pMw_event_handle              ,
							  		_out_ XSEMS_EVENT_INFO 	*pEvent_info                   ,
							  		_out_ XSEMS_CHANGE    	*pChange_reason                )
{
	XDEBUG_DEFINE_FUNC(XMW_SEMS_GetChangedEventInfo)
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
XSTATUS XMW_SEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle)
{
	XDEBUG_DEFINE_FUNC(XMW_SEMS_MonitorOff)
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
XSTATUS XMW_SEMS_ClearAll (void)
{
	XDEBUG_DEFINE_FUNC(XMW_SEMS_ClearAll)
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
XSTATUS X48_SEMS_Notify_Changed(void)
{
	XDEBUG_DEFINE_FUNC(X48_SEMS_Notify_Changed)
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
XSTATUS X48_TIME_Notify_Available(_in_ const XTIME *current_time                             )
{
	XDEBUG_DEFINE_FUNC(X48_TIME_Notify_Available)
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
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
							   _out_ XTIME *pLocal_time                              )
{
	XDEBUG_DEFINE_FUNC(XMW_TIME_ConvertToLocal)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION:
			ret = XMW_TIME_COMMON_IMPL_ConvertToLocal(utc_time,pLocal_time);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToUTC (_in_ XTIME local_time,
							   _out_ XTIME *pUtc_time                              )
{
	XDEBUG_DEFINE_FUNC(XMW_TIME_ConvertToUTC)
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
XSTATUS XMW_ALARM_Set(_in_ const XDURATION           time_offset,
                            _in_ MW_ALARM_CALLBACK   *pCb_function                 ,
							_out_ MW_ALARM_TAG *pAlarm_tag                         )
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_Set)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION:
			ret = XMW_ALARM_COMMON_IMPL_Set(time_offset, pCb_function, pAlarm_tag);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_ALARM_SetTicksAlarm(_in_ const XDURATION           time_offset,
                            _in_ MW_ALARM_CALLBACK   *pCb_function                 ,
							_out_ MW_ALARM_TAG *pAlarm_tag                         )
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_SetTicksAlarm)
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
XSTATUS XMW_ALARM_Cancel(_in_ MW_ALARM_TAG               alarm_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_Cancel)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION:
			ret = XMW_ALARM_COMMON_IMPL_Cancel(alarm_tag);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_ALARM_Query(_in_  MW_ALARM_TAG         alarm_tag,
                        _out_ XDURATION           *remaining_time              ,
                        _out_ MW_ALARM_CALLBACK   **ppCb_function                    )
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_Query)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION:
			ret = XMW_ALARM_COMMON_IMPL_Query(alarm_tag, remaining_time, ppCb_function);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_ALARM_CancelAll(void)
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_CancelAll)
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
XSTATUS XMW_LED_Request(_in_ XLED_REQUEST	request)
{
	XDEBUG_DEFINE_FUNC(XMW_LED_Request)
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
XSTATUS XMW_PROGRAM_Create (_in_ const XLOCATOR_FILE *pFile                              )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_Create)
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
XSTATUS XMW_PROGRAM_Delete (_in_ const XLOCATOR_FILE *pFile                              )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_Delete)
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
XSTATUS XMW_PROGRAM_GetSize (_in_ const XLOCATOR_FILE *pFile                             ,
                             _out_ XULONG *pSize                                        )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_GetSize)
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
XSTATUS XMW_PROGRAM_IsExist (_in_ const XLOCATOR_FILE *pFile     ,
                             _out_ XBOOL *pIs_exist                   )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_IsExist)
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
XSTATUS XMW_PROGRAM_GetDuration (_in_ const XLOCATOR_FILE *pFile                         ,
                             	_out_ XDURATION		*pDuration                          )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_GetDuration)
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
XSTATUS XMW_PROGRAM_Cut (_in_ const XLOCATOR_FILE					*pFile              ,
						 _in_ XPOSITION_OFFSET 				from_where,
						 _in_ XDURATION						cut_position,
						 _out_ XDURATION						*pReal_cut_position     )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_Cut)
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
XSTATUS XMW_PROGRAM_CutAndSave (
				   _in_ const XLOCATOR_FILE					*pFile                     ,
				   _in_ const XLOCATOR_FILE					*pSave_file                ,
					_in_ XPOSITION_OFFSET 				from_where,
					_in_ XDURATION						cut_position,
					_out_ XDURATION						*pReal_cut_position            )
{
	XDEBUG_DEFINE_FUNC(XMW_PROGRAM_CutAndSave)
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
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *pLocator                        ,
                                  _out_ XUCHAR      *pLocator_type                 )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_GetType)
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
XSTATUS XMW_LOCATOR_GetMWInfo(_in_ const XLOCATOR *pLocator , _out_ MW_XLOCATOR_INFO *pMw_locator_info )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_GetMWInfo)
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
XSTATUS XMW_LOCATOR_IsSame (
							_in_ const 	XLOCATOR				*pFirst_locator,
							_in_ const 	XLOCATOR				*pSecond_locator,
							_out_ XBOOL					*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSame)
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
XSTATUS XMW_LOCATOR_IsLegal( _in_ XLOCATOR    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsLegal)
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
XSTATUS XMW_LOCATOR_Copy (_out_ 	XLOCATOR				*pDest_locator,
				_in_ const 	XLOCATOR				*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_Copy)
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
XSTATUS XMW_LOCATOR_Serialize (_in_ 	const XLOCATOR	*pLocator,
				_in_out_  	XDATA	*pSerialize_buffer)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_Serialize)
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
XSTATUS XMW_LOCATOR_Deserialize (_in_ XCDATA   *pBuffer,
                _out_    XLOCATOR  *pLocator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_Deserialize)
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
XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL     	valid_event_id,
                              _in_ MW_EVENT_REF  mw_event_ref,
                              _out_ XLOCATOR  	*pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeEvent)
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
XSTATUS XMW_LOCATOR_ReadEvent(_in_ const XLOCATOR  		*event_ref,
                                    _out_ XBOOL     		*pValid_event_id,
                              		_out_ MW_EVENT_REF  	*pMw_event_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadEvent)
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
XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL           	valid_event_id,
                               _in_ MW_EVENT_REF  	mw_event_ref,
                               _out_ XLOCATOR_EVENT  	*pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_Make)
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
XSTATUS XMW_LOCATOR_EVENT_Read(_in_ const XLOCATOR_EVENT  *event_ref,
                                     _out_ XBOOL           *pValid_event_id,
                              		 _out_ MW_EVENT_REF  	*pMw_event_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_Read)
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
XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_ const XLOCATOR_EVENT *event,
                                                 _out_ XLOCATOR       *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorEvent)
	XLOCATOR* ret;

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
XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(_in_ const XLOCATOR_EVENT *event,
                                         _out_ XLOCATOR       *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorEvent_External)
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
XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_ const XLOCATOR *event,
                                         _out_ XLOCATOR_EVENT        *pEvent_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_MakeFromLocator)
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
XSTATUS XMW_LOCATOR_EVENT_IsSame (
							_in_ const 	XLOCATOR_EVENT				*pFirst_locator,
							_in_ const 	XLOCATOR_EVENT				*pSecond_locator,
							_out_ XBOOL					*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_IsSame)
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
XSTATUS XMW_LOCATOR_EVENT_IsLegal( _in_ XLOCATOR_EVENT    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_IsLegal)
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
XSTATUS XMW_LOCATOR_EVENT_Copy (_out_ 	XLOCATOR_EVENT				*pDest_locator,
				_in_ const 	XLOCATOR_EVENT				*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_Copy)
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
XSTATUS XMW_LOCATOR_IsSameService (
							_in_ const 	XLOCATOR_EVENT	*pFirst_locator,
							_in_ const 	XLOCATOR_EVENT	*pSecond_locator,
							_out_ XBOOL			*pIs_same_service)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSameService)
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
XSTATUS XMW_LOCATOR_IsSameTransportStream (
							_in_ const 	XLOCATOR_EVENT	*pFirst_locator,
							_in_ const 	XLOCATOR_EVENT	*pSecond_locator,
							_out_ XBOOL			*pIs_same_transport_stream)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSameTransportStream)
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
XSTATUS XMW_LOCATOR_EVENT_IsEventBookable( _in_ const XLOCATOR_EVENT *pEvent_locator ,
											_out_ XBOOL *pIs_bookable )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_EVENT_IsEventBookable)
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
XSTATUS XMW_LOCATOR_MakeFile(_in_ const XCDATA      *file_name,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR    *pFile_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFile)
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
XSTATUS XMW_LOCATOR_ReadFile(_in_ const XLOCATOR *file_ref,
                                    _out_ XUCHAR   *pFile_open_type,
                                    _out_ XDATA    *pFile_name)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadFile)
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
XSTATUS XMW_LOCATOR_FILE_Make(_in_ const XCDATA      *file_name,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR_FILE    *pFile_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_Make)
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
XSTATUS XMW_LOCATOR_FILE_Read(_in_ const XLOCATOR_FILE *file_ref,
                                    _out_ XUCHAR   *pFile_open_type,
                                    _out_ XDATA    *pFile_name)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_Read)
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
XSTATUS XMW_LOCATOR_MakeFromLocatorFile(_in_ const XLOCATOR_FILE *pFile,
                                         _out_ XLOCATOR       *pXloc)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorFile)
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
XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(_in_ const XLOCATOR *pXloc,
                                         _out_ XLOCATOR_FILE        *pFile)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_MakeFromLocator)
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
XSTATUS XMW_LOCATOR_FILE_IsSame (
							_in_ const 	XLOCATOR_FILE				*pFirst_locator,
							_in_ const 	XLOCATOR_FILE				*pSecond_locator,
							_out_ XBOOL					*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_IsSame)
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
XSTATUS XMW_LOCATOR_FILE_IsLegal( _in_ XLOCATOR_FILE    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_IsLegal)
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
XSTATUS XMW_LOCATOR_FILE_Copy (_out_ 	XLOCATOR_FILE				*pDest_locator,
				_in_ const 	XLOCATOR_FILE				*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_FILE_Copy)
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
XSTATUS XMW_LOCATOR_MakeDecoder(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR    *pDecoder_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeDecoder)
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
XSTATUS XMW_LOCATOR_ReadDecoder(_in_ const XLOCATOR *decoder_locator,
                                       _out_ XULONG    *pDecoder_id)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadDecoder)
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
XSTATUS XMW_LOCATOR_DECODER_Make(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR_DECODER    *pDecoder_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_Make)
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
XSTATUS XMW_LOCATOR_DECODER_Read (_in_ const XLOCATOR_DECODER *decoder_locator,
                                       _out_ XULONG    *pDecoder_id)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_Read)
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
XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(_in_ const XLOCATOR_DECODER *pDecoder,
                                         _out_ XLOCATOR       *pXloc)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorDecoder)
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
XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(_in_ const XLOCATOR *pXloc,
                                         _out_ XLOCATOR_DECODER        *pDecoder)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_MakeFromLocator)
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
XSTATUS XMW_LOCATOR_DECODER_IsSame (
							_in_ const 	XLOCATOR_DECODER				*pFirst_locator,
							_in_ const 	XLOCATOR_DECODER				*pSecond_locator,
							_out_ XBOOL					*pIs_same)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_IsSame)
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
XSTATUS XMW_LOCATOR_DECODER_IsLegal( _in_ XLOCATOR_DECODER    *pLocator, _out_ XBOOL *pIs_legal)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_IsLegal)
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
XSTATUS XMW_LOCATOR_DECODER_Copy (_out_ 	XLOCATOR_DECODER				*pDest_locator,
				_in_ const 	XLOCATOR_DECODER				*pSource_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_DECODER_Copy)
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
XSTATUS XMW_LOCATOR_MakeIpProgram(_in_  MW_IP_PROGRAM_REF    mw_ip_program_ref,
                                      _out_ XLOCATOR         *pIp_program_ref )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeIpProgram)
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
XSTATUS XMW_LOCATOR_ReadIpProgram(_in_	const XLOCATOR	*pIp_program_ref ,
                                      _out_ MW_IP_PROGRAM_REF	*pMw_ip_program_ref )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_ReadIpProgram)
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
XSTATUS XMW_LOCATOR_IP_PROGRAM_Make(_in_  MW_IP_PROGRAM_REF	    mw_ip_program_ref,
									   _out_ XLOCATOR_IP_PROGRAM    *pIp_program_ref )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_Make)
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
XSTATUS XMW_LOCATOR_IP_PROGRAM_Read (_in_  const XLOCATOR_IP_PROGRAM	*pIp_program_ref ,
								          _out_ MW_IP_PROGRAM_REF		    *pMw_ip_program_ref )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_Read)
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
XSTATUS XMW_LOCATOR_MakeFromLocatorIpProgram(_in_  const XLOCATOR_IP_PROGRAM *pIp_program ,
												 _out_ XLOCATOR		         *pIp_program_ref )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeFromLocatorIpProgram)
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
XSTATUS XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(_in_  const XLOCATOR	    *pIp_program ,
												   _out_ XLOCATOR_IP_PROGRAM	*pIp_program_ref )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_MakeFromLocator)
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
XSTATUS XMW_LOCATOR_IP_PROGRAM_IsSame (_in_  const XLOCATOR_IP_PROGRAM	*pFirst_ip_program ,
										   _in_  const XLOCATOR_IP_PROGRAM	*pSecond_ip_program ,
										   _out_ XBOOL					*pIs_same )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_IsSame)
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
XSTATUS XMW_LOCATOR_IP_PROGRAM_IsLegal( _in_ const XLOCATOR_IP_PROGRAM    *pIp_program_locator ,
                                            _out_ XBOOL *pIs_legal )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_IsLegal)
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
XSTATUS XMW_LOCATOR_IP_PROGRAM_Copy (_out_ XLOCATOR_IP_PROGRAM		    *pDest_locator ,
										 _in_  const XLOCATOR_IP_PROGRAM	*pSource_locator )
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IP_PROGRAM_Copy)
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
XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator)
{
	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_MakeNull)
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
XSTATUS XMW_CA_Request(_in_ XMW_CA_REQUEST_INFO *pRequest_info, _in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_CA_Request)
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
XSTATUS XMW_CA_CancelRequest (_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_CA_CancelRequest)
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
void X48_Notify_CA_Request (_in_ XMW_CA_REQUEST_RESPONSE *pResponse, _in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_CA_Request)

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

	return;
}

/*===========================================================================*/
void X48_Notify_CA_Message (_in_ XULONG event_id, _in_ XULONG event_payload_handle)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_CA_Message)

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

	return;
}
#ifdef __cplusplus
#endif

                                                                
