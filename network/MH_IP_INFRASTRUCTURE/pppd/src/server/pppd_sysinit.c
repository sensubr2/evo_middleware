
/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd log
 * This file API definations related to log for pppd server and pppd client.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <string.h>
#include <ssm_api_componentrecord.h>
#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_messages.h>
#include <diag.h>
#include <diag_log.h>
#include <sysinit_api.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <systemutil_thread.h>
#include <memman_api.h>
#include <ncm.h>
#include <ncm_ppp_protocol.h>
#include <pppd_api.h>
#include <pppd_common.h>
#include <modem_data.h>
#include <errno.h>
/** @brief  PPPD Server context structure */
static PPPD_SERVER_Info serverInfo_g; 

/** @brief Local Variables defined for Runlevel managemnt */
static SYSINIT_API_RunLevelNotification ServerRunLevel_current = SYSINIT_API_RunLevelNotificationUndef;

/** @brief Local Functions declarations */ 
SYSTEM_STATUS PPPD_SERVER_thread_create();

#define TIMEOUTVAL 90

/*****************************************************************************************/
/**  @briefPPPD_RunLevelReq_initialise 
 *
 *  This function initilizes PPPD server side component like Memman ,Diag ,ITC etc.
 *
 *
 *  @return PPPD_STATUS_OK in case of success
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_RunLevelReq_initialise(void)
{
    SYSTEM_STATUS lret = SYSINIT_STATUS_OK;
     PPPD_PRINT_INFO("Entering PPPD SERVER PROCESS... PPPD_RunLevelReq_initialise \n ");	
    if (ServerRunLevel_current != SYSINIT_API_RunLevelNotificationUndef) 
    {
		PPPD_PRINT_ERROR("%s: Error- Current Runlevel is %d, so cannot move to Initialize \n",
				__FUNCTION__, ServerRunLevel_current);
        lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
		return lret;
    }
	
	lret = PPPD_server_diaglog_init();
	if (lret != PPPD_STATUS_OK)
	{
    	PPPD_PRINT_INFO("Failed to Initialize Diag library\n");	
		return lret;
	}
	PPPD_LOG_FN_ENTRY(("pppd_RunLevelReq_Initialise"));
	
	lret = PPPD_server_memman_init();
	if (lret != PPPD_STATUS_OK)
	{
		/* Cleanup */
		PPPD_server_diaglog_term();
		PPPD_PRINT_ERROR(("Failed to initialize memory library."));
		return lret;
	}

	lret = PPPD_server_itc_init(&serverInfo_g.itc_info);
	if (lret != PPPD_STATUS_OK)
	{
		/* Cleanup */
		PPPD_server_memman_term();
		PPPD_server_diaglog_term();
		PPPD_PRINT_ERROR(("Failed to initialize Inter Thread Communication library."));
		return lret;
	}
	
	PPPD_LOG_INFO(("******itcfd %d\n",serverInfo_g.itc_info.itcFd));
	{
		struct pollfd *pollItcFd = &serverInfo_g.poll_info.fds[ITC_FD]; 
		pollItcFd->fd = serverInfo_g.itc_info.itcFd;
		pollItcFd->events = POLL_EVENTS;
		serverInfo_g.poll_info.max_fds = 1;
	}

	lret = PPPD_SERVER_ipc_init(&serverInfo_g); 

	PPPD_LOG_INFO(("ServerInfo_g.itc_info.itc_handle  %x\n",serverInfo_g.itc_info.itc_handle));
	if (lret != PPPD_STATUS_OK)
	{
		/* Cleanup */
		PPPD_server_itc_destroy(&serverInfo_g.itc_info);
		PPPD_server_memman_term();
		PPPD_server_diaglog_term();
		PPPD_PRINT_ERROR(("Failed to initialize Inter Process Communication library."));
		return lret;
	}

	lret = PPPD_SERVER_thread_create( );
	if (lret != PPPD_STATUS_OK)
	{
		/* Cleanup */
		PPPD_SERVER_ipc_destroy(serverInfo_g.ipc_info.srv_ipc_handle);
		PPPD_server_itc_destroy(&serverInfo_g.itc_info);
		PPPD_server_memman_term();
		PPPD_server_diaglog_term();
		PPPD_PRINT_ERROR(("Failed to initialize thread and "
					"double list library and to create "
					"the PPPD main thread."));
		return lret;
	}
	serverInfo_g.processListHead = NULL;
	PPPD_SERVER_processListInit(&serverInfo_g.processListHead);
	ServerRunLevel_current = SYSINIT_API_RunLevelNotificationInitialised;
	serverInfo_g.ePPPD_State = PPPD_State_Init;
	PPPD_LOG_INFO(("PPPPD SERVER PROCESS Initialized Successfully \n "));
	return PPPD_STATUS_OK;
}

