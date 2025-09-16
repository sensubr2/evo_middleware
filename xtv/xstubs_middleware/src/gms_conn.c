/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "gms_test_support.h"
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static GMS_STUBS_TYPE			StubType 		= E_GMS_STUBS_TYPE_ASSERT; 
static GMS_CONN_CONFIGURE_CALLBACK	UserConnConfigure	= XNULL;
static GMS_CONN_RUN_CALLBACK		UserConnRun		= XNULL;
static GMS_CONN_STOP_CALLBACK		UserConnStop		= XNULL;
static GMS_CONN_FREE_CONN_CALLBACK	UserFreeConn		= XNULL;
static GMS_CONN_SET_POS_CALLBACK    UserConnSetPos		= XNULL;	
static GMS_CONN_SET_SPEED_CALLBACK    UserConnSetSpeed	= XNULL;	
static GMS_CONN_GET_POS_CALLBACK    	UserConnGetPos		= XNULL;
static GMS_CONN_SELECT_AV_SERVICE	UserSelectAVService = XNULL;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
XSTATUS XMW_CONN_Configure (_in_  XCONNID		conn_id,
			    _in_  const XLOCATOR	*src_cfg,                  
			    _in_  const XLOCATOR	*dest_cfg,
			    _out_ XCONNECTION		*pNew_connection,
			    _in_  XCONNECTION		existing_connection,
			    _in_  XRESOURCE_TYPE	resource_to_share)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Configure)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserConnConfigure == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				ret = UserConnConfigure(conn_id, src_cfg, dest_cfg, pNew_connection, existing_connection, resource_to_share);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_ConfigConn (_in_ const XLOCATOR	*src_cfg,
			     _in_ const XLOCATOR	*dest_cfg,
			     _in_ XCONN_CONFIG_INFO     *pConfig_info,
			     _out_ XCONNECTION		*pNew_connection)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_ConfigConn)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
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
                              _out_ XBOOL    *pPossible)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Id_Possible)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
                                        
/*===========================================================================*/
XSTATUS XMW_CONN_GetConnID (_in_ XCONNECTION	connection,
                            _out_ XCONNID	*pConn_id)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetConnID)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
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

	XDEBUG_HIGH_REPORT_0(0u, "Stub function XMW_CONN_Run, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;
		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserConnRun == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				ret = UserConnRun(connection);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
                                                                                                                            /* \XRPC_OFF */
/*===========================================================================*/
XSTATUS XMW_CONN_IsRunning (_in_ XCONNECTION	connection,
                            _out_ XBOOL		*pRunning)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_IsRunning)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
                                                                                                                            /* \XRPC_ON */
