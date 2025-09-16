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
#include "xutils_common.h"
#include "rcm.h"
#include "pvr.h"
#include "xpvr_test_common.h"
#include "xpvr_test_xconn_db.h"
#include "xpvr_test_mw_simulation.h"
#include "gms_test_support.h"
#include "alarm.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)


#define XLOCATOR_TAG(pXlocator) (pXlocator)->type.file.tag
/*****************************************************************************\
  \Constants

\*****************************************************************************/

struct NEW_XLOCATOR_EVENT_
{
    XUCHAR  tag;
    XUCHAR  event_id[2];
    XUCHAR  service_id[2];
    XUCHAR  transport_stream_id[2];
    XUCHAR  original_network_id[2];
};
typedef struct NEW_XLOCATOR_EVENT_		NEW_XLOCATOR_EVENT;


typedef struct _EVENT_INFO
{
	NEW_XLOCATOR_EVENT	event;
	XULONG				skevt_start_time;
	XULONG				scheduled_st_offset;
	XDURATION			evt_duration;
	XDURATION			st_offset_in_ms;
	
} EVENT_INFO;




/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XCONNECTION xconn_counter = 1;
EVENT_INFO			*pst_eventlist;
XUSHORT				num_of_events;
int					current_event=0;
ALARM_ABS			mw_evt_alarm;
static XBOOL XMWSelectAVSvc_Is_Called = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



PRVFUNC XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts);

/*---------------------------------------------------------------------------*/
/** @brief Dispatcher which takes care of all the messages of function calls to MW from pvr
    @return XBOOL if managed to handle the function
*/
XBOOL PVR_TESTS_MW_FunctionDispatcher(XMSG *msg);
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/** @brief Dispatcher which takes care of all "regular" (non function call) messages sent from pvr
    @return XBOOL if managed to handle the msg
*/
XBOOL PVR_TESTS_MW_XmsgDispatcher(XMSG *msg);
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnConfigureEmulator(FMSG * msg,
											XBOOL* isHandled);
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnRunEmulator(FMSG * msg,
								XBOOL* isHandled);
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnStopEmulator(FMSG * msg,
											XBOOL* isHandled);
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnFreeEmulator(FMSG * msg,
								XBOOL* isHandled);

PRVFUNC XSTATUS PVR_TESTS_MW_SetPosEmulator(	FMSG * msg,
								XBOOL* isHandled);

PRVFUNC XSTATUS PVR_TESTS_MW_SetSpeedEmulator(	FMSG * msg,
								XBOOL* isHandled);
PRVFUNC XSTATUS PVR_TESTS_MW_GetPosEmulator(	FMSG * msg,
								XBOOL* isHandled);

PRVFUNC XSTATUS PVR_TESTS_MW_SelectAVServiceEmulator(FMSG * msg,
										 XBOOL* isHandled);