/*****************************************************************************************/
/**  @brief  PPPD_RunLevelReq_prepare
 *
 *  This function changes the PPPD Server Process State/RunLevel to 
 *  SYSINIT_RunLevelRequestPrepare .
 *
 *
 *  @return SYSINIT_STATUS_OK in case of success
 *  @return SYSINIT_STATUS_NOT_OK in case of failure
 *  @return SYSINIT_STATUS_IPC_PROBLEM in case if IPC error has occurred
 *  @return SYSINIT_STATUS_ACTION_NOT_ALLOWED in case the component has attempted to perform an 
 *                                            illegal action or asked for unknown runlevel change 
 *  @return SYSINIT_STATUS_NOT_IMPLEMENTED in case if API is not implemented 
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_RunLevelReq_prepare(void)
{
    SYSTEM_STATUS lret = SYSINIT_STATUS_OK;
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    
	if ((serverInfo_g.ePPPD_State == PPPD_State_Init) 
			&& (ServerRunLevel_current == SYSINIT_API_RunLevelNotificationInitialised))  
	{
#if !MOCKS 
		/*	ncm_ppp interface TO BE TESTED ONSITE*/
		PPPD_LOG_INFO(("NCM_DynamicProtocolRegister ...... \n"));
		NCM_PPP_Registration_t ncm_ppp_protocol;
		ncm_ppp_protocol.type = NCM_DYNAMIC_PROTOCOL_PPP;
		ncm_ppp_protocol.init = &PPPD_Init;
		ncm_ppp_protocol.term = &PPPD_Term;
		ncm_ppp_protocol.open = &PPPD_Open;
		ncm_ppp_protocol.close = &PPPD_Close;
		ncm_ppp_protocol.getOptions = &PPPD_GetOptions;
        ncm_ppp_protocol.registerCallback = &PPPD_RegisterClient;
        ncm_ppp_protocol.unregisterCallback = &PPPD_UnRegisterClient;
		lret = NCM_DynamicProtocolRegister((NCM_DynamicProtocolRegistration_t*)&ncm_ppp_protocol);
		if(lret == NCM_STATUS_OK)
		{
			PPPD_LOG_INFO(("NCM_DynamicProtocolRegister success\n"));
			lret = SYSINIT_STATUS_OK;
		}
		else
		{
			PPPD_LOG_ERROR(("NCM_DynamicProtocolRegister failed"));
			lret = SYSINIT_STATUS_NOT_OK;
		}