/*===========================================================================*/
XSTATUS XMW_CONN_Stop (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_Stop)
	XSTATUS ret;
	
	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function XMW_CONN_FreeCon, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserConnStop == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				ret = UserConnStop(connection, stop_mode);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_FreeConn (_in_ XCONNECTION	connection)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_FreeConn)
	XSTATUS ret;
	
	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function XMW_CONN_FreeCon, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserFreeConn == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				ret = UserFreeConn(connection);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_IsPending (_in_ XCONNECTION   connection,
                            _in_ XBOOL         *pPending)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_IsPending)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableAudioLangs(_in_ XCONNECTION	connection,
                                        _in_out_ XDATA		*pLangs)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetAvailableAudioLangs)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableSubtitleLangs(_in_ XCONNECTION	connection,
                                           _in_out_ XDATA	*pLangs)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetAvailableSubtitleLangs)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(_in_ XCONNECTION	connection,
                                                _in_out_ XDATA		*pLangs)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetAvailableClosedCaptionLangs)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_QueryStreamComponent (_in_ XCONNECTION				connection,
				       _in_ const MW_STREAM_COMPONENT_REF 	*component_ref,
				       _out_ XBOOL        			*pIs_running,
				       _out_ MW_STREAM_COMPONENT_DATA		*pComponent_data)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_QueryStreamComponent)
	XSTATUS ret;
	
	memset(&ret, 0, sizeof(ret));

	XDEBUG_LOW_REPORT_1(0u,"Stub function XMW_CONN_QueryStreamComponent, start stubType %d",StubType);
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_USER_TEST:
		*pIs_running = XTRUE;
			
			break;
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetMWInfo (_in_ XCONNECTION	   connection,
			    _out_ MW_XCONN_INFO	   *pMw_xconn_info)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetMWInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetFromTag (_in_ XCONN_MW_TAG	  tag,
			     _out_ XCONNECTION    *pConnection)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetFromTag)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetTag (_in_ XCONNECTION	connection,
			 _out_ XCONN_MW_TAG	*pTag)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetTag)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_AllowMWStop (_in_ XCONNECTION		connection,
			      _in_ XBOOL		is_stop_allowed)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_AllowMWStop)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default:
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
			     _in_ XULONG	    request_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_SetPosition)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

			
		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserConnSetPos == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				
				ret = UserConnSetPos(connection, from_where, position_milli, request_tag);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetPosition(_in_ XCONNECTION	connection,
			     _in_ XULONG	request_tag,
                             _out_ XDURATION	*pPosition_milli)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetPosition)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserConnGetPos == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				
				ret = UserConnGetPos(connection, request_tag, pPosition_milli);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_SetSpeed(_in_ XCONNECTION  connection,
                          _in_ XLONG        speed,
			  _in_ XULONG	    request_tag)
{	
	XDEBUG_DEFINE_FUNC(XMW_CONN_SetSpeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserConnSetSpeed== XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				
				ret = UserConnSetSpeed(connection, speed, request_tag);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetSpeed(_in_ XCONNECTION	connection,
			  _in_ XULONG		request_tag,
                          _out_ XLONG		*pSpeed)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetSpeed)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
                                                                                                   
/*===========================================================================*/
XSTATUS XMW_CONN_IsSpeedSupported(_in_ XCONNECTION	connection,
                                  _in_out_ XLONG	*pSpeed,
                                  _out_ XBOOL		*pIs_supported)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_IsSpeedSupported)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetDuration (_in_ XCONNECTION	connection,
			      _out_ XDURATION	*pPosition_milli)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetDuration)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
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
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamInfo (_in_  XCONNECTION	connection,
                                _out_ XSTREAM_INFO	*pStream_info)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetStreamInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_  XCONNECTION		connection,
                                         _in_  MW_STREAM_COMPONENT_REF 	*pComponent_ref,
                                         _out_ XBOOL        		*pIs_running,
                                         _out_ XSTREAM_COMPONENT_INFO	*pComponent_info)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetStreamComponentInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetActivityInfo (_in_   XCONNECTION      connection,
                                  _out_  XACTIVITY_INFO  *pActivityInfo)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetActivityInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetDeviceInfo(_in_   XCONNECTION    connection,
                               _in_   XDEVICE_REF   *pDevice_ref,
                               _out_  XDEVICE_INFO  *pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_GetDeviceInfo)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_AllocateDevice(_in_   XCONNECTION    connection,
                                _in_   XDEVICE_REF   *pDevice_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_AllocateDevice)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XSTATUS XMW_CONN_ReleaseDevice(_in_   XCONNECTION     connection,
                               _in_   XDEVICE_REF    *pDevice_ref)
{
	XDEBUG_DEFINE_FUNC(XMW_CONN_ReleaseDevice)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/* @brief  get   'src_locator' frontend type from middleware
    @param[out] frontend_type: as defined in enum "XFRONTEND_TYPE"
    @param[in] src_locator 
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @Called_By XTV PVR Services
*/

#ifndef RCM_CUNIT_TESTS
XSTATUS XMW_LOCATOR_GetFrontEndType (_in_ const XLOCATOR   *src_locator , _out_ XFRONTEND_TYPE *frontend_type)
{
	extern XBOOL isHttpFrontend;
	
	if(isHttpFrontend == XTRUE)
	{
		*frontend_type = XHTTP_FRONTEND;		
		return 0;
	}
	else
	{
		*frontend_type = XINVALID_FRONTEND;		
		return 0;
	}
}
#endif


/*===========================================================================*/
XSTATUS XMW_SelectAVService(_in_ XCONNECTION xconnection , 
							_in_ XLOCATOR *src_cfg)
{
	XDEBUG_DEFINE_FUNC(XMW_SelectAVService)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_GMS_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_GMS_STUBS_TYPE_USER_TEST:
			if (UserSelectAVService == XNULL )
			{
				XDEBUG_ASSERT(0);
			}
			else
			{
				ret = UserSelectAVService(xconnection, src_cfg);
			}
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}


/*****************************************************************************/
/***********************	Test support functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void GMS_SetStubType(GMS_STUBS_TYPE local_stubtype)
{	
	XDEBUG_DEFINE_FUNC(GMS_SetStubType)
	XDEBUG_LOW_REPORT_2( 0u, "Setting stup type, old stub type :%d  new stub type :%d \n", StubType,local_stubtype);
	StubType = local_stubtype;
}

/*===========================================================================*/
PUBFUNC void GMS_CONN_RegisterCallbacks(_in_  GMS_CONN_CONFIGURE_CALLBACK	conf_callback,
					_in_  GMS_CONN_RUN_CALLBACK		run_callback,
					_in_  GMS_CONN_STOP_CALLBACK		stop_callback,
					_in_  GMS_CONN_FREE_CONN_CALLBACK	free_conn_callback,
					_in_  GMS_CONN_SET_POS_CALLBACK conn_setpos_callback,
					_in_  GMS_CONN_SET_SPEED_CALLBACK 	conn_setspeed_callback,
					_in_  GMS_CONN_GET_POS_CALLBACK 	conn_getpos_callback,
					_in_ GMS_CONN_SELECT_AV_SERVICE conn_sel_av_svc)
{
	XDEBUG_DEFINE_FUNC(GMS_CONN_RegisterCallbacks)
	XDEBUG_LOW_REPORT_0( 0u, "GMS_CONN Registering Callbacks");
	UserConnConfigure = conf_callback;
	UserConnRun		  = run_callback;
	UserConnStop	  = stop_callback;
	UserFreeConn	  = free_conn_callback;
	UserConnSetPos    = conn_setpos_callback;
	UserConnSetSpeed  = conn_setspeed_callback;
	UserConnGetPos    = conn_getpos_callback;
	UserSelectAVService = conn_sel_av_svc;
}