/*---------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_SetPfparams(PVR_TESTS_MW_FPARAMS		*pParams,
							   XCONNID					conn_id,
							   const XLOCATOR			*src_cfg,
							   const XLOCATOR			*dest_cfg,
							   XCONNECTION				*pNew_connection,
							   XCONNECTION				existing_connection,
							   XRESOURCE_TYPE			resource_to_share,
							   XLONG 					speed_or_pos,
							   XULONG					request_tag)
{	
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetPfparams)
	XSTATUS ret=XSTATUS_OK;
	if (pParams==XNULL) 
	{
			ret = XSTATUS_ERROR;
	}
	else 
	{
		pParams->conn_id=conn_id;
		pParams->src=src_cfg;
		pParams->dest=dest_cfg;
		pParams->pNew_connection=pNew_connection;
		pParams->existing_connection=existing_connection;
		pParams->resource_to_share=resource_to_share;
		pParams->speed_or_pos = speed_or_pos;
		pParams->request_tag  = request_tag;		
	}
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_GetNewXconn(XCONNECTION * pNew_connection)
{
	XSTATUS stat;
	if (pNew_connection == XNULL)
	{
		stat=XSTATUS_PARAM_ERROR;
	}
	else 
	{
		*pNew_connection=xconn_counter;
		xconn_counter++;
		stat=XSTATUS_OK;
	}
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_ConnConfigure (_in_ XCONNID		conn_id,
							_in_ const XLOCATOR	*src_cfg,                  
							_in_ const XLOCATOR	*dest_cfg,
							_out_ XCONNECTION   *pNew_connection,
							_in_ XCONNECTION	existing_connection,
							_in_ XRESOURCE_TYPE	resource_to_share)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnConfigure)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	SCENARIO_CODE sCode;

	if (!src_cfg || !dest_cfg || !pNew_connection)
	{
				XDEBUG_ERROR_0(0u,"Input not legal - null pointers");
				XDEBUG_ASSERT(XSTATUS_PARAM_ERROR);
	}
	else
	{		
		if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
		{
			switch (sFlags.conn_config_res)
			{
			case E_RETURN_OK_SYNC :  				
				/*allocate new connection*/
				PVR_TESTS_MW_GetNewXconn(pNew_connection);
				PVR_TESTS_InitXconnDbEntry(*pNew_connection);
				/*Notify panel connection succesful* - not needed - this only an async response function /
				//X48_CONN_Notify_Connected(*(pNew_connection),XCONN_CONNECT_RESULT_OKAY); /*= 0*/
				ret = XSTATUS_OK;
				break;
			
			case E_RETURN_OK_ASYNC :		/*allocate xconn and return connected to panel a_synch*/
			case E_RETURN_PENDING_ASYNC :	/* same - but return connection denied a_synch*/
			case E_RETURN_IP_ERR_ASYNC :
				
				pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
				msg = (FMSG *) malloc(sizeof(FMSG));
				FMSG_FUNC_NAME(msg)=XMW_ConnConfigure_func; /*set function name in msg*/
				FMSG_SOURCE(msg)=0; /*pvr*/
				msg->msg_class=PVR_TESTS_MSG_CLASS;
				msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												   /*ensures correct dispatcher handling*/
				/*allocate new connection*/
				PVR_TESTS_MW_GetNewXconn(pNew_connection);
				PVR_TESTS_InitXconnDbEntry(*pNew_connection);
				PVR_TESTS_MW_SetPfparams(pParams,conn_id,src_cfg,dest_cfg,pNew_connection,existing_connection,resource_to_share,NULL,NULL);
				FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
				XTVServicesMWSendMsg(msg);
				free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
				ret=XSTATUS_ASYNCHRONOUS;
				break;
			case E_RETURN_IN_USE_SYNC : 
				ret= XSTATUS_IN_USE;  /*=4, reason XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE= 1*/
				break;
			/*case 5 : 
				ret = XSTATUS_NOT_AVAILABLE;
				break;*/
			/*case 6 : 
				ret = XSTATUS_TUNER_CONFLICT;
				break;*/
			default :
				XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_config_res);
				break;
			}
		}
		else
		{	
			XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
			XDEBUG_ASSERT(0);
			ret = XSTATUS_ERROR;
		}
	}
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_ConnRun (_in_ XCONNECTION connection)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnRun)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
    SCENARIO_FLAGS sFlags;
	
	if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
	{
		switch (sFlags.conn_run_res)
		{
		case E_RETURN_OK_SYNC : 
			// not needed when reply sinc
			//X48_CONN_Notify_Running(connection,XCONN_RUN_RESULT_OKAY);
			ret = XSTATUS_OK;
			break;
		case E_RETURN_OK_ASYNC :
			pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
			msg = (FMSG *) malloc(sizeof(FMSG));
			FMSG_FUNC_NAME(msg)=XMW_ConnRun_func; /*set function name in msg*/
			FMSG_SOURCE(msg)=0; /*pvr*/
			msg->msg_class=PVR_TESTS_MSG_CLASS;
			msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												/*ensures correct dispatcher handling*/
			PVR_TESTS_MW_SetPfparams(pParams,XCONNID_PLAY1,XNULL,XNULL,XNULL,connection,XRESOURCE_TYPE_UNSPECIFIED,NULL,NULL);
			FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
			XTVServicesMWSendMsg(msg);
			free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
			ret = XSTATUS_ASYNCHRONOUS;
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_run_res);
			break;
		}	
	}
	else
	{	
		XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
		XDEBUG_ASSERT(0);
		ret = XSTATUS_ERROR;
	}
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_ConnStop (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnStop)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	
	if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
	{
		switch (sFlags.conn_stop_res)
		{
			case E_RETURN_OK_SYNC : 
			// not needed when reply sinc
//				X48_CONN_Notify_Stopped(connection,XCONN_STOP_RESULT_OKAY);
				ret = XSTATUS_OK;
				break;
			case E_RETURN_OK_ASYNC :
				pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
				msg = (FMSG *) malloc(sizeof(FMSG));
				FMSG_FUNC_NAME(msg)=XMW_ConnStop_func; /*set function name in msg*/
				FMSG_SOURCE(msg)=0; /*pvr*/
				msg->msg_class=PVR_TESTS_MSG_CLASS;
				msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												   /*ensures correct dispatcher handling*/
				PVR_TESTS_MW_SetPfparams(pParams,stop_mode,XNULL,XNULL,XNULL,connection,XRESOURCE_TYPE_UNSPECIFIED,NULL,NULL);
				FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
				XTVServicesMWSendMsg(msg);
				free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
				ret = XSTATUS_ASYNCHRONOUS;
				break;
			default :
				XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_stop_res);
				break;
		}	
	}
	else
	{	
		XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
		XDEBUG_ASSERT(0);
		ret = XSTATUS_ERROR;
	}
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_FreeConn (_in_ XCONNECTION	connection)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_FreeConn)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	
	if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
	{
		switch (sFlags.conn_free_res)
		{
			case E_RETURN_OK_SYNC : 
			// not needed when reply sinc
//				X48_CONN_Notify_Disconnected(connection,XCONN_DISCONNECT_RESULT_OKAY);
				ret = XSTATUS_OK;
				break;
			case E_RETURN_OK_ASYNC :
				pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
				msg = (FMSG *) malloc(sizeof(FMSG));
				FMSG_FUNC_NAME(msg)=XMW_ConnFree_func; /*set function name in msg*/
				FMSG_SOURCE(msg)=0; /*pvr*/
				msg->msg_class=PVR_TESTS_MSG_CLASS;
				msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												   /*ensures correct dispatcher handling*/
				PVR_TESTS_MW_SetPfparams(pParams,XCONNID_PLAY1,XNULL,XNULL,XNULL,connection,XRESOURCE_TYPE_UNSPECIFIED,NULL,NULL);
				FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
				XTVServicesMWSendMsg(msg);
				free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
				ret = XSTATUS_ASYNCHRONOUS;
				break;
			default :
				XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_free_res);
				break;
		}
	}
	else
	{	
		XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
		XDEBUG_ASSERT(0);
		ret = XSTATUS_ERROR;
	}
	return ret;
}
/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_SetPos (_in_ XCONNECTION connection,_in_ XPOSITION_OFFSET from_where,_in_ XDURATION position_milli,_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetPos)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	
	
	if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
	{
		
		
		switch (sFlags.conn_set_pos)
		{
			case E_RETURN_OK_SYNC : 
			// no need of any msg when reply sinc
			
				ret = XSTATUS_OK;
				break;
			case E_RETURN_OK_ASYNC :
				pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
				msg = (FMSG *) malloc(sizeof(FMSG));
				FMSG_FUNC_NAME(msg)=XMW_SetPos_func; /*set function name in msg*/
				FMSG_SOURCE(msg)=0; /*pvr*/
				msg->msg_class=PVR_TESTS_MSG_CLASS;
				msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												   /*ensures correct dispatcher handling*/
				PVR_TESTS_MW_SetPfparams(pParams,XCONNID_PLAY1,XNULL,XNULL,XNULL,connection,XRESOURCE_TYPE_UNSPECIFIED,position_milli,request_tag);
				FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
				XTVServicesMWSendMsg(msg);
				free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
				
				ret = XSTATUS_ASYNCHRONOUS;
				break;
			default :
				XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_free_res);
				break;
		}
	}
	else
	{	
		XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
		XDEBUG_ASSERT(0);
		ret = XSTATUS_ERROR;
	}
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_GetPos (_in_ XCONNECTION connection, _in_ XULONG request_tag, _out_ XDURATION *position_milli)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetPos)
	XSTATUS ret = XSTATUS_OK;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	static count = 0;

	/*if(count == 0)
	{
		ret = X_OK;
		*position_milli = 0;
		count++;
	}
	else
	{*/
	
	       *position_milli = 0;
		pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
		msg = (FMSG *) malloc(sizeof(FMSG));
		FMSG_FUNC_NAME(msg)=XMW_GetPos_func; /*set function name in msg*/
		FMSG_SOURCE(msg)=0; /*pvr*/
		msg->msg_class=PVR_TESTS_MSG_CLASS;
		msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
		/*ensures correct dispatcher handling*/
		PVR_TESTS_MW_SetPfparams(pParams,XCONNID_PLAY1,XNULL,XNULL,XNULL,connection,XRESOURCE_TYPE_UNSPECIFIED,position_milli,request_tag);
		FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
		XTVServicesMWSendMsg(msg);
		free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
		
					
		ret = XSTATUS_ASYNCHRONOUS;
	//}
	
	return ret;
}