#endif
		/* Now initialize the modem */
		lret = MODEM_DATA_Init();
		if( lret != MODEM_DATA_STATUS_OK )
		{
			PPPD_LOG_ERROR(( " Failed MODEM_init, Error code <%d> \n",lret));
			lret = SYSINIT_STATUS_NOT_OK;
		}
		else 
		{
			PPPD_LOG_INFO(("Updating to Prepared State \n "));
			ServerRunLevel_current = SYSINIT_API_RunLevelNotificationPrepared;
			lret = SYSINIT_STATUS_OK;
		}
	}
    else
    {
		PPPD_LOG_ERROR(("Current runlevel is %d \n", ServerRunLevel_current));
		PPPD_LOG_ERROR(("We are not in Initialized state so that we can not change to Prepare run level."));
        lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
    }

	PPPD_LOG_INFO(( " Returning with Code <%d> \n",lret));
	PPPD_LOG_INFO(( " SYS_INI_STATUS_OK=<%d> \n",SYSINIT_STATUS_OK));
    return lret;

}
/*****************************************************************************************/
/**  @brief PPPD_RunLevelReq_active
 *
 *  This function changes the PPPD Server Process State/RunLevel to 
 *  SYSINIT_RunLevelRequestActive.
 *
 *
 *  @return SYSINIT_STATUS_OK in case of success
 *  @return SYSINIT_STATUS_NOT_OK in case of failure
 *  @return SYSINIT_STATUS_IPC_PROBLEM in case if IPC error has occurred
 *  @return SYSINIT_STATUS_ACTION_NOT_ALLOWED in case the component has attempted to perform an 
 *                                            illegal action or asked for unknown runlevel change 
 *  @return SYSINIT_STATUS_NOT_IMPLEMENTED in case if API is not implemented 
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_RunLevelReq_active(void)
{
    SYSTEM_STATUS lret = SYSINIT_STATUS_OK;
    PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if (((serverInfo_g.ePPPD_State == PPPD_State_Init)||
				((serverInfo_g.ePPPD_State == PPPD_State_Start))) && 
			((ServerRunLevel_current == SYSINIT_API_RunLevelNotificationPrepared)
			 ||(ServerRunLevel_current==SYSINIT_API_RunLevelNotificationPVR)))
    {
        ServerRunLevel_current = SYSINIT_API_RunLevelNotificationActive;
		serverInfo_g.ePPPD_State = PPPD_State_Start;
		PPPD_LOG_INFO(("Updating to Active State \n "));
	}
	else
	{
		PPPD_LOG_ERROR(("Current runlevel is %d \n", ServerRunLevel_current));
		PPPD_LOG_ERROR(("We are neither in Prepare nor PVR state so that we can not change to Active run level."));
		lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
	}
    return lret;
}


/*****************************************************************************************/
/**  @brief PPPD_RunLevelReq_PVR
 *
 *  This function changes the PPPD Server Process State/RunLevel to 
 *  SYSINIT_RunLevelRequestPVR.
 *
 *
 *  @return SYSINIT_STATUS_OK in case of success
 *  @return SYSINIT_STATUS_NOT_OK in case of failure
 *  @return SYSINIT_STATUS_IPC_PROBLEM in case if IPC error has occurred
 *  @return SYSINIT_STATUS_ACTION_NOT_ALLOWED in case the component has attempted to perform an 
 *                                            illegal action or asked for unknown runlevel change 
 *  @return SYSINIT_STATUS_NOT_IMPLEMENTED in case if API is not implemented 
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_RunLevelReq_PVR(void)
{
    SYSTEM_STATUS lret = SYSINIT_STATUS_OK;
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if (((serverInfo_g.ePPPD_State == PPPD_State_Init)||
				((serverInfo_g.ePPPD_State == PPPD_State_Start))) && 
			 (ServerRunLevel_current==SYSINIT_API_RunLevelNotificationActive))  
    {
        ServerRunLevel_current = SYSINIT_API_RunLevelNotificationPVR;
		PPPD_LOG_INFO(("Updating to PVR State \n "));
    }
    else
    {
		PPPD_LOG_ERROR(("Current runlevel is %d \n", ServerRunLevel_current));
		PPPD_LOG_ERROR(("We are neither in Prepare nor Active state so that we can not change to PVR run level."));
        lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
    }
    return lret;
}


/*****************************************************************************************/
/**  @brief PPPD_RunLevelReq_shutdown 
 *
 *  This function changes the PPPD Server Process State/RunLevel to 
 *  SYSINIT_RunLevelRequestShutdown.
 *
 *  @return SYSINIT_STATUS_OK in case of success
 *  @return SYSINIT_STATUS_NOT_OK in case of failure
 *  @return SYSINIT_STATUS_IPC_PROBLEM in case if IPC error has occurred
 *  @return SYSINIT_STATUS_ACTION_NOT_ALLOWED in case the component has attempted to perform an 
 *                                            illegal action or asked for unknown runlevel change 
 *  @return SYSINIT_STATUS_NOT_IMPLEMENTED in case if API is not implemented 
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_RunLevelReq_shutdown()
{
    SYSTEM_STATUS lret  = PPPD_STATUS_OK;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
     PPPD_PRINT_INFO("Entering PPPD SERVER PROCESS... PPPD_RunLevelReq_shutdown \n ");	

	if (((serverInfo_g.ePPPD_State == PPPD_State_Init)||
				((serverInfo_g.ePPPD_State == PPPD_State_Start))) && 
			((ServerRunLevel_current == SYSINIT_API_RunLevelNotificationPVR)
			 ||(ServerRunLevel_current==SYSINIT_API_RunLevelNotificationActive)))  
    {
		PPPD_CLIENT_Msg* client_msg = PPPD_SERVER_ALLOC(sizeof(PPPD_CLIENT_Msg));
		client_msg->ClientShutdownMsg.type =  PPPD_SHUTDOWN;
		PPPD_ITCMsg itc_msg;
		itc_msg.recv_msg = client_msg;
		itc_msg.msg_id = 0;
		itc_msg.msg_len = sizeof(PPPD_CLIENT_Msg);
		itc_msg.ConnHandle = 0;

		/*initialising the shutdown semaphore */
		if(sem_init(&serverInfo_g.shutdown_sem, 0, 0))
		{
			PPPD_LOG_ERROR(("sem_init failed for shutdown_sem \n"));
			return SYSINIT_STATUS_ACTION_NOT_ALLOWED;
		}


		lret = PPPD_server_itc_send(&serverInfo_g.itc_info, &itc_msg );
		if (lret != PPPD_STATUS_OK){
			/* cleanup */
			PPPD_PRINT_ERROR("MESSAGE SENT OVER ITC FAILED");
			PPPD_SERVER_Free(client_msg);
		}


		/*take the semaphore and wait for 10 sec to unlock*/
		struct timespec tcurrent;
		struct timespec timeout;
		if (clock_gettime(CLOCK_REALTIME, &tcurrent) == -1) 
		{
			tcurrent.tv_sec = 0;
		}

		memset(&timeout,0,sizeof(struct timespec));

		timeout.tv_sec  = tcurrent.tv_sec  + TIMEOUTVAL ;

		if(sem_timedwait(&serverInfo_g.shutdown_sem, &timeout) == -1)
		{
			/* Handle the request event */
			switch(errno)
			{
				case ETIMEDOUT:
					PPPD_LOG_INFO(("Shutdown sem timeout happend\n"));
					break;

				default: /* Call error */
					PPPD_LOG_INFO(("shutdown sem_timedout failed \n"));
					break;
			}
			lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
		}
		else
		{
			PPPD_LOG_INFO(("First Semtake Successd\n"));

		/* Now close the Modem */
		lret = MODEM_DATA_Term();
		if(lret != MODEM_DATA_STATUS_OK)
		{
				PPPD_LOG_ERROR(("MODEM_DATA_Term failed"));
			}	
			/*sysutil thread delete */
			SYSTEMUTIL_THR_Term();		
			SYSTEMUTIL_CTX_ContextDestroy(serverInfo_g.thread_context);

			/*close itc */
			lret = PPPD_server_itc_destroy(&serverInfo_g.itc_info);
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_server_itc_destroy failed"));
			}
			else
			{
				PPPD_LOG_INFO(("PPPD_server_itc_destroy success"));
			}
			/*term ipc */
			lret = PPPD_SERVER_ipc_destroy(serverInfo_g.ipc_info.srv_ipc_handle);
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_server_ipc_destroy failed"));
			}
			else
			{

				PPPD_LOG_INFO(("PPPD_server_ipc_destroy success"));
			}
			/*term  memman */
			lret = PPPD_server_memman_term();
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_server_memman_term failed"));
			}
			else
			{

				PPPD_LOG_INFO(("PPPD_server_memman_term success"));
			}
			/*term diag */
			lret = PPPD_server_diaglog_term();
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_PRINT_ERROR(("PPPD_server_diaglog_term failed"));
			}
			else
			{

				PPPD_PRINT_INFO("PPPD_server_diaglog_term success");
		}

		ServerRunLevel_current = SYSINIT_API_RunLevelNotificationUndef;
		serverInfo_g.ePPPD_State = PPPD_State_Invalid;
		lret = SYSINIT_STATUS_OK;
		PPPD_PRINT_INFO("Updating to Shutdown state \n");
	}
		if(sem_destroy(&serverInfo_g.shutdown_sem) != 0)
		{
			PPPD_LOG_ERROR(("sem_destroy failed for shutdown_sem \n"));
		}
	}
	else
    {
		PPPD_PRINT_ERROR("Current runlevel is %d \n", ServerRunLevel_current);
		PPPD_PRINT_ERROR("We are neither in PVR nor Active state so that we can not change to Shutdown run level.");
        lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
    }
    return lret;
}