/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_SetSpeed (_in_ XCONNECTION connection,_in_ XLONG speed,_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetSpeed)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	
	
	if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
	{
		
		
		switch (sFlags.conn_set_pos)
		{
			case E_RETURN_OK_SYNC : 
			// no need of any msg when reply sinc
			
				ret = XSTATUS_OK;
				break;
			case E_RETURN_OK_ASYNC :
				pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
				msg = (FMSG *) malloc(sizeof(FMSG));
				FMSG_FUNC_NAME(msg)=XMW_SetSpeed_func; /*set function name in msg*/
				FMSG_SOURCE(msg)=0; /*pvr*/
				msg->msg_class=PVR_TESTS_MSG_CLASS;
				msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												   /*ensures correct dispatcher handling*/
				PVR_TESTS_MW_SetPfparams(pParams,XCONNID_PLAY1,XNULL,XNULL,XNULL,connection,XRESOURCE_TYPE_UNSPECIFIED,speed,request_tag);
				FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
				XTVServicesMWSendMsg(msg);
				free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
				
				ret = XSTATUS_ASYNCHRONOUS;
				break;
			default :
				XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_free_res);
				break;
		}
	}
	else
	{	
		XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
		XDEBUG_ASSERT(0);
		ret = XSTATUS_ERROR;
	}
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_MW_SelectAVService (_in_ XCONNECTION xconnection , 
							_in_ XLOCATOR *src_cfg)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SelectAVService)
	XSTATUS ret;
	PVR_TESTS_MW_FPARAMS * pParams; /* struct of function parameters*/
	FMSG * msg;	
	SCENARIO_FLAGS sFlags;
	SCENARIO_CODE sCode;

	XMWSelectAVSvc_Is_Called = XTRUE;

	if (!src_cfg || (xconnection == XCONNECTION_INVALID))
	{
		XDEBUG_ERROR_0(0u,"Input not legal - null pointers");
		XDEBUG_ASSERT(XSTATUS_PARAM_ERROR);
	}
	else
	{		
		if ( PVR_TESTS_GetCurrentScenarioFlags(&sFlags) == X_OK) 
		{
			switch (sFlags.conn_config_res)
			{
			case E_RETURN_OK_SYNC :  				
				ret = XSTATUS_OK;
				break;
			
			case E_RETURN_OK_ASYNC :		/*allocate xconn and return connected to panel a_synch*/
				pParams = (PVR_TESTS_MW_FPARAMS *) malloc(sizeof(PVR_TESTS_MW_FPARAMS));
				msg = (FMSG *) malloc(sizeof(FMSG));
				FMSG_FUNC_NAME(msg)=XMW_SelAVSvc_func; /*set function name in msg*/
				FMSG_SOURCE(msg)=0; /*pvr*/
				msg->msg_class=PVR_TESTS_MSG_CLASS;
				msg->type = PVR_TESTS_MSG_TYPE_FUNC;/*change the class to pvr_mw_msg  and the type to func_msg*/
												   /*ensures correct dispatcher handling*/
				PVR_TESTS_InitXconnDbEntry(xconnection);
				PVR_TESTS_MW_SetPfparams(pParams,0,src_cfg,NULL,NULL,xconnection,0,NULL,NULL); 
				FMSG_P_FPARAM(msg)=pParams; /*update param struct in msg*/
				XTVServicesMWSendMsg(msg);
				free(msg);  /*new copy of msg is created by msg handler - no need for this one*/
				ret=XSTATUS_ASYNCHRONOUS;
				break;
				
			case E_RETURN_ERR_SYNC : 
				ret= XSTATUS_ERROR;  
				break;

			default :
				XDEBUG_ERROR_1(0u, "Unknown xconnection flag %%d", sFlags.conn_config_res);
				break;
			}
		}
		else
		{	
			XDEBUG_ERROR_0(0u, "Could not retrieve scenario flags");
			XDEBUG_ASSERT(0);
			ret = XSTATUS_ERROR;
		}
	}
	return ret;
}