/*****************************************************************************************/
/**  @brief PPPD_RunLevelRequest 
 *
 *  This function changes the PPPD Server Process State/RunLevel.
 *
 *  @param [in] newState         specifies the state to be changed by PPPD Server Process
 *  @param [in] handle           PPPD Component handle as per SYSINIT to notify runlevel change
 *
 *  @return SYSINIT_STATUS_OK in case of success
 *  @return SYSINIT_STATUS_NOT_OK in case of failure
 *  @return SYSINIT_STATUS_IPC_PROBLEM in case if IPC error has occurred
 *  @return SYSINIT_STATUS_ACTION_NOT_ALLOWED in case the component has attempted to perform an 
 *                                            illegal action or asked for unknown runlevel change 
 *  @return SYSINIT_STATUS_NOT_IMPLEMENTED in case if API is not implemented 
 */
/******************************************************************************************/


SYSTEM_STATUS PPPD_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
                                  SYSINIT_ComponentHandle handle)
{
	SYSINIT_STATUS  lret = SYSINIT_STATUS_OK;

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
			{
				lret = PPPD_RunLevelReq_initialise();
				if(lret == PPPD_STATUS_OK)
				{
					PPPD_PRINT_INFO("PPPD Server successfully changed to \"Initialise\" \n");
				}
				else
				{
					PPPD_PRINT_ERROR("PPPD_RunLevelReq_initialise failed \n");
					PPPD_PRINT_ERROR("PPPD Server failed to change to \" Initialise\" \n");
				}
				break;
			}
		case SYSINIT_RunLevelRequestPrepare:
			{
				lret = PPPD_RunLevelReq_prepare();
				if(lret == SYSINIT_STATUS_OK)
				{
					PPPD_PRINT_INFO("PPPD Server successfully changed to \"Prepare\" \n");
				}
				else
				{

					PPPD_PRINT_ERROR("PPPD_RunLevelReq_prepare failed \n");
					PPPD_PRINT_ERROR("PPPD Server failed to change to \"Prepare\" \n");
				}
				break;
			}
		case SYSINIT_RunLevelRequestActive:
			{
				lret = PPPD_RunLevelReq_active();
				if(lret == SYSINIT_STATUS_OK)
				{
					PPPD_PRINT_INFO("PPPD Server successfully changed to \"Active\" \n");
				}
				else
				{
					PPPD_PRINT_ERROR("PPPD_RunLevelReq_Active failed \n");
					PPPD_PRINT_ERROR("PPPD Server failed to change to \"Active\" \n");
				}
				break;
			}

		case SYSINIT_RunLevelRequestShutdown:
			{
				lret = PPPD_RunLevelReq_shutdown();
				if(lret == SYSINIT_STATUS_OK)
				{
					PPPD_PRINT_INFO("PPPD Server successfully changed to \"Shutdown\" \n");
				}
				else
				{
					PPPD_PRINT_ERROR("PPPD_RunLevelReq_shutdown failed \n");
					PPPD_PRINT_ERROR("PPPD Server failed to change to \"Shutdown\" \n");
				}
			}
			break;

		case SYSINIT_RunLevelRequestPVR:
			{
				lret = PPPD_RunLevelReq_PVR();
				if(lret == SYSINIT_STATUS_OK)
				{
					PPPD_PRINT_INFO("PPPD Server successfully changed to \"PVR\" \n");
				}
				else
				{
					PPPD_PRINT_ERROR("PPPD_RunLevelReq_PVR failed \n");
					PPPD_PRINT_ERROR("PPPD Server failed to change to \"PVR\" \n");
				}
			}
			break;

		case SYSINIT_RunLevelRequestUndef:
		default:
			{
				/* Unknown Run Level request */
				PPPD_PRINT_ERROR("PPPD_RunLevelRequest: Recvd Invalid state change request \n");
				lret = SYSINIT_STATUS_ACTION_NOT_ALLOWED;
				break;
			}
	}
	if(SYSTEM_STATUS_IS_OK(lret))
	{
		SYSTEM_STATUS eStatus;
		eStatus = SYSINIT_API_NotifyRunLevelChanged(handle, newstate);
		if(SYSTEM_STATUS_IS_OK(eStatus))
		{
			PPPD_PRINT_INFO("SYSINIT_API_NotifyRunLevelChanged success \n");
		}
		else
		{	
			PPPD_PRINT_ERROR("SYSINIT_API_NotifyRunLevelChanged returned error = %d \n", eStatus);
			switch(eStatus) {
				case SYSINIT_STATUS_NOT_OK:
					PPPD_PRINT_ERROR("SYSINIT_STATUS_NOT_OK Error occured \n");
					break;
				case SYSINIT_STATUS_IPC_PROBLEM:
					PPPD_PRINT_ERROR("SYSINIT_STATUS_IPC_PROBLEM Error occured \n");
					break;
				case SYSINIT_STATUS_ACTION_NOT_ALLOWED:
					PPPD_PRINT_ERROR("SYSINIT_STATUS_ACTION_NOT_ALLOWED Error occured \n");
					break;
				case SYSINIT_STATUS_NOT_IMPLEMENTED:
					PPPD_PRINT_ERROR("SYSINIT_STATUS_NOT_IMPLEMENTED Error occured \n");
					break;
				default:
					PPPD_PRINT_ERROR("Unknown SYSINIT_STATUS Error occured \n");
					break;
			}
		}
	}
	else
	{
		PPPD_PRINT_ERROR(" eStatus Error - sending RunLevel failure Notification\n");
		SYSINIT_API_NotifyRunLevelChangeFailure( handle, 
				newstate,
				SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION);
	}
	PPPD_PRINT_INFO("FUNCTION EXIT with lret=%d\n",lret);
	return lret;
}