/*===========================================================================*/
PUBFUNC void PVR_TESTS_MW_init(void)
{
	static int gmsinit = 1;
	if(gmsinit) {
		GMS_Init();
	}
	gmsinit =0;
	GMS_RegisterDispatcherFunc(PVR_TESTS_MW_FunctionDispatcher);
	GMS_RegisterDispatcherFunc(PVR_TESTS_MW_XmsgDispatcher);
	GMS_SetStubType(E_GMS_STUBS_TYPE_USER_TEST);
	GMS_CONN_RegisterCallbacks(	PVR_TESTS_MW_ConnConfigure,
								PVR_TESTS_MW_ConnRun,
								PVR_TESTS_MW_ConnStop,
								PVR_TESTS_MW_FreeConn,
								PVR_TESTS_MW_SetPos,
								PVR_TESTS_MW_SetSpeed,
								PVR_TESTS_MW_GetPos,
								PVR_TESTS_MW_SelectAVService);
}

/*****************************************************************************/

PUBFUNC void PVR_TESTS_MW_terminate(void) {

	GMS_ResetDispatcherCount();
}

/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL PVR_TESTS_MW_FunctionDispatcher(FMSG * msg)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_FUNCTION_Dispatcher)
	XBOOL isHandled = XFALSE; 
	
	if ((msg->msg_class == PVR_TESTS_MSG_CLASS) &&
		(msg->type == PVR_TESTS_MSG_TYPE_FUNC))
	{	
		switch (FMSG_FUNC_NAME(msg))
		{
		case XMW_ConnConfigure_func:
			PVR_TESTS_MW_ConnConfigureEmulator(msg,&isHandled);
			break;
		case XMW_ConnStop_func:
			PVR_TESTS_MW_ConnStopEmulator(msg,&isHandled);
			break;
		case XMW_ConnRun_func :
			PVR_TESTS_MW_ConnRunEmulator(msg,&isHandled);
			break;
		case XMW_ConnFree_func :
			PVR_TESTS_MW_ConnFreeEmulator(msg,&isHandled);
			break;
		case XMW_SetPos_func :
			PVR_TESTS_MW_SetPosEmulator(msg,&isHandled);
			break;
		case XMW_SetSpeed_func :
			PVR_TESTS_MW_SetSpeedEmulator(msg,&isHandled);
			break;	
		case XMW_GetPos_func :
			PVR_TESTS_MW_GetPosEmulator(msg,&isHandled);
			break;

		case XMW_SelAVSvc_func :
			PVR_TESTS_MW_SelectAVServiceEmulator(msg,&isHandled);
			break;
			
		default : 
			XDEBUG_ERROR_1(0u, "Unknown function name code %%c", FMSG_FUNC_NAME(msg));
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		} /* switch - func name*/		
		if (FMSG_SOURCE(msg)==2)
		{  /*msg from MW - msg was handled - not needed any more*/
			free(FMSG_P_FPARAM(msg));
		}	
	} /* if - pvr func msg*/
	if((msg->msg_class == XUTILS_MSG_CLASS) &&
		(msg->type == E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START))
	{		
		XUTIL_ReceiveMessage(msg,&isHandled);

	}
		
	return isHandled; 
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL PVR_TESTS_MW_XmsgDispatcher(XMSG *msg)
{	
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_XMSG_Dispatcher)
	XSTATUS status; 
	XBOOL isHandled = XFALSE; 
	XBOOL dummyBool;
	if (msg->msg_class != PVR_TESTS_MSG_CLASS)
	{
		status=PVR_TESTS_XTV_ReceiveMessage(msg,&dummyBool);
		if (status == X_OK)
		{
			isHandled = XTRUE ; 
		}
		else
		{ 
			XDEBUG_ASSERT(0);
		}
	}
	else
	{
			XDEBUG_ERROR_1(0u, "XTV_recieveMessage improper msg type %%d", PVR_TESTS_MSG_CLASS);
			XDEBUG_ASSERT(0);
	}
	return isHandled; 
}
/*---------------------------------------------------------------------------*/
/** @brief MW simulator for XMW_CONN_Configure.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
	@param[in] conn_id				ID of the connection to be configured
    @param[in] src_cfg				Source of the connection
    @param[in] dest_cfg				Destination of the connection
    @param[out] pNew_connection		Unique handle that identifies this configuration
    @param[in] existing_connection  Existing xconnection to share a resource	with;
									for non-sharing == #XCONNECTION_INVALID
    @param[in] resource_to_share	bit mask of which type of resource to share. This
 									parameter could be the source of the existing_connection,
									the destination of the existing_connection, or both of them.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS	If a notification is expected to follow.
    @return #XSTATUS_IN_USE			If the required resources are in use.
    @return Other #XSTATUS value	if an error occurred.
*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnConfigureEmulator(FMSG * msg,
										 XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnConfigureEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	extern XBOOL bIsLiveStoppedReceived;

	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(*(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->pNew_connection));
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_config_res)
		{
		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
			
		case E_RETURN_OK_ASYNC : /* async succesful case*/
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Connected(*(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->pNew_connection),XCONN_CONNECT_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
			
		case E_RETURN_PENDING_ASYNC :
			bIsLiveStoppedReceived=XTRUE;
			if (FMSG_SOURCE(msg)==0)
			{
				FMSG_SOURCE(msg)++;
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{
				status = X48_CONN_Notify_Connected(XCONNECTION_INVALID,XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
				FMSG_SOURCE(msg)++;
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break; /* consider entering CONNECT_RESULT in the reason field*/

		case E_RETURN_IP_ERR_ASYNC : /* async succesful case*/
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Connected(*(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->pNew_connection),XCONN_CONNECT_RESULT_ERROR_NAME_LOOKUP_FAILED);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
			
		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_config_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		}
	}
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnRunEmulator(	FMSG * msg,
								XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnRunEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection);
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_run_res)
		{
		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
		case E_RETURN_OK_ASYNC : /* async succesful case*/
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Running(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,XCONN_RUN_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
		case E_RETURN_PENDING_ASYNC :
			if (FMSG_SOURCE(msg)==0)
			{
				FMSG_SOURCE(msg)++;
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Running(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,XCONN_RUN_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break; /* consider entering CONNECT_RESULT in the reason field*/

		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_run_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		} /* switch */ 
	} /* else */
	return status;
};

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnStopEmulator(	FMSG * msg,
								XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnStopEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection);
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_stop_res)
		{
		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
		case E_RETURN_OK_ASYNC : /* async succesful case*/
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Stopped(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,XCONN_STOP_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
		case E_RETURN_PENDING_ASYNC :
			if (FMSG_SOURCE(msg)==0)
			{
				FMSG_SOURCE(msg)++;
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Stopped(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,XCONN_STOP_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break; /* consider entering CONNECT_RESULT in the reason field*/
		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_stop_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		} /* switch */ 
	} /* else */
	return status;
};

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_ConnFreeEmulator(	FMSG * msg,
								XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_ConnFreeEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection);
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_free_res)
		{
		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
		case E_RETURN_OK_ASYNC : /* async succesful case*/
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Disconnected(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,XCONN_DISCONNECT_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
		case E_RETURN_PENDING_ASYNC :
			if (FMSG_SOURCE(msg)==0)
			{
				FMSG_SOURCE(msg)++;
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Disconnected(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,XCONN_DISCONNECT_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break; /* consider entering CONNECT_RESULT in the reason field*/
		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_free_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		} /* switch */ 
	} /* else */
	return status;
};

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_SetPosEmulator(	FMSG * msg,
								XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetPosEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection);
	
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_set_pos)
		{
		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
		case E_RETURN_OK_ASYNC : /* async succesful case*/
			
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				
				status = X48_CONN_Notify_Position (((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->speed_or_pos,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->request_tag);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_free_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		} /* switch */ 
	} /* else */
	return status;
};

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_SetSpeedEmulator(	FMSG * msg,
								XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetSpeedEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection);
	
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_set_speed)
		{
		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
		case E_RETURN_OK_ASYNC : /* async succesful case*/
			
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				
				status = X48_CONN_Notify_Speed(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->speed_or_pos,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->request_tag);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_free_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		} /* switch */ 
	} /* else */
	return status;
};

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_MW_GetPosEmulator(	FMSG * msg,
								XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SetPosEmulator)
	XSTATUS status = X_OK; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	static int pos = 1;

	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb(((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection);

	/*status = X48_CONN_Notify_Position (((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->speed_or_pos,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->request_tag);*/
	/*status = X48_CONN_Notify_Position(((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,pos,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->request_tag);
	pos++;*/
	
	if (FMSG_SOURCE(msg)== 0)
	{  /* = pvr -  original msg from pvr - move msg to the end of queue*/		
		FMSG_SOURCE(msg)++;		/*  set source to gms*/
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
		XTVServicesMWSendMsg(msg);
		*isHandled = XTRUE ; 
	}
	else
	{   /*SOURCE = 1 = gms msg - handle function*/
		
		status = X48_CONN_Notify_Position (((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection,pos,((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->request_tag);
		FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
		pos++;
		if (status == X_OK)
		{
			*isHandled = XTRUE ; 
		}
	}
			
		

	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief MW simulator for XMW_SelectAVService.  Simulates according to 
			scenarios SCENARIO_FLAGS struct
 */
PRVFUNC XSTATUS PVR_TESTS_MW_SelectAVServiceEmulator(FMSG * msg,
										 XBOOL* isHandled)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_MW_SelectAVServiceEmulator)
	XSTATUS status; 
	SCENARIO_CODE xconn_scenario_code;
	SCENARIO_FLAGS xconn_res_flags;
	extern XBOOL bIsLiveStoppedReceived;

	
	xconn_scenario_code = PVR_TESTS_GetScenarioCodeFromXconnDb((((PVR_TESTS_MW_FPARAMS*)FMSG_P_FPARAM(msg))->existing_connection));
	status = PVR_TESTS_GetScenarioFlags(&xconn_res_flags,xconn_scenario_code);
	if ( status != XSTATUS_OK ) 
	{
		XDEBUG_ERROR_0(0u, "failed getting scenario flags");
		XDEBUG_ASSERT(0);
	}
	else 
	{
		switch (xconn_res_flags.conn_config_res)
		{

		case E_RETURN_OK_SYNC : /* sync case. msg should not have been sent*/
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break;
			
		case E_RETURN_OK_ASYNC : 
			if (FMSG_SOURCE(msg)== 0)
			{  /* = pvr -  original msg from pvr - move msg to the end of queue*/
				FMSG_SOURCE(msg)++;		/*  set source to gms*/
				X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
				XTVServicesMWSendMsg(msg);
				*isHandled = XTRUE ; 
			}
			else
			{   /*SOURCE = 1 = gms msg - handle function*/
				status = X48_CONN_Notify_Connected((((PVR_TESTS_MW_FPARAMS*)(FMSG_P_FPARAM(msg)))->existing_connection),XCONN_CONNECT_RESULT_OKAY);
				FMSG_SOURCE(msg)++; /* = 2 = MW - finished handling*/
				if (status == X_OK)
				{
					*isHandled = XTRUE ; 
				}
			}
			break;
			
		 case E_RETURN_ERR_SYNC:
			XDEBUG_ERROR_1(0u, "Unexpected connection result flag - should not have reached here - %d ",xconn_res_flags.conn_config_res);
			status = XSTATUS_PARAM_ERROR;
			XDEBUG_ASSERT(0);
			break; 	
			
		default :
			XDEBUG_ERROR_1(0u, "Unknown result flag %%d",xconn_res_flags.conn_config_res);
			XDEBUG_ASSERT(0);
			break;  /* no available function*/ 
		}
	}
	return status;
}

PUBFUNC XBOOL PVR_TESTS_MW_Get_XMWSelectAVServiceIsCalled(void)
{
	return XMWSelectAVSvc_Is_Called; 
}

PUBFUNC void PVR_TESTS_MW_Set_XMWSelectAVServiceIsCalled(XBOOL val)
{
	XMWSelectAVSvc_Is_Called = val; 
}


/*---------------------------------------------------------------------------*/


/** @brief Checks if two locators are the same.
    @param[in] pFirst_locator   First locator
    @param[in] pSecond_locator   Second locator
    @param[out] pIs_same   XTRUE if both locators are the same, XFALSE if not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see	XMW_LOCATOR_EVENT_IsSame(), XMW_LOCATOR_FILE_IsSame(), XMW_LOCATOR_DECODER_IsSame(),
 	XMW_LOCATOR_IsSameService()

    @Called_By XTV PVR Services
*/
//XSTATUS XMW_LOCATOR_IsSame (
//							_in_ const 	XLOCATOR				*pFirst_locator/* \XRPC IN */,
//							_in_ const 	XLOCATOR				*pSecond_locator/* \XRPC IN */,
//							_out_ XBOOL					*pIs_same/* \XRPC OUT */)
//{
//	XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSame)
//	if (!pFirst_locator || !pSecond_locator || !pIs_same)
//	{
//		XDEBUG_ERROR_0(0u, "Null pointer input");
//	}
//  
//  if ( (pFirst_locator->decoder_id == pSecond_locator->decoder_id) &&
//    (pFirst_locator->tag == pSecond_locator->tag) )
//  {
//    *pIs_same = XTRUE;
//  }
//  else
//  {
//    *pIs_same = XFALSE;
//  }
//	return 0;
//}
/*
PUBFUNC XSTATUS XMW_LOCATOR_IsSame (_in_  const XLOCATOR  *pFirst_locator,
                                    _in_  const XLOCATOR  *pSecond_locator,
                                    _out_ XBOOL           *pIs_same)
{  
  XSTATUS status = XSTATUS_OK;
  XUSHORT temp1,temp2;

  XDEBUG_DEFINE_FUNC(XMW_LOCATOR_IsSame)
}
*/

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XTwoBytesToUshort(_out_ XUSHORT	*val, _in_	const XUCHAR *bts)
{
	 XDEBUG_DEFINE_FUNC(XTwoBytesToUshort)

	XSTATUS status = XSTATUS_OK;


    *val = (XUSHORT)((bts[0]<<8) + bts[1]);

    return (status);
}

XTIME	system_time;

PUBFUNC void GMS_CONN_LoadEvents( EVENT_INFO *pst_event_info, XSHORT evt_cnt)
{

	TDATE_GetCurrent(&system_time);

	pst_eventlist = pst_event_info;
	num_of_events = evt_cnt;
	current_event = 0;
}

#define TIMER_START_OFFSET	(1)
PRVFUNC XSTATUS EventAlarmCb (_in_out_ ALARM_ABS *pAlarm)
{	
	EVENT_INFO *pst_currentevent;
	XLOCATOR_EVENT evt_locator;
	XCONN_EVENT_INFO evt_info;
	XTIME st_time;

	/* Get the event information */
	pst_currentevent = pAlarm ->userdata;
	
	evt_locator.tag = pst_currentevent->event.tag;
	
	evt_locator.event_id [0] = pst_currentevent->event.event_id[0];
	evt_locator.event_id [1] = pst_currentevent->event.event_id[1];

	evt_locator.service_id[0]= pst_currentevent->event.service_id[0];
	evt_locator.service_id[1]= pst_currentevent->event.service_id[1];

	evt_locator.transport_stream_id [0]= pst_currentevent->event.transport_stream_id[0];
	evt_locator.transport_stream_id [1]= pst_currentevent->event.transport_stream_id[1];

	evt_locator.original_network_id[0]=pst_currentevent->event.original_network_id[0];
	evt_locator.original_network_id[1]=pst_currentevent->event.original_network_id[1];
	
	evt_info .duration = pst_currentevent->evt_duration;
	evt_info .start_time .time = pst_currentevent->skevt_start_time;

	evt_info.cached = NULL;
	evt_info.extended=NULL;
	
	/* Notify arrival of new event to PVR */
#if 0	
	X48_XCONN_EVENT_Notify_Status(
						1,
						&evt_locator,
						XCONN_EVENT_STATUS_NEW_EVENT );
#endif

	/* Notify new event information to PVR */
	X48_XCONN_EVENT_Notify_Info(
						1,
						&evt_info );

	printf ( "\nMY_DEBUG=> Notifying currprogram %d \n",evt_locator.event_id [1]  );

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);

	++current_event;
	
	pst_currentevent = &pst_eventlist [ current_event ];	
	
	evt_locator.tag = pst_currentevent->event.tag;
	
	evt_locator.event_id [0] = pst_currentevent->event.event_id[0];
	evt_locator.event_id [1] = pst_currentevent->event.event_id[1];

	evt_locator.service_id[0]= pst_currentevent->event.service_id[0];
	evt_locator.service_id[1]= pst_currentevent->event.service_id[1];

	evt_locator.transport_stream_id [0]= pst_currentevent->event.transport_stream_id[0];
	evt_locator.transport_stream_id [1]= pst_currentevent->event.transport_stream_id[1];

	evt_locator.original_network_id[0]=pst_currentevent->event.original_network_id[0];
	evt_locator.original_network_id[1]=pst_currentevent->event.original_network_id[1];
	
	evt_info .duration = pst_currentevent->evt_duration;
	evt_info .start_time .time = pst_currentevent->skevt_start_time;

	evt_info.cached = NULL;
	evt_info.extended=NULL;

	/* Notify arrival of new event to PVR */
	X48_XCONN_EVENT_Notify_Status(
						1,
						&evt_locator,
						XCONN_EVENT_STATUS_NEW_EVENT );

	/* Notify new event information to PVR */
	X48_XCONN_EVENT_Notify_Info(
						1,
						&evt_info );

	printf ( "\nMY_DEBUG=> Notifying nextprogram %d as %dth event\n",evt_locator.event_id [1], current_event  );

	/* Move to the next event information */		
	if(current_event<num_of_events)
	{
		
		mw_evt_alarm.timer_proc = EventAlarmCb;
		mw_evt_alarm.userdata = pst_currentevent;
		mw_evt_alarm.time.time = pst_currentevent->skevt_start_time - TIMER_START_OFFSET;	
		ALARM_SetABS (&mw_evt_alarm);

	}		
}



PUBFUNC void GMS_StartEventMonitoring ( void )
{
	EVENT_INFO *pst_currentevent;
	XLOCATOR_EVENT evt_locator;
	XCONN_EVENT_INFO evt_info;

	
	evt_locator.tag = 16;
	
	evt_locator.event_id [0] = 0;
	evt_locator.event_id [1] = 1;

	evt_locator.service_id[0]= 0;
	evt_locator.service_id[1]= 1;

	evt_locator.transport_stream_id [0]= 0;
	evt_locator.transport_stream_id [1]= 1;

	evt_locator.original_network_id[0] = 0;
	evt_locator.original_network_id[1] = 1;
	
	evt_info .duration = 10000;
	evt_info .start_time .time = 0;

	evt_info.cached = NULL;
	evt_info.extended=NULL;

	/* Notify arrival of new event to PVR */
	X48_XCONN_EVENT_Notify_Status(
						1,
						&evt_locator,
						XCONN_EVENT_STATUS_NEW_EVENT );

	/* Notify new event information to PVR */
	X48_XCONN_EVENT_Notify_Info(
						1,
						&evt_info );

	pst_currentevent = &pst_eventlist [ current_event ];	

	mw_evt_alarm.timer_proc = EventAlarmCb;
	mw_evt_alarm.userdata = pst_currentevent;
	mw_evt_alarm.time .time= pst_currentevent->skevt_start_time-TIMER_START_OFFSET;
	
	ALARM_SetABS (&mw_evt_alarm);
	
}


/*===========================================================================*/
XSTATUS XMW_PROGRAM_GetDuration (_in_  const XLOCATOR_FILE	*pFile,
                             	 _out_ XDURATION			*pDuration)
{
	XTIME current_time;
	
	TDATE_GetCurrent(&current_time);
	
	*pDuration = TDATE_Diff(current_time,system_time);
	
	return X_OK;
}