/*****************************************************************************************/
/**  @brief PPPD_SERVER_Alloc 
 *
 *  This function allocates size of memory chunk for PPPD Server process .
 *
 *  @param [in] size             specifies the size of memory chunk allocate. 
 *
 *  @return address of memory chunk in case of success
 *  @return NULL in case of failure
 */
/******************************************************************************************/
void* PPPD_SERVER_Alloc(uint32_t size)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("Allocating memory of size = %d \n", size));
	return PPPD_SERVER_ALLOC(size);
}

/*****************************************************************************************/
/**  @brief PPPD_SERVER_Free
 *
 *  This function frees memory chunk allocate by PPPD_SERVER_Alloc.
 *
 *  @param [in] ptr        pronter to allocate memory chunk.
 *
 *  @return PPPD_STATUS_OK in case of success
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_Free(void* ptr)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("Freeing memory at pointer = %p \n", ptr));
	if((PPPD_SERVER_FREE(ptr))!= MEMMAN_API_STATUS_OK)
	{
		PPPD_LOG_ERROR(("Memory Free Failed"));
		return PPPD_STATUS_FAILURE;
	}
	return PPPD_STATUS_OK;
}

/*****************************************************************************************/
/**  @brief PPPD_LOG_Info 
 *
 *  This function priints Info masseges for PPPD Server Process.
 *
 *  @param [in] msg              pointer to Info message string
 *
 *  @return PPPD_STATUS_OK always
 */
/******************************************************************************************/
int PPPD_SERVER_Print_Debug(char* msg)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO((msg));
	return PPPD_STATUS_OK;
}

/*****************************************************************************************/
/**  @brief PPPD_LOG_Error
 *
 *  This function priints Error masseges for PPPD Server Process.
 *
 *  @param [in] msg              pointer to Info message string
 *
 *  @return PPPD_STATUS_OK always
 */
/******************************************************************************************/
int PPPD_SERVER_Print_Error(char* msg)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_ERROR((msg));
	return 0;
}

/*****************************************************************************************/
/**  @brief PPPD_SERVER_thread_create 
 *
 *  This function PPPD Server Process thread required by PPPD_RunLevelReq_initialise() 
 *  internal API. 
 *
 *
 *  @return PPPD_STATUS_OK in case of success
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_thread_create()
{
    SYSTEM_STATUS       l_status;

	PPPD_LOG_FN_ENTRY(("pppd_thread_create"));
    
	l_status = SYSTEMUTIL_CTX_ContextCreate(
                &serverInfo_g.thread_context,
                &PPPD_SERVER_Alloc,
                &PPPD_SERVER_Free,
                &PPPD_SERVER_Print_Debug,
                &PPPD_SERVER_Print_Error);

    if ( l_status != SYSTEMUTIL_STATUS_OK )
    {
        PPPD_LOG_ERROR(("Failed to create RPC SYSTEMUTIL context"));
        PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
        return PPPD_STATUS_FAILURE;
    }

    l_status = SYSTEMUTIL_THR_Init();
    if ( l_status != SYSTEMUTIL_STATUS_OK )
    {
		/* cleanup */
		SYSTEMUTIL_CTX_ContextDestroy(serverInfo_g.thread_context);
        PPPD_LOG_ERROR(("Failed to initialize SYSTEMUTIL thread api"));
        PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
        return PPPD_STATUS_FAILURE;
    }
	
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile( 
                					&serverInfo_g.thread_id,
					                PPPD_CONFIG_FILE_NAME,
					                "PPPD_SERVER_THREAD"))
    {
		/* cleanup */
		SYSTEMUTIL_THR_Term();
		SYSTEMUTIL_CTX_ContextDestroy(serverInfo_g.thread_context);
        PPPD_LOG_ERROR(("Unable to configure thread"));
        PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
        return PPPD_STATUS_FAILURE;
    }

	PPPD_LOG_INFO(("Calling SYSTEMUTIL_THR_Create... server_thread \n"));

    if ( SYSTEMUTIL_STATUS_OK !=  SYSTEMUTIL_THR_Create( 
                					&serverInfo_g.thread_id,
					                PPPD_SERVER_THREAD_NAME,
					                &PPPD_SERVER_thread,
					                /*NULL*/&serverInfo_g,
					               	serverInfo_g.thread_context ))
    {
		/* cleanup */
		SYSTEMUTIL_THR_Term();
		SYSTEMUTIL_CTX_ContextDestroy(serverInfo_g.thread_context);
        PPPD_LOG_ERROR(("PPPD_Init : Unable to start server thread "));
        PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
        return PPPD_STATUS_FAILURE;
    }

    PPPD_LOG_FN_EXIT((PPPD_STATUS_OK));
    return PPPD_STATUS_OK;
}

