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
 * pppd server thread
 * This file API definations related to server functions
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author Harisha N V
 * @version
 * @date
 */

#include <stdbool.h>
#include <pppd_api.h>
#include <pppd_common.h>
#include <pppd_messages.h>
#include <ssm_api_componentrecord.h>
#include <ssm_common.h>
#include <ssm_api_searchcriteria.h>
#include <ssm_api_search.h>
#include <ssm_api.h>
#include <memman_api.h>
#include <diag_log.h>
#include <string.h>
#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <xnet.h>
#include <serial.h>
/*network related */
/*serial related */
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <serial.h>
#include  <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <layer.h>
#include <defs.h>
#include <mbuf.h>
#include <timer.h>
#include <fsm.h>
#include <ip.h>
#include <ipcp.h>
#include <descriptor.h>
#include <lcp.h>
#include <ccp.h>
#include <link.h>
#include <ncp.h>
#include <bundle.h>
#include <async.h>
#include <physical.h>
#include <auth.h>
#include <proto.h>
#include <chap.h>
#include <sig.h>
#include <datalink.h>
//modem related files
#include <modem_api.h>
#include <modem_data.h>
#include <semaphore.h>
#include <systemutil_thread.h>
#include <errno.h>
#include <modem_api.h>
#define PPP_DEFAULT_IP_ADDR		"0.0.0.0"
/*default ppplink timeout in sec; valid for ~64 years*/
#define DEF_PPPLINK_TIMEOUT 1999999999
/*defualt select timeout in sec*/
#define DEF_SELECT_TIMEOUT		2
#define TIMEOUT_IN_MS	(DEF_SELECT_TIMEOUT*1000)
/* Space ascii for */
#define PPPD_CHAR_SPACE			' '
#define PPPD_CHAR_NULL			'\0'

/* Modem line status strings */
#define PPPD_LINE_NO_LINE		"NO LINE"
#define PPPD_LINE_NO_CARRIER	"NO CARRIER"
#define PPPD_LINE_LINE_IN_USE	"LINE IN USE"

/* Debug */
#define PPPD_DEBUG_SECTION_NAME "DEBUG_PPPD"
#define PPPD_DEBUG_KEY_NAME     "IsDebugEnabled"

PPPD_SERVER_Info* server_info; /* global server parameters */

/* Used for debugging */
int debug_fd = -1;
FILE* dump_fd = NULL;

static bool SHUTDOWN;
static bool shutdown_flag;
PPPD_callBackEntry_t g_PPPD_Server_CallBackEntry = {0U,NULL,NULL};

typedef struct PPPD_Server_IPCEntryTag{
	IPC_MessageId	msg_id;            /*!< @brief Message Identification*/
	IPC_ConnectionHandle ConnHandle;   /*!< @brief IPC Connection handle*/
}PPPD_Server_IPCEntry_t;

static PPPD_Server_IPCEntry_t g_PPPD_Server_IPCEntry;

bool g_debug_pppd_enabled = false; /* PPPD debug feature */


/*@brief Local Functions */
static SYSTEM_STATUS PPPD_SrvHandleFds(struct pollfd *fds);
static SYSTEM_STATUS PPPD_SrvHandleCltMsg(PPPD_ITCMsg* itc_msg );
static SYSTEM_STATUS PPPD_CloseConnection(PPPD_SERVER_DeviceInterface*);
static SYSTEM_STATUS PPPD_SERVER_HandleLinkDownMsg(PPPD_ITCMsg* itc_msg);
static SYSTEM_STATUS PPPD_SERVER_HandleCloseMsg(PPPD_ITCMsg* itc_msg);
static SYSTEM_STATUS PPPD_SERVER_HandleOpenMsg (PPPD_ITCMsg* itc_msg);
static SYSTEM_STATUS PPPD_SERVER_HandleOptionsMsg(PPPD_ITCMsg* itc_msg);
static SYSTEM_STATUS PPPD_SERVER_HandleIpcCloseMsg(PPPD_ITCMsg* itc_msg);
static SYSTEM_STATUS PPPD_SERVER_HandleIpcCreateMsg(PPPD_ITCMsg* itc_msg);
static void PPPD_SERVER_getOptions_bundle(PPPD_SERVER_DeviceInterface* device_info,
		PPPD_SERVER_OptionsMsg* ServerOptionsMsg);
static SYSTEM_STATUS PPPD_SERVER_HandleShutdownMsg(PPPD_ITCMsg* itc_msg);
static void PPPD_SrvCheckLine(PPPD_SERVER_DeviceInterface *sessionlist,SYSTEM_STATUS ReadError);
static SYSTEM_STATUS PPPD_SERVER_HandleRegisterClientMsg(PPPD_ITCMsg* itc_msg);
static SYSTEM_STATUS PPPD_SERVER_HandleUnRegisterClientMsg(PPPD_ITCMsg* itc_msg);
static void PPPD_XNETSettingHandler(PPPD_ClientHandle handle,PPPD_NetworkConfiguration *xnet_configuration,uint32_t num_configuration);


/******************************************************************************************/
/**  @brief PPPD_server_readconfigfile function
  *
  *  This function reads the pppd configuration file details
  *
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE if failure
  *//******************************************************************************************/
static SYSTEM_STATUS PPPD_server_readconfigfile(void)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    SYSTEM_STATUS eStatus = PPPD_STATUS_FAILURE;
    SYSTEMCONFIG_HANDLE lconfigHandle;

    /* Read the config file */
    eStatus = SYSTEMCONFIG_OpenFile(PPPD_CONFIG_FILE_NAME, &lconfigHandle);
    if(eStatus != SYSTEMCONFIG_STATUS_OK)
    {
        PPPD_LOG_ERROR(("Failed to open config file = %s \n", PPPD_CONFIG_FILE_NAME));
        return eStatus;
    }

    /* Get the value */
    eStatus = SYSTEMCONFIG_GetBooleanValue(lconfigHandle,
            PPPD_DEBUG_SECTION_NAME,
            PPPD_DEBUG_KEY_NAME,
            &g_debug_pppd_enabled);
    if(eStatus == SYSTEMCONFIG_STATUS_OK)
    {
        PPPD_LOG_INFO(("PPPD DEBUG is%senabled\n", (g_debug_pppd_enabled ? " " : " NOT ")));
    }
    if(eStatus != SYSTEMCONFIG_STATUS_OK)
    {
        eStatus = PPPD_STATUS_FAILURE;
    }
    else
    {
        eStatus = PPPD_STATUS_OK;
    }
    /* Close the file PPPD_CONFIG_FILE_NAME */
    if(SYSTEMCONFIG_CloseFile(lconfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        PPPD_LOG_ERROR(("Failed to close PPPD config file %s \n", PPPD_CONFIG_FILE_NAME));
    }
    else
    {
        PPPD_LOG_INFO((" Success to close = %s \n", PPPD_CONFIG_FILE_NAME));
    }
    PPPD_LOG_FN_EXIT(eStatus);
    return eStatus;
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_thread function
 *
 *  This function creates the main thread running on the server side
 *
 *  @param[in]  arg			argumets to the main thread
 */
/******************************************************************************************/
void* PPPD_SERVER_thread(void* arg)
{
	SYSTEM_STATUS lret;
	int32_t pret;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(arg == NULL)
	{
		PPPD_LOG_ERROR(("NULL arg passed to server thread"));
		return NULL;
	}
	server_info = (PPPD_SERVER_Info*)arg;

    if( (lret = PPPD_server_readconfigfile()) != PPPD_STATUS_OK )
    {
        PPPD_LOG_ERROR(("Failed to find if debug is enabled"));
    }
    else if(g_debug_pppd_enabled) /* if debug is enabled create debug files */
    {
        dump_fd = fopen(DEBUG_FILE, "w+" );
        fclose(dump_fd);

        errno = 0;
        debug_fd = open(DEBUG_FILE, O_RDWR );
        if(debug_fd < 0)
            PPPD_LOG_ERROR(("debug file %s coudn't be opened errno = %d\n",DEBUG_FILE, errno));

        dump_fd = fopen(PKT_DUMP_FILE, "w+" );
        if(dump_fd == NULL)
            PPPD_LOG_ERROR(("debug file %s coudn't be opened \n",PKT_DUMP_FILE));

    }
	PPPD_LOG_INFO(("PPPD_SERVER_thread \n"));

	while( !SHUTDOWN )
	{

		PPPD_LOG_INFO(("PPPD_SERVER_thread into While \n"));
		/*defined in Free Bsd */
		sig_Handle();
		pret = poll(server_info->poll_info.fds, server_info->poll_info.max_fds,TIMEOUT_IN_MS);
		if(pret > 0)
		{
			/* There are some events */
			uint16_t events = (server_info->poll_info.fds[ITC_FD].revents |
					server_info->poll_info.fds[TUN_FD].revents |
					server_info->poll_info.fds[READ_FD].revents );

			if(events & (POLLIN | POLLPRI))
			{
				/* Data Available */
				PPPD_LOG_INFO(("New event received\n"));

				PPPD_SrvHandleFds(&server_info->poll_info.fds[0]);
			}
			if(events & POLLNVAL)
			{
				/* Invalid Request..Some FD is wrong ??*/
				PPPD_LOG_INFO(("PPPD_SERVER_thread received POLLNVAL\n"));
			}
		}
		else if(0 == pret)
		{
			/*No Events - Means Timedout */
			/* Do a Data read to check if there are any errors*/

			PPPD_LOG_INFO(("TimeOut Happend for poll(). So checking Read\n"));
			PPPD_SERVER_ProcessList* processlist = server_info->processListHead;
			for(;processlist;processlist = processlist->next)
			{
				PPPD_SERVER_DeviceInterface* sessionlist = processlist->sessionListHead;
				PPPD_LOG_INFO(("plist %p slisthead %p\n",processlist, sessionlist));
				for(;sessionlist;sessionlist = sessionlist->next)
				{
					PPPD_LOG_INFO(("Device Statate is %x\n",sessionlist->deviceState));
					if((sessionlist->deviceState == OPEN_FAILED)||(sessionlist->deviceState == OPEN_ABORTED) ||((sessionlist->deviceState == CLOSED)))
					{
						PPPD_LOG_INFO(("session not opend %p \n",sessionlist));
						continue;
					}
					/* handleModemData will try to read from MM
					 * In case of any errors, it will return error
					 * otherwise, if there is data, it will process*/
					lret = handleModemData(sessionlist);
					PPPD_SrvCheckLine(sessionlist,lret);
				}
			}
		}
		else
		{
			/* Error in Calling.. we are not able poll */
			PPPD_LOG_INFO(("POLL %s\n",strerror(errno)));
		}
	}

	PPPD_LOG_INFO(("PPPD_SERVER_thread out of while(1) loop \n"));

    if(g_debug_pppd_enabled)
    {
        if(debug_fd !=-1 )
            close(debug_fd);
        if(dump_fd != NULL )
            fclose(dump_fd);
    }
	if(sem_post(&server_info->shutdown_sem) != 0)
	{
                PPPD_LOG_ERROR(("sem_post failed for shutdown_sem \n"));
	}
	else
	        PPPD_LOG_ERROR(("First sem_post success \n"));
	PPPD_PRINT_INFO("PPPD_SERVER_thread...EXITED \n");
	return NULL;
}

/******************************************************************************************/
/**  @brief PPPD_SrvCheckLine function
 *
 *  The function checks the line status for no line, no carrier, line in use and inacivity.
 *
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_LINE_ERROR in case if no line or no carrier is detected
 *  @return PPPD_STATUS_PHONE_HUNG_UP in case if line is in use
 *  @return PPPD_STATUS_TIMEOUT in case if no activity is detected in line
 */
/******************************************************************************************/
static void PPPD_SrvCheckLine(PPPD_SERVER_DeviceInterface *sessionlist,SYSTEM_STATUS ReadError)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	switch(ReadError)
	{

		case PPPD_STATUS_OK:
			PPPD_LOG_INFO(("Read STATUS is fine, so returning without doing any thingn\n"));
			break;
		case PPPD_STATUS_TIMEOUT:
			PPPD_LOG_INFO(("TimeOut Happened\n"));
			PPPD_SERVER_ProcessList* processlist = server_info->processListHead;

			for (; processlist; processlist = processlist->next)
			{
				PPPD_SERVER_DeviceInterface* sessionlist = processlist->sessionListHead;
				PPPD_LOG_INFO(("plist %p slisthead %p\n", processlist, sessionlist));
				for (; sessionlist; sessionlist = sessionlist->next)
				{
					if (sessionlist->deviceState == OPENED)
					{
						sessionlist->timeout_left -= DEF_SELECT_TIMEOUT;
						if (sessionlist->timeout_left <= 0)
						{
							PPPD_LOG_ERROR((" OPENED State - Timeout \n"));
							sessionlist->errorEvent = ReadError;
							bundle_Close(sessionlist->bundle_info);
						}
					}
				}
			}
				break;
		case PPPD_STATUS_LINE_ERROR:
		case PPPD_STATUS_PHONE_HUNG_UP:
		case PPPD_STATUS_NO_ANSWER:
			{
				SYSTEM_STATUS lret;
				//don't close the tunnel .. tunnel will be closed with pppd_close call
				server_info->poll_info.fds[TUN_FD].fd = 0;
				if(server_info->poll_info.max_fds > 1)
				{
				server_info->poll_info.max_fds--;
				}
				server_info->poll_info.fds[READ_FD].fd = 0;
				if(server_info->poll_info.max_fds > 1)
				{
				server_info->poll_info.max_fds--;
				}
				lret =  close_modem();
				if(!SYSTEM_STATUS_IS_OK(lret))
				{
					PPPD_LOG_ERROR(("MODEM_close failed ret %d\n",lret));
				}
				else
				{
					PPPD_LOG_INFO((" close_modem success"));
					sessionlist->bundle_info->modem_fd = 0;
				}

				/* change device state to open failed */
				sessionlist->deviceState = OPEN_FAILED;

				PPPD_SERVER_Msg srv_response;
				/*send error callback to client */
				srv_response.ServerAsyncErrorMsg.type = PPPD_ASYNC_ERROR;
				strcpy(srv_response.ServerAsyncErrorMsg.interfaceName, sessionlist->interface_name);
				srv_response.ServerAsyncErrorMsg.error_code = ReadError;
				lret =  PPPD_SERVER_ipc_send(sessionlist->ptProcessList->ipcConnHandle,
					0,
					&srv_response);
				if(lret != PPPD_STATUS_OK)
				{
					PPPD_LOG_ERROR(("IPC send Failed ret %d \n",lret));
				}
			}
			break;
		default:
			{
				/*tear down the connection */
				PPPD_LOG_INFO(("handle the error scenario for PPP connection\n"));
				PPPD_LOG_INFO(("Error Returned=%d\n",ReadError));
				if(sessionlist->deviceState == OPENED ||
						sessionlist->deviceState == OPEN_PROGRESS)
				{
					PPPD_LOG_INFO(("Calling Bundle close as Error has happened\n"));
					sessionlist->errorEvent = ReadError;
					bundle_Close(sessionlist->bundle_info);

				}
			}
	}

	return ;
}

/******************************************************************************************/
/**  @brief PPPD_SrvHandleFds function
 *
 *  This function decides what action to be taken when data comes on fds
 *
 *  @param[in]  aWorkReadfds			fd_set on which data is available
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SrvHandleFds(struct pollfd *fds)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	SYSTEM_STATUS lret = PPPD_STATUS_OK;
	PPPD_SERVER_ProcessList* processlist = server_info->processListHead;
	if(fds != NULL)
	{
		/* We come here only when there is "POLLIN "
		 * So we dont need to check other things */
		for(;processlist;processlist = processlist->next)
		{
			PPPD_SERVER_DeviceInterface* sessionlist = processlist->sessionListHead;
			PPPD_LOG_INFO(("plist %p slisthead %p\n",processlist, sessionlist));
			for(;sessionlist;sessionlist = sessionlist->next)
			{
				if((sessionlist->deviceState == OPEN_FAILED)||(sessionlist->deviceState == OPEN_ABORTED) ||((sessionlist->deviceState == CLOSED)))
				{
					PPPD_LOG_INFO(("session not opend %p \n",sessionlist));
					continue;
				}
				if(fds[READ_FD].revents & POLLIN  )
				{
					sessionlist->timeout_left = sessionlist->timeout_orig;
					/* We have an read event from Modem */
					lret = handleModemData(sessionlist);
					if(lret != PPPD_STATUS_OK)
					{
						/* Did we get any Error Check what erro */
						PPPD_SrvCheckLine(sessionlist,lret);
					}
				}
				if(fds[TUN_FD].revents & POLLIN  )
				{
					sessionlist->timeout_left = sessionlist->timeout_orig;
					/* We have an event from Tunnel */
					handleTunnelData(sessionlist);
				}
			}
		}
		/* NOTE: the processlist and sessionlist has been added
		 * to support legacy code. Otherwise which  we need to change
		 * lots of other codes */
		if(fds[ITC_FD].revents & POLLIN )
		{
			/* We have an Message event  */
			uint32_t msg_size = sizeof(PPPD_ITCMsg);
			PPPD_ITCMsg itc_msg;
			PPPD_LOG_INFO(("%s data avail in itc\n",__FUNCTION__));
			PPPD_LOG_INFO(("%s: Server Requesting to read.... \n",__FUNCTION__));
			lret = PPPD_server_itc_receive(&server_info->itc_info, &itc_msg, msg_size,
					SYSTEMITC_API_PEND_FOREVER);
			if(lret == PPPD_STATUS_OK)
			{
				PPPD_LOG_INFO(("Server: Recvd Data, to Analyze... \n"));
				PPPD_SrvHandleCltMsg(&itc_msg);
				PPPD_LOG_INFO(("Server: completed processing of ITC message \n"));
				if(itc_msg.recv_msg != NULL)
				{
					PPPD_LOG_INFO(("Freeing message pointer = %p \n",itc_msg.recv_msg));
					if((PPPD_SERVER_FREE(itc_msg.recv_msg)) == MEMMAN_API_STATUS_OK)
					{
						PPPD_LOG_INFO(("itc message Memory Free success"));
					}
					else
					{
						PPPD_LOG_ERROR(("itc message Memory Free Failed"));
					}
				}
				else
				{
					PPPD_LOG_ERROR(("Recvd NULL message on ITC \n"));
				}
			}
			else
			{
				PPPD_LOG_ERROR(("%s PPPD_server_itc_receive FAILS\n",__FUNCTION__));
				lret = PPPD_STATUS_FAILURE;
			}
		}
	}
	else
	{
		PPPD_LOG_ERROR(("%s NULL fds passed\n",__FUNCTION__));
		lret = PPPD_STATUS_FAILURE;
	}
	return lret;
}

/******************************************************************************************/
/**  @brief PPPD_SrvHandleCltMsg function
 *
 *  This function handles the client message from the client
 *
 *  @param[in]  itc_msg			pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SrvHandleCltMsg(PPPD_ITCMsg* itc_msg)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	SYSTEM_STATUS lret = PPPD_STATUS_FAILURE;

	if(itc_msg->recv_msg == NULL)
	{
		PPPD_LOG_ERROR(("recv mssg is NULL \n"));
		return IPC_CLIENT_STATUS_ERROR;
	}
	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
	PPPD_LOG_INFO(("Message Type = %d, Message id = %d, message len = %d connection_handle %x\n",
				client_msg->ClientOptionsMsg.type, itc_msg->msg_id, itc_msg->msg_len,itc_msg->ConnHandle));
	switch(client_msg->ClientOptionsMsg.type)
	{
		case PPPD_OPEN:
			{
				PPPD_LOG_INFO(("%s: PPPD_OPEN message \n",__FUNCTION__));
				lret = PPPD_SERVER_HandleOpenMsg(itc_msg);
				return lret;
			}
		case PPPD_CLOSE:
			{
				PPPD_LOG_INFO(("%s: PPPD_CLOSE message \n",__FUNCTION__));
				lret = PPPD_SERVER_HandleCloseMsg(itc_msg);
				return lret;
			}
		case PPPD_LINKDOWN:
			{
				PPPD_LOG_INFO(("%s: PPPD_LINKDOWN message \n",__FUNCTION__));
				lret = PPPD_SERVER_HandleLinkDownMsg(itc_msg);
				return lret;
			}
		case PPPD_IPC_EVENT:
			{
				PPPD_LOG_INFO(("%s: PPPD_IPC_EVENT message \n",__FUNCTION__));
				PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
				if (client_msg->ClientIpcEventMsg.eventType ==
						IPC_SERVER_ControlEventConnectionDestroyed)
				{
					lret = PPPD_SERVER_HandleIpcCloseMsg(itc_msg);

				}
				else if (client_msg->ClientIpcEventMsg.eventType ==
						IPC_SERVER_ControlEventConnectionCreated)
				{
					lret = PPPD_SERVER_HandleIpcCreateMsg(itc_msg);
				}
				return lret;
			}
		case PPPD_OPTIONS:
			{
				PPPD_LOG_INFO(("%s: PPPD_OPTIONS message \n",__FUNCTION__));

				lret = PPPD_SERVER_HandleOptionsMsg(itc_msg);
				return lret;
			}

        case PPPD_REGISTER_CLIENT:
            {
                PPPD_ClientHandle handle;
                void* ptr;
    			PPPD_LOG_INFO(("%s: PPPD_REGISTER_CLIENT message \n",__FUNCTION__));
                lret = PPPD_RegisterClient(PPPD_XNETSettingHandler,&handle,ptr);
                lret |= PPPD_SERVER_HandleRegisterClientMsg(itc_msg);
    			return lret;
            }

        case PPPD_UNREGISTER_CLIENT:
            {
                PPPD_ClientHandle handle;
    			PPPD_LOG_INFO(("%s: PPPD_UNREGISTER_CLIENT message \n",__FUNCTION__));
                lret = PPPD_UnRegisterClient(handle);
                lret |= PPPD_SERVER_HandleUnRegisterClientMsg(itc_msg);
    			return lret;
            }

		case PPPD_SHUTDOWN:
			PPPD_LOG_INFO(("%s: PPPD_SHUTDOWN message \n",__FUNCTION__));
			lret = PPPD_SERVER_HandleShutdownMsg(itc_msg);
			shutdown_flag = 1;
			break;
		case PPPD_OPEN_ABORTED:
			PPPD_LOG_INFO(("%s: PPPD_OPEN_ABORTED message \n",__FUNCTION__));
			return PPPD_STATUS_OK;
			break;
		default:
			PPPD_LOG_INFO(("default Event = %d recvd \n",client_msg->ClientOptionsMsg.type));
			return PPPD_STATUS_FAILURE;
	}
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_CloseConnection function
 *
 *  This function closes the tunnel and modem
 *
 *  @param[in]  device_info		pointer to PPPD_SERVER_DeviceInterface structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_CloseConnection(PPPD_SERVER_DeviceInterface* device_info)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("Calling PPPD_CloseConnection"));
	SYSTEM_STATUS lret;
	lret = close_tunnel(device_info->bundle_info->tun_fd);
	if(!SYSTEM_STATUS_IS_OK(lret))
	{
		PPPD_LOG_ERROR(("tunnel close failed ret %d\n",lret));
	}
	else
	{
		PPPD_LOG_INFO((" tunnel close success"));
		/* Set Tunnel FD to Invalid */
		server_info->poll_info.fds[TUN_FD].fd = -1;
		if((server_info->poll_info.max_fds) > 1)
		{
		server_info->poll_info.max_fds--;
		}
		device_info->bundle_info->tun_fd = -1;
	}
	lret =  close_modem();
	if(!SYSTEM_STATUS_IS_OK(lret))
	{
		PPPD_LOG_ERROR(("MODEM_close failed ret %d\n",lret));
	}
	else
	{
		PPPD_LOG_INFO((" MODEM_close success device_info->bundle_info->modem_fd %d\n ",device_info->bundle_info->modem_fd));
		server_info->poll_info.fds[READ_FD].fd = 0;
		if((server_info->poll_info.max_fds) > 1)
		{
		server_info->poll_info.max_fds--;
		}
		/*WP285 - Only MODEM component could close the device*/
		/*MODEM_DeviceClose(device_info->bundle_info->modem_fd,0);*/
		/*close(device_info->bundle_info->modem_fd);*/
		device_info->bundle_info->modem_fd = 0;

	}
	bundle_Destroy(device_info->bundle_info);
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief validate_input function
 *
 *  This function displays the input parameters in PPPD_Open message
 *
 *  @param[in]  client_msg		pointer to PPPD_CLIENT_Msg structure
 */
/******************************************************************************************/

void validate_input(PPPD_CLIENT_Msg* client_msg)
{
    if(g_debug_pppd_enabled)
    {
        PPPD_LOG_FN_ENTRY((__FUNCTION__));
        int i =0;
        PPPD_LOG_INFO(("TTY Name :%s\n",client_msg->ClientOpenMsg.TTYName));
        PPPD_LOG_INFO(("StopBits :%d\n",client_msg->ClientOpenMsg.ptTTYConf.StopBits));
        PPPD_LOG_INFO(("PPPD_Parity :%d\n",client_msg->ClientOpenMsg.ptTTYConf.Parity));
        PPPD_LOG_INFO(("PPPD_DataBits :%d\n",client_msg->ClientOpenMsg.ptTTYConf.DataBits));
        PPPD_LOG_INFO(("PPPD_FlowControl :%d\n",client_msg->ClientOpenMsg.ptTTYConf.FlowControl));
        PPPD_LOG_INFO(("PPPD_FlowControl XOff :%c\n",client_msg->ClientOpenMsg.ptTTYConf.XOff));
        PPPD_LOG_INFO(("PPPD_FlowControl XOn :%c\n",client_msg->ClientOpenMsg.ptTTYConf.XOn));
        PPPD_LOG_INFO(("PPPD_TTYPeriph :%d\n",client_msg->ClientOpenMsg.ptTTYConf.ModemLine));
        PPPD_LOG_INFO(("NbPhoneNumbers  :%d\n",client_msg->ClientOpenMsg.NumList.NbPhoneNumbers));
        for( i =0; i< client_msg->ClientOpenMsg.NumList.NbPhoneNumbers; i++ )
            PPPD_LOG_INFO(("PhoneNumber :%s\n",client_msg->ClientOpenMsg.NumList.PhoneNumber[i]));
        PPPD_LOG_INFO(("UserName Name :%s\n",client_msg->ClientOpenMsg.AuthInfo.UserName));
        PPPD_LOG_INFO(("ChapSecrets Name :%s\n",client_msg->ClientOpenMsg.AuthInfo.ChapSecrets));
        PPPD_LOG_INFO(("PapSecrets Name :%s\n",client_msg->ClientOpenMsg.AuthInfo.PapSecrets));
        PPPD_LOG_INFO(("IsFilePath Name :%d\n",client_msg->ClientOpenMsg.AuthInfo.IsFilePath));
        PPPD_LOG_INFO(("Asyncmap Name :%d\n",client_msg->ClientOpenMsg.ptPPPConf.Asyncmap));
        PPPD_LOG_INFO(("Compressions Name :%d\n",client_msg->ClientOpenMsg.ptPPPConf.Compressions));
        PPPD_LOG_INFO(("Debug Name :%d\n",client_msg->ClientOpenMsg.ptPPPConf.Debug));
        PPPD_LOG_INFO(("Bytes_nr Name :%d\n",client_msg->ClientOpenMsg.ptPPPConf.Bytes_nr));
        PPPD_LOG_INFO(("Bytes_nt Name :%d\n",client_msg->ClientOpenMsg.ptPPPConf.Bytes_nt));
        PPPD_LOG_INFO(("MRU Name :%d\n",client_msg->ClientOpenMsg.ptIPConf.MRU));
        PPPD_LOG_INFO(("MTU Name :%d\n",client_msg->ClientOpenMsg.ptIPConf.MTU));
        PPPD_LOG_INFO(("IPCPOptions Name :%d\n",client_msg->ClientOpenMsg.ptIPConf.IPCPOptions));
        PPPD_LOG_INFO(("ApplicationId :%d\n",client_msg->ClientOpenMsg.ptAppConf.ApplicationId));
        PPPD_LOG_INFO(("ProviderId :%d\n",client_msg->ClientOpenMsg.ptAppConf.ProviderId));
        PPPD_LOG_INFO(("InstanceId :%d\n",client_msg->ClientOpenMsg.ptAppConf.InstanceId));
        PPPD_LOG_INFO(("TerminalId :%d\n",client_msg->ClientOpenMsg.ptAppConf.TerminalId));
        PPPD_LOG_INFO(("Min BaudRate  :%d\n",client_msg->ClientOpenMsg.minBaudRate));
        PPPD_LOG_INFO(("Max BaudRate :%d\n",client_msg->ClientOpenMsg.maxBaudRate));
        PPPD_LOG_INFO(("Time out :%d\n",client_msg->ClientOpenMsg.timeout));
    }
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleOpenMsg function
 *
 *  This function handles PPPD_Open message from client side
 *
 *  @param[in] itc_msg		 pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleOpenMsg (PPPD_ITCMsg* itc_msg)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(itc_msg == NULL)
	{
		PPPD_LOG_ERROR(("itc msg passed null"));
		return PPPD_STATUS_FAILURE;
	}

	SYSTEM_STATUS running = PPPD_STATUS_OK;
	/* To check if there is already any process running */
	PPPD_SERVER_ProcessList* processlist = server_info->processListHead;
	for (; processlist; processlist = processlist->next)
	{
		PPPD_SERVER_DeviceInterface* sessionlist = processlist->sessionListHead;
		for (; sessionlist; sessionlist = sessionlist->next)
		{
			if ((sessionlist->deviceState == OPENED) ||
					(sessionlist->deviceState == OPEN_PROGRESS))
			{
				PPPD_LOG_ERROR((" OPENED Trying to open Second time\n"));
				running = PPPD_STATUS_TTY_LOCKED;
				break;
			}
		}
	}

	PPPD_SERVER_Msg srv_response;
	srv_response.ServerOpenMsg.type = PPPD_OPEN;
	srv_response.ServerOpenMsg.ret_status = PPPD_STATUS_FAILURE;

	/*open tunnel and modem setup the link */
	SYSTEM_STATUS lret;

	if(running !=  PPPD_STATUS_OK)
	{
		srv_response.ServerOpenMsg.ret_status = running;
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);
		if(lret != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("IPC send Failed ret %d \n",lret));
		}
		return PPPD_STATUS_FAILURE;
	}

	int tunnelFd = 0;
	PPPD_IfName  ifname;
       int flags=0,retvalue;
	lret = open_tunnel(&tunnelFd, &ifname);
       flags = fcntl(tunnelFd, F_GETFL, 0);
       PPPD_LOG_INFO(("Tunnel flags = %d\n",flags));
       retvalue=fcntl(tunnelFd, F_SETFL, flags | O_NONBLOCK) ;
       flags = fcntl(tunnelFd, F_GETFL, 0);
       PPPD_LOG_INFO(("retvalue = %d, flag = %d\n",retvalue,flags));

	if(lret != PPPD_STATUS_OK)
	{
		srv_response.ServerOpenMsg.ret_status = lret;
		/*Send failure msg to client */
		PPPD_LOG_ERROR(("msg_id ::itc_handle %d\n",itc_msg->msg_id));
		/*send api error back to client */
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);
		if(lret != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("IPC send Failed ret %d \n",lret));
		}
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("\n TUnnel ID is <%d>-If Name:<%s>",tunnelFd,ifname));

	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
	validate_input(client_msg);
	PPPD_LOG_INFO(("  Calling  bundle creation \n"));

	struct bundle* t_bundle = NULL;
	t_bundle = bundle_Create(
			server_info, &client_msg->ClientOpenMsg.AuthInfo,
			&client_msg->ClientOpenMsg.ptPPPConf,
			&client_msg->ClientOpenMsg.ptIPConf,
			&client_msg->ClientOpenMsg.ptAppConf);
	if(t_bundle == NULL)
	{
		/*Send failure msg to client */
		PPPD_LOG_ERROR(("msg_id ::itc_handle %d\n",itc_msg->msg_id));
		lret = close_tunnel(tunnelFd);
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("close tunnel fd %d  Failed ret %d \n",tunnelFd, lret));
		}
		PPPD_LOG_INFO(("close tunnel success \n"));

		/*send api error back to client */
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);
		if(lret != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("IPC send Failed ret %d \n",lret));
		}
		return PPPD_STATUS_FAILURE;

	}

	PPPD_SERVER_DeviceInterface device_info;
	memset(&device_info,0, sizeof(PPPD_SERVER_DeviceInterface));
	strcpy(device_info.interface_name,ifname);
	/* Send OK message to Client so that it can continue */
	device_info.bundle_info = t_bundle;
	device_info.bundle_info->tun_fd = tunnelFd;
	device_info.ptProgressCb =  client_msg->ClientOpenMsg.ptProgressCb;
	device_info.optionsFlag = false;
	device_info.errorEvent = PPPD_STATUS_FAILURE;
	device_info.deviceState  = OPEN_FAILED;

	/* Timeout Calculation */
	if (client_msg->ClientOpenMsg.timeout == 0)
	{
		device_info.timeout_left = DEF_PPPLINK_TIMEOUT;
	}
	else
	{
		if ((client_msg->ClientOpenMsg.timeout ) > DEF_SELECT_TIMEOUT)
		{
			device_info.timeout_left = client_msg->ClientOpenMsg.timeout ;
		}
		else
		{
			device_info.timeout_left = DEF_SELECT_TIMEOUT;
		}
	}
	device_info.timeout_orig = device_info.timeout_left;
	PPPD_LOG_INFO(("itc_msg->ConnHandle %x\n",itc_msg->ConnHandle));
	lret = PPPD_SERVER_AddListNode(&device_info, itc_msg->ConnHandle);
	if(SYSTEM_STATUS_IS_OK(lret))
	{
		PPPD_LOG_INFO(("Node Added to list"));
		srv_response.ServerOpenMsg.ret_status = PPPD_STATUS_OK;
		strcpy(srv_response.ServerOpenMsg.interfaceName, ifname);
	}
	else
	{
		PPPD_LOG_ERROR(("could not add the node in the list cleaning.."));
		lret = close_tunnel(tunnelFd);
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("close tunnel fd %d  Failed ret %d \n",tunnelFd, lret));
		}
		bundle_Destroy(t_bundle );
		srv_response.ServerOpenMsg.ret_status = PPPD_STATUS_NO_MEMORY;
		/*sending result of open call */
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId)itc_msg->msg_id,
				&srv_response);
		if(lret != PPPD_STATUS_OK)
		{
			/*ipc send failed delete the node*/
			PPPD_LOG_ERROR(("IPC send failed .."));
		}
		return PPPD_STATUS_FAILURE;
	}


		PPPD_LOG_INFO(("Send result of Open call to client itc_msg->ConnHandle %x\n",itc_msg->ConnHandle));
	/*sending result of open call */
	lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId)itc_msg->msg_id,
			&srv_response);


	if(lret != PPPD_STATUS_OK)
	{
		/*ipc send failed delete the node*/
		PPPD_LOG_ERROR(("IPC send failed .."));
	}

	PPPD_SERVER_DeviceInterface* device_node;
	lret  = PPPD_SERVER_GetNode_ifname(ifname, &device_node);
	if(SYSTEM_STATUS_IS_OK(lret))
	{
		PPPD_LOG_INFO(("found the node \n"));
	}
	else
	{
		PPPD_LOG_INFO(("Error Finding the NODE\n"));
		/*send the error msg to client */
		REPORT_ASYNC_ERROR(itc_msg->ConnHandle, ifname, lret);
		return lret;
	}
	uint32_t modemFd;
	SYSTEM_STATUS mod_open_st= PPPD_STATUS_OK;
	strcpy(client_msg->ClientOpenMsg.interfaceName,ifname);
	mod_open_st = open_modem(itc_msg , &modemFd);
	if(mod_open_st == PPPD_STATUS_OPEN_ABORTED)
		{
		PPPD_LOG_ERROR(("open modem was aborted in the middle itc_msg->ConnHandle %x\n",itc_msg->ConnHandle));
		device_node->deviceState  = OPEN_ABORTED;
		/*sending callback for dialing */
			PPPD_LOG_INFO(("********SENDING OPEN ABORTED ********\n"));
			srv_response.ServerAsyncStateMsg.currentState = PPPD_STATE_DIADLING;
			srv_response.ServerAsyncStateMsg.ptprogressCb = client_msg->ClientOpenMsg.ptProgressCb;
			/*How to find interface name */
			srv_response.ServerAsyncStateMsg.type = PPPD_OPEN_ABORTED;
			lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, 0, &srv_response);


			PPPD_LOG_INFO(("%s connection handle %d\n",__FUNCTION__,itc_msg->ConnHandle));

			/*server_info->poll_info.fds[READ_FD].fd = modemFd;
			server_info->poll_info.max_fds++;
			server_info->poll_info.fds[READ_FD].events = POLL_EVENTS;
			server_info->poll_info.fds[TUN_FD].fd = tunnelFd;
			server_info->poll_info.max_fds++;
			server_info->poll_info.fds[TUN_FD].events = POLL_EVENTS;
			PPPD_LOG_INFO(("select_maxfds %d ", server_info->poll_info.max_fds));*/
			return PPPD_STATUS_OPEN_ABORTED;
		}


	if(mod_open_st != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("open modem failed ret %d\n",mod_open_st));
		return mod_open_st;

	}
	device_node->bundle_info->modem_fd = modemFd;

	/*sending callback for dialing */
	PPPD_LOG_INFO(("********SENDING MODEM DIALING CALLBACK ********\n"));
	srv_response.ServerAsyncStateMsg.currentState = PPPD_STATE_DIADLING;
	srv_response.ServerAsyncStateMsg.ptprogressCb = client_msg->ClientOpenMsg.ptProgressCb;
	/*How to find interface name */
	srv_response.ServerAsyncStateMsg.type = PPPD_ASYNC_PROGRESS;
	lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, 0, &srv_response);
	if(lret != PPPD_STATUS_OK)
	{
		/*try sending the error msg to client */
		REPORT_ASYNC_ERROR(itc_msg->ConnHandle, ifname, lret);
		PPPD_LOG_ERROR(("IPC Send Failed \n"));
		return lret;
	}

	device_node->deviceState  = OPEN_PROGRESS;
	PPPD_LOG_INFO(("%s connection handle %d\n",__FUNCTION__,itc_msg->ConnHandle));

	server_info->poll_info.fds[READ_FD].fd = modemFd;
	server_info->poll_info.max_fds++;
	server_info->poll_info.fds[READ_FD].events = POLL_EVENTS;
	server_info->poll_info.fds[TUN_FD].fd = tunnelFd;
	server_info->poll_info.max_fds++;
	server_info->poll_info.fds[TUN_FD].events = POLL_EVENTS;
	PPPD_LOG_INFO(("select_maxfds %d ", server_info->poll_info.max_fds));

	bundle_Open(device_node->bundle_info);
	return lret;

}

/* Macro to return the PPPD_GetOptions API status through an IPC Call */
#define PPPD_SERVER_GET_OPTIONS_STATUS(connHandle, ifname, msg_id, eStatus) {\
	srv_response.ServerOptionsMsg.type = PPPD_OPTIONS;\
	strcpy(srv_response.ServerOptionsMsg.interfaceName, ifname);\
	srv_response.ServerOptionsMsg.ret_status = eStatus;\
	eStatus =  PPPD_SERVER_ipc_send(connHandle, (IPC_MessageId)msg_id, &srv_response);\
	if(eStatus != PPPD_STATUS_OK) \
	{\
		PPPD_LOG_ERROR(("IPC send Failed return = %d \n", eStatus));\
	}\
	else {\
		PPPD_LOG_INFO(("IPC send success \n"));\
	}\
	PPPD_LOG_FN_EXIT((eStatus));\
	return eStatus;\
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleOptionsMsg function
 *
 *  This function handles PPPD_GetOptions message from client side and it maes getOptions a
 *  blocking call
 *
 *  @param[in]  itc_msg		pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleOptionsMsg(PPPD_ITCMsg* itc_msg)
{

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(itc_msg == NULL)
	{
		PPPD_LOG_ERROR(("itc msg passed null"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
	if(client_msg == NULL)
	{
		PPPD_LOG_ERROR(("client msg passed null"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("Recvd Interface name = %s, msg_id = %d, msg_len = %d \n",
				client_msg->ClientOptionsMsg.interfaceName,
				itc_msg->msg_id, itc_msg->msg_len));

	PPPD_IfName ifname;
	PPPD_SERVER_Msg srv_response;
	PPPD_SERVER_DeviceInterface* device_info;
	SYSTEM_STATUS eStatus = PPPD_STATUS_FAILURE;

	strcpy(ifname, client_msg->ClientOpenMsg.interfaceName);
	/* Check the requested interface name exists in the linked list */
	eStatus = PPPD_SERVER_GetNode_ifname(client_msg->ClientOptionsMsg.interfaceName, &device_info);
	if(eStatus != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("Could not find the node with requested ifname = %s\n",
					client_msg->ClientOptionsMsg.interfaceName));
		PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg->ConnHandle, ifname,
				itc_msg->msg_id, eStatus);
	}
	PPPD_LOG_INFO(("Current PPP Device State  = 0x%x, pointer = %p \n",
				device_info->deviceState, device_info));

	/*
	 * If the PPPD_GetOptions API execution is in progress for the same interface name, then
	 * another request shall not be entertained
	 */
	if(device_info->optionsFlag == true)
	{
		PPPD_LOG_ERROR(("Execution of PPPD_GetOptions is already in progress, so new one shall not be entertained \n"));
		eStatus = PPPD_STATUS_FAILURE;
		PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg->ConnHandle, ifname, itc_msg->msg_id, eStatus);
	}
	else
	{
		PPPD_LOG_INFO(("Currently no GetOptions is in execution \n"));
	}

	/* Operate based on the PPPD Device State */
	switch(device_info->deviceState)
	{
		/*
		 * If PPPD Server is in the process of establishing the PPP link
		 * i.e Device State is in OPEN_PROGRESS and PPPD_GetOptions API is invoked,
		 * then the API has to be blocked till the PPP link is established or it fails.
		 */
		case OPEN_PROGRESS:
			PPPD_LOG_INFO(("Current PPP Device State is OPEN_PROGRESS \n"));
			/* Copy the contents of ITC message received to options_itc_msg for later use */
			memcpy(&device_info->options_itc_msg, itc_msg, sizeof(PPPD_ITCMsg));
			/* The Client IPC message is not required to be stored for futher processing */
			device_info->options_itc_msg.recv_msg = NULL;
			PPPD_LOG_INFO(("options msg_id = %d, options msg_len = %d \n",
						device_info->options_itc_msg.msg_id,
						device_info->options_itc_msg.msg_len));

			/* Set the PPPD_GetOptions has been invoked in the client device node */
			device_info->optionsFlag = true;
			eStatus = PPPD_STATUS_OK;
			break;

			/*
			 * If PPPD Server has failed to establish the PPP link
			 * i.e Device State is in OPEN_FAILED and PPPD_GetOptions API is invoked,
			 * then the API shall return failure with no update.
			 */
		case OPEN_FAILED:
			PPPD_LOG_INFO(("Current PPP Device State is OPEN_FAILED \n"));
			eStatus = PPPD_STATUS_FAILURE;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg->ConnHandle, ifname,
					itc_msg->msg_id, eStatus);
			/*
			 * If PPPD Server has successfully established the PPP link
			 * i.e Device State is in OPENED and PPPD_GetOptions API is invoked,
			 * then the API shall return success with update.
			 */
		case OPENED:
			PPPD_LOG_INFO(("Current PPP Device State is OPENED \n"));
			PPPD_SERVER_getOptions_bundle(device_info, &srv_response.ServerOptionsMsg);
			eStatus = PPPD_STATUS_OK;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg->ConnHandle,
					ifname, itc_msg->msg_id, eStatus);

		default:
			PPPD_LOG_ERROR(("Unknown state of PPP Device State \n"));
			eStatus = PPPD_STATUS_FAILURE;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg->ConnHandle, ifname,
					itc_msg->msg_id, eStatus);
	}
	PPPD_LOG_FN_EXIT((eStatus));
	return eStatus;
}

static SYSTEM_STATUS PPPD_SERVER_HandleRegisterClientMsg(PPPD_ITCMsg* itc_msg)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_SERVER_Msg srv_response;
	SYSTEM_STATUS eStatus = PPPD_STATUS_FAILURE;
	if(itc_msg == NULL)
	{
		PPPD_LOG_ERROR(("itc msg passed null"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
	if(client_msg == NULL)
	{
		PPPD_LOG_ERROR(("client msg passed null"));
		PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("Type = %s, msg_id = %d, msg_len = %d \n",
				client_msg->ClientRegisterMsg.type,
				itc_msg->msg_id, itc_msg->msg_len));


    srv_response.ServerRegisterClientMsg.type = PPPD_REGISTER_CLIENT;
    srv_response.ServerRegisterClientMsg.handle = g_PPPD_Server_CallBackEntry.handle;
	srv_response.ServerRegisterClientMsg.ret_status = eStatus;
    g_PPPD_Server_IPCEntry.ConnHandle = itc_msg->ConnHandle;
    g_PPPD_Server_IPCEntry.msg_id = itc_msg->msg_id;
	eStatus =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId)itc_msg->msg_id, &srv_response);
	if(eStatus != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("IPC send Failed return = %d \n", eStatus));
	}
	else {
		PPPD_LOG_INFO(("IPC send success \n"));
	}
	PPPD_LOG_FN_EXIT((eStatus));
    return eStatus;
}

/* Server & Client  side Register client implementation */

/*!
 * @brief Register Client
 *          This is an API used by PPPD client to register its callback to configure the TCP/IP stack
 *  @param[in] callback callback registered by client to get XNET settings
 *  @param[out] handle handle returned by PPPD to identify the client
 *  @param[in] userContext Context given as parameter to the callback function.
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_FAILURE in case of failure.
 */
SYSTEM_STATUS PPPD_RegisterClient(PPPD_XNET_NOTIFIER callback, PPPD_ClientHandle *handle,void *userContext)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    SYSTEM_STATUS eStatus = PPPD_STATUS_OK;

    if (callback == NULL)
	{
		PPPD_LOG_ERROR(("Invalid Callback paased by client\n"));
		eStatus = PPPD_STATUS_FAILURE;
	}
    else if ((g_PPPD_Server_CallBackEntry.notifyCallback != NULL) &&
             (g_PPPD_Server_CallBackEntry.handle != 0U))
    {
        PPPD_LOG_INFO(("Callback already registered\n"));
    }
    else
    {
        g_PPPD_Server_CallBackEntry.notifyCallback = callback;
        g_PPPD_Server_CallBackEntry.user_context = userContext;
        ++(g_PPPD_Server_CallBackEntry.handle);
        *handle =(g_PPPD_Server_CallBackEntry.handle);
        PPPD_LOG_INFO(("Callback registered successfully\n"));
    }
    PPPD_LOG_FN_EXIT((eStatus));
    return eStatus;
}

/*!
 * @brief Unregister Client
 *          This is an API used by PPPD client to unregister its callback
 *  @param[in] handle handle to identify the registered callback
 *  @retval #PPPD_STATUS_OK if success.
 *  @retval #PPPD_STATUS_FAILURE in case of failure.
 */
SYSTEM_STATUS PPPD_UnRegisterClient(PPPD_ClientHandle handle)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    SYSTEM_STATUS eStatus = PPPD_STATUS_OK;
    /* If handle matches then unregister the callback mechanism */
    if (handle == g_PPPD_Server_CallBackEntry.handle)
    {
        g_PPPD_Server_CallBackEntry.notifyCallback = NULL;
        g_PPPD_Server_CallBackEntry.handle = 0U;
        g_PPPD_Server_CallBackEntry.user_context = NULL;
        PPPD_LOG_INFO(("Callback unregistered successfully\n"));
    }
    else
    {
        PPPD_LOG_ERROR(("Handle does not match\n"));
        eStatus = PPPD_STATUS_FAILURE;
    }
    PPPD_LOG_FN_EXIT((eStatus));
    return eStatus;
}


static void PPPD_XNETSettingHandler(PPPD_ClientHandle handle,PPPD_NetworkConfiguration *xnet_configuration,uint32_t num_configuration)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_SERVER_Msg srv_response;
    uint32_t index;
    SYSTEM_STATUS eStatus = PPPD_STATUS_OK;

    srv_response.ServerXnetResponseMsg.type = PPPD_NETWORK_CONFIGURATION_RESP;
    srv_response.ServerXnetResponseMsg.handle = g_PPPD_Server_CallBackEntry.handle;
	srv_response.ServerXnetResponseMsg.ret_status = eStatus;
    srv_response.ServerXnetResponseMsg.num_configuration = num_configuration;
    srv_response.ServerXnetResponseMsg.xnet_configuration = xnet_configuration;

	eStatus =  PPPD_SERVER_ipc_send(g_PPPD_Server_IPCEntry.ConnHandle, (IPC_MessageId)g_PPPD_Server_IPCEntry.msg_id, &srv_response);
	if(eStatus != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("IPC send Failed return = %d \n", eStatus));
	}
	else
    {
		PPPD_LOG_INFO(("IPC send success \n"));
	}
    /* Now need to deallocate */
    for (index = 0U;index<num_configuration;index++)
    {
        switch(xnet_configuration[index].option)
        {
            case PPPD_XNET_OPTION_SET_MTU:
                (void)PPPD_SERVER_FREE(xnet_configuration[index].payload.mtu_payload);
                break;

            case PPPD_XNET_OPTION_ADD_ADDRESS:
            case PPPD_XNET_OPTION_DELETE_ADDRESS:
                (void)PPPD_SERVER_FREE(xnet_configuration[index].payload.set_address_payload);
                break;

            case PPPD_XNET_OPTION_SET_DNS_SERVER:
                (void)PPPD_SERVER_FREE(xnet_configuration[index].payload.dns_server_payload);
                break;

            case PPPD_XNET_OPTION_SET_FLAGS:
                (void)PPPD_SERVER_FREE(xnet_configuration[index].payload.set_flags_payload);
                break;

            default:
                break;
        }
    }
    if((PPPD_SERVER_FREE(xnet_configuration)) == MEMMAN_API_STATUS_OK)
	{
		PPPD_LOG_INFO(("itc message Memory Free success"));
	}
	else
	{
		PPPD_LOG_ERROR(("itc message Memory Free Failed"));
	}

    PPPD_LOG_FN_EXIT((eStatus));
}

static SYSTEM_STATUS PPPD_SERVER_HandleUnRegisterClientMsg(PPPD_ITCMsg* itc_msg)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_SERVER_Msg srv_response;
    SYSTEM_STATUS eStatus = PPPD_STATUS_FAILURE;
    if(itc_msg == NULL)
    {
    	PPPD_LOG_ERROR(("itc msg passed null"));
    	PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
    	return PPPD_STATUS_FAILURE;
    }

    PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
    if(client_msg == NULL)
    {
    	PPPD_LOG_ERROR(("client msg passed null"));
    	PPPD_LOG_FN_EXIT((PPPD_STATUS_FAILURE));
    	return PPPD_STATUS_FAILURE;
    }

    PPPD_LOG_INFO(("Type = %s, msg_id = %d, msg_len = %d \n",
    			client_msg->ClientUnRegisterMsg.type,
    			itc_msg->msg_id, itc_msg->msg_len));


    srv_response.ServerUnRegisterClientMsg.type = PPPD_UNREGISTER_CLIENT;
    srv_response.ServerUnRegisterClientMsg.handle = g_PPPD_Server_CallBackEntry.handle;
    srv_response.ServerUnRegisterClientMsg.ret_status = eStatus;
    eStatus =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId)itc_msg->msg_id, &srv_response);
    if(eStatus != PPPD_STATUS_OK)
    {
    	PPPD_LOG_ERROR(("IPC send Failed return = %d \n", eStatus));
    }
    else {
    	PPPD_LOG_INFO(("IPC send success \n"));
    }
    PPPD_LOG_FN_EXIT((eStatus));
    return eStatus;
}





/******************************************************************************************/
/**  @brief PPPD_SERVER_UpdateOptionsMsg function
 *
 *  This function handles PPPD_GetOptions if this was invoked when the PPP link was
 *  getting established. This will be invoked after the link is up or failed to return
 *  the status of the API through IPC.
 *
 *  @param[in]  device_info	pointer to device info
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_UpdateOptionsMsg(PPPD_SERVER_DeviceInterface *device_info)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	SYSTEM_STATUS eStatus = PPPD_STATUS_FAILURE;

	if(device_info == NULL)
	{
		PPPD_LOG_ERROR(("device_info is NULL \n"));
		PPPD_LOG_FN_EXIT((eStatus));
		return eStatus;
	}

	PPPD_LOG_INFO(("device_info = %p \n", device_info));
	PPPD_ITCMsg itc_msg;
	memcpy(&itc_msg, &device_info->options_itc_msg, sizeof(PPPD_ITCMsg));
	/* This pointer is NULL as the Client IPC message is not required to be sent back */
	itc_msg.recv_msg = device_info->options_itc_msg.recv_msg;
	PPPD_LOG_INFO(("recv msg pointer = %p\n handle=%d id=%d len=%d \n",
				itc_msg.recv_msg,itc_msg.ConnHandle, itc_msg.msg_id,itc_msg.msg_len));

	PPPD_SERVER_Msg srv_response;
	PPPD_IfName ifname;
	strcpy(ifname, device_info->interface_name);
	PPPD_LOG_INFO(("ifname = %s \n", ifname));
	/* Reset the flag as the response to the PPPD_GetOptions is being executed here */
	device_info->optionsFlag = false;

	/* Operate based on the PPPD Device State */
	switch(device_info->deviceState)
	{
		/*
		 * If PPPD Server is in the process of establishing the PPP link
		 * i.e Device State is in OPEN_PROGRESS, this execution flow should not come here.
		 * As this will be invoked only if the PPP link is up or failed. So return failure.
		 */
		case OPEN_PROGRESS:
			PPPD_LOG_INFO(("Current PPP Device State is OPEN_PROGRESS \n"));

			eStatus = PPPD_STATUS_FAILURE;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg.ConnHandle,
					ifname, itc_msg.msg_id, eStatus);

			/*
			 * If PPPD Server has failed to establish the PPP link
			 * i.e Device State is in OPEN_FAILED and PPPD_GetOptions API is invoked,
			 * then the API shall return failure with no update.
			 */
		case OPEN_FAILED:
			PPPD_LOG_INFO(("Current PPP Device State is OPEN_FAILED \n"));
			eStatus = PPPD_STATUS_FAILURE;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg.ConnHandle, ifname,
					itc_msg.msg_id, eStatus);

			/*
			 * If PPPD Server has successfully established the PPP link
			 * i.e Device State is in OPENED and PPPD_GetOptions API is invoked,
			 * then the API shall return success with update.
			 */
		case OPENED:
			PPPD_LOG_INFO(("Current PPP Device State is OPENED \n"));
			PPPD_SERVER_getOptions_bundle(device_info, &srv_response.ServerOptionsMsg);
			eStatus = PPPD_STATUS_OK;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg.ConnHandle, ifname,
					itc_msg.msg_id, eStatus);

		default:
			PPPD_LOG_ERROR(("Unknown state of PPP Device State \n"));
			eStatus = PPPD_STATUS_FAILURE;
			/* This macro has a return statement, so no break */
			PPPD_SERVER_GET_OPTIONS_STATUS(itc_msg.ConnHandle, ifname,
					itc_msg.msg_id, eStatus);
	}
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleLinkDownMsg function
 *
 *  This function handles the linkdown message sent while link establishment failure
 *
 *  @param[in]  itc_msg		pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleLinkDownMsg(PPPD_ITCMsg* itc_msg)
{

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	/*parse the list to find the device_info */

	SYSTEM_STATUS lret = PPPD_STATUS_OK;
	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
	/*get the session list using bundle */
	/* check whether ipc status in the ipc list */
	PPPD_SERVER_DeviceInterface* deviceInfo;
	lret = PPPD_SERVER_GetNode_bundle(client_msg->ClientLinkDownMsg.bundle_info, &deviceInfo);
	if(lret != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("Could not found the node:: could not close connection"));
		return PPPD_STATUS_FAILURE;
	}

	if(deviceInfo->ptProcessList->ipcStatus == IPC_CLOSED)
	{
		PPPD_SERVER_ProcessList* processList = deviceInfo->ptProcessList;

		PPPD_LOG_INFO(("PPPD_SERVER_HandleLinkDownMsg deviceInfo->ptProcessList->ipcConnHandle %x\n",deviceInfo->ptProcessList->ipcConnHandle));
		lret = PPPD_CloseConnection(deviceInfo);
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("PPPD_CloseConnection failed ret %d\n",lret));
		}
		PPPD_LOG_INFO(("removing list node"));

		lret = PPPD_SERVER_removeListNode(deviceInfo);
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("PPPD_SERVER_removeListNode failed ret %d\n",lret));
		}
		//since all the connections in that process are closed
		if(processList->sessionListHead == NULL)
		{
			//since all the connections in that process are closed
			if((shutdown_flag == 1) &&
					(server_info->processListHead == processList) &&
					(processList->next == NULL) && (processList->prev == NULL))
			{
				SHUTDOWN = 1;
			}
			//since all the connections in that process are closed
			PPPD_LOG_INFO(("deleting process node"));
			PPPD_SERVER_DelProcessNode(processList);
			//adjust the processlinked list
			//since all the connections in that process are closed
		}
		return PPPD_STATUS_OK;
	}
	/*scenario 1: open_progress -- trying to establish connection, failed negotiaion */
	/*not required to send error callback */
	/*scenario 2: opened -- link already up,but idle for long time so server closes link */
	/*required to send error callback */
	/*scenario 3: async close -- link up, other application wants to use modem, so async released called*/
	/*required to send error callback */
	else if((deviceInfo->deviceState == OPEN_PROGRESS) ||
			(deviceInfo->deviceState == OPENED))
	{
		//don't close the tunnel .. tunnel will be closed with pppd_close call
		server_info->poll_info.fds[TUN_FD].fd = 0;
		if(server_info->poll_info.max_fds > 1)
		{
		server_info->poll_info.max_fds--;
		}
		server_info->poll_info.fds[READ_FD].fd = 0;
		if(server_info->poll_info.max_fds > 1)
		{
		server_info->poll_info.max_fds--;
		}
		lret =  close_modem();
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("MODEM_close failed ret %d\n",lret));
		}
		else
		{
			PPPD_LOG_INFO((" close_modem success"));
			//close(deviceInfo->bundle_info->modem_fd);
			deviceInfo->bundle_info->modem_fd = 0;

		}
			PPPD_SERVER_Msg srv_response;
			/*send error callback to client */
			srv_response.ServerAsyncErrorMsg.type = PPPD_ASYNC_ERROR;
			strcpy(srv_response.ServerAsyncErrorMsg.interfaceName, deviceInfo->interface_name);
			PPPD_LOG_INFO(("Error event = %d \n", deviceInfo->errorEvent));
			if(deviceInfo->errorEvent == PPPD_STATUS_OK)
			{
				srv_response.ServerAsyncErrorMsg.error_code =PPPD_STATUS_PHONE_HUNG_UP;
			}
			else
			{
				srv_response.ServerAsyncErrorMsg.error_code = deviceInfo->errorEvent;
			}
			lret =  PPPD_SERVER_ipc_send(deviceInfo->ptProcessList->ipcConnHandle,
					0,
					&srv_response);
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("IPC send Failed ret %d \n",lret));
			}


		/* change device state to open failed */
		deviceInfo->deviceState = OPEN_FAILED;

		/*
		 * Check if the PPPD_GetOptions API has been invoked during the link establishment process,
		 * If so then inform the Client with the failure message
		 */
		if(deviceInfo->optionsFlag == true)
		{
			PPPD_LOG_INFO(("Response to PPPD_GetOptions API is pending... \n"));
			lret = PPPD_SERVER_UpdateOptionsMsg(deviceInfo);
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_SERVER_UpdateOptionsMsg failed \n"));
			}
			else
			{
				PPPD_LOG_INFO(("PPPD_SERVER_UpdateOptionsMsg success \n"));
			}
		}
		else
		{
			PPPD_LOG_INFO(("No Response to PPPD_GetOptions API is pending... \n"));
		}
	}
	/*case only when the ppp connection getting closed */
	else if(deviceInfo->deviceState == CLOSED)
	{

		PPPD_LOG_INFO(("device state closed "));
		PPPD_SERVER_Msg srv_response;
		srv_response.ServerCloseMsg.type = PPPD_CLOSE;
		PPPD_LOG_INFO(("ifname %s\n",deviceInfo->interface_name));
		strcpy(srv_response.ServerCloseMsg.interfaceName, deviceInfo->interface_name);
		srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_OK;
		/*while closing the connection error is happend */
		if(!SYSTEM_STATUS_IS_OK(client_msg->ClientLinkDownMsg.ret_status))
		{
			srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_FAILURE;
			lret =  PPPD_SERVER_ipc_send(
					deviceInfo->ptProcessList->ipcConnHandle,
					(IPC_MessageId) deviceInfo->closeMsgId,
					&srv_response);


			srv_response.ServerAsyncErrorMsg.error_code = PPPD_STATUS_INVALID_INTERFACE_NAME;
			srv_response.ServerAsyncErrorMsg.type = PPPD_ASYNC_ERROR;
			lret =  PPPD_SERVER_ipc_send(deviceInfo->ptProcessList->ipcConnHandle,
					(IPC_MessageId) deviceInfo->closeMsgId,
					&srv_response);
			return PPPD_STATUS_FAILURE;
		}

		PPPD_LOG_INFO(("closing connection"));

		PPPD_CloseConnection(deviceInfo);

		PPPD_LOG_INFO(("Send PPPD_CLOSE message deviceInfo->ptProcessList->ipcConnHandle %x\n",deviceInfo->ptProcessList->ipcConnHandle));
		lret =  PPPD_SERVER_ipc_send(deviceInfo->ptProcessList->ipcConnHandle,
				(IPC_MessageId) deviceInfo->closeMsgId,
				&srv_response);
		PPPD_SERVER_removeListNode(deviceInfo);
	}
	/* this scenario should not occur in state machine */
	else if(deviceInfo->deviceState == OPEN_FAILED)
	{

		/*Not suppos to come here */
		PPPD_LOG_INFO(("state is open failed\n"));
	}
	return lret;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleCloseMsg function
 *
 *  This function handles the PPPD_Close message sent from the cleint
 *
 *  @param[in]  itc_msg		pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleCloseMsg(PPPD_ITCMsg* itc_msg)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;

	PPPD_LOG_INFO(("recieved interface name %s\n",client_msg->ClientCloseMsg.interfaceName));
	SYSTEM_STATUS lret;

	PPPD_SERVER_DeviceInterface* device_info;
	lret = PPPD_SERVER_GetNode_ifname(client_msg->ClientCloseMsg.interfaceName, &device_info);

	PPPD_LOG_INFO(("Got device handle for IFNAME \n"));

	PPPD_LOG_INFO(("lret is %x\n",lret));

	if(lret != PPPD_STATUS_OK)
	{
		PPPD_SERVER_Msg srv_response;
		srv_response.ServerCloseMsg.type = PPPD_CLOSE;
		srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_FAILURE;
		strcpy(srv_response.ServerCloseMsg.interfaceName,client_msg->ClientCloseMsg.interfaceName);
		/*Send failure msg to client */

		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);
		/*neglet the return */

		srv_response.ServerAsyncErrorMsg.error_code = PPPD_STATUS_INVALID_INTERFACE_NAME;
		srv_response.ServerAsyncErrorMsg.type = PPPD_ASYNC_ERROR;
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);

		/*if ret is failure what to do ??? */
		return PPPD_STATUS_FAILURE;
	}
	if((device_info->deviceState == OPENED) || (device_info->deviceState == OPEN_PROGRESS))
	{
		PPPD_LOG_INFO(("Device State in  OPENED/OPENING \n"));
		device_info->closeMsgId =  (IPC_MessageId) itc_msg->msg_id;
		/*changing state to close if it is in open */
/*		if(device_info->deviceState == OPENED)*/
			device_info->deviceState = CLOSED;
		bundle_Close(device_info->bundle_info);
		return PPPD_STATUS_OK;
	}

#if 0
	else if(device_info->deviceState == OPEN_PROGRESS)
	{
		PPPD_LOG_INFO(("Device State in  OPEN PROGRESS\n"));
		PPPD_SERVER_Msg srv_response;
		PPPD_LOG_INFO(("OPEN IN PROGRESS Can't close the connection \n"));
		srv_response.ServerCloseMsg.type = PPPD_CLOSE;
		srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_FAILURE;
		strcpy(srv_response.ServerCloseMsg.interfaceName,client_msg->ClientCloseMsg.interfaceName);
		/*Send failure msg to client */
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);

	}
    #endif
	else if(device_info->deviceState == OPEN_FAILED)
	{

		PPPD_LOG_INFO(("Device State in  OPEN FAILED\n"));
		/*Need to close the tunnel, didnot close if open failed */

		PPPD_LOG_INFO(("close tunnel\n"));
		close_tunnel(device_info->bundle_info->tun_fd);
		//connection close already in progress
		PPPD_LOG_INFO(("Send Message\n"));
		PPPD_SERVER_Msg srv_response;
		srv_response.ServerCloseMsg.type = PPPD_CLOSE;
		srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_OK;
		strcpy(srv_response.ServerCloseMsg.interfaceName,client_msg->ClientCloseMsg.interfaceName);
		/*Send failure msg to client */
		lret =  PPPD_SERVER_ipc_send(itc_msg->ConnHandle, (IPC_MessageId) itc_msg->msg_id,
				&srv_response);

		PPPD_LOG_INFO(("close bundle\n"));
		bundle_Destroy(device_info->bundle_info);

		PPPD_LOG_INFO(("Remove Device\n"));
		lret = PPPD_SERVER_removeListNode(device_info);
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("PPPD_SERVER_removeListNode failed ret %d\n",lret));
		}
		else
		{
			PPPD_LOG_INFO(("PPPD_SERVER_removeListNode success"));
		}

	}

	else if (device_info->deviceState == OPEN_ABORTED)
		{

			PPPD_LOG_INFO(("Device State in  OPEN_ABORTED\n"));
			/*Need to close the tunnel, didnot close if open failed */

			PPPD_LOG_INFO(("close tunnel\n"));
			close_tunnel(device_info->bundle_info->tun_fd);


			PPPD_SERVER_Msg srv_response;
			device_info->deviceState = CLOSED;
			PPPD_LOG_INFO(("Send Message\n"));
			srv_response.ServerCloseMsg.type = PPPD_CLOSE;
			srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_OK;
			strcpy(srv_response.ServerCloseMsg.interfaceName,client_msg->ClientCloseMsg.interfaceName);

			device_info->closeMsgId =  (IPC_MessageId) itc_msg->msg_id;
			PPPD_LOG_INFO(("Sending PPPD_CLOSE message back to client  itc_msg->ConnHandle  %x  \n",itc_msg->ConnHandle));
				lret =	PPPD_SERVER_ipc_send(itc_msg->ConnHandle,
								(IPC_MessageId) device_info->closeMsgId,
								&srv_response);
			srv_response.ServerCloseMsg.type = PPPD_CLOSE;
			srv_response.ServerCloseMsg.ret_status = PPPD_STATUS_OK;
			PPPD_LOG_INFO(("close bundle\n"));
			bundle_Destroy(device_info->bundle_info);
		}

	return PPPD_STATUS_OK;

}
/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleIpcCloseMsg function
 *
 *  This function handles the IPC_Close message sent from the cleint
 *
 *  @param[in]  itc_msg		pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleIpcCloseMsg(PPPD_ITCMsg* itc_msg)
{

    /*parse the list to find the device_info */
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    if(server_info->processListHead == NULL)
    {
        PPPD_LOG_ERROR(("Process list head is NULL, no client exist \n"));
        return PPPD_STATUS_FAILURE;
    }
    else
    {
        PPPD_SERVER_ProcessList* processList = server_info->processListHead;
        PPPD_SERVER_ProcessList* temp_processList = NULL;
        PPPD_LOG_INFO((" processlist = %p \n", processList));

        while(processList)
        {
            PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
            uint32_t connectionHandle = client_msg->ClientIpcEventMsg.ipcConnHandle;
            temp_processList = processList->next;
            if(processList->ipcConnHandle == connectionHandle)
            {
                processList->ipcStatus = IPC_CLOSED;
                /*close all sessions in that process*/
                if(processList->sessionListHead != NULL)
                {
                    PPPD_SERVER_DeviceInterface* sessionList = processList->sessionListHead;
                    PPPD_SERVER_DeviceInterface* temp_sessionList = NULL;
                    while(sessionList)
                    {
                        temp_sessionList = sessionList->next;
                        if((sessionList->deviceState == OPENED) ||
                            (sessionList->deviceState == OPEN_PROGRESS))
                        {
                            bundle_Close(sessionList->bundle_info);
                        }
                        else if(sessionList->deviceState == OPEN_FAILED)
                        {
                            close_tunnel(sessionList->bundle_info->tun_fd);
                            PPPD_SERVER_removeListNode(sessionList);
                        }
                        sessionList = temp_sessionList;
                    }
                }
                else
                {
                    PPPD_SERVER_DelProcessNode(processList);
                }
            }
            processList = temp_processList;
        }
    }
    return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleIpcCreateMsg function
 *
 *  This function handles the Crate message
 *
 *  @param[in]  itc_msg		pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleIpcCreateMsg(PPPD_ITCMsg* itc_msg)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_CLIENT_Msg* client_msg = (PPPD_CLIENT_Msg*)itc_msg->recv_msg;
	PPPD_SERVER_ProcessList* processlist;
	PPPD_LOG_INFO(("Requesting memory of (PPPD_SERVER_ProcessList) size = %d \n",sizeof(PPPD_SERVER_ProcessList)));
	processlist = PPPD_SERVER_ALLOC(sizeof(PPPD_SERVER_ProcessList));
	if(processlist == NULL)
	{
		PPPD_LOG_ERROR(("SERVER MALLOC FAILS\n"));
		return IPC_SERVER_STATUS_ERROR;
	}
	strcpy((char*) processlist->ipcIfName, client_msg->ClientIpcEventMsg.ifName);
	processlist->ipcConnHandle = client_msg->ClientIpcEventMsg.ipcConnHandle;
	processlist->ipcStatus = IPC_OPENED;
	processlist->sessionListHead = NULL;
	processlist->next = NULL;
	processlist->prev = NULL;
	/*create list node to support multiprocess */
	PPPD_SERVER_AddProcessNode(processlist);
	return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_getOptions_bundle function
 *
 *  This function will be filling parameters for getOptions msg.
 *
 *  @param[in]  device_info		pointer to PPPD_SERVER_DeviceInterface structure
 *  @param[in]  ServerOptionsMsg	pointer to PPPD_SERVER_OptionsMsg
 *  @param[out]  MTU			MTU on the tunnel interface
 *  @param[out]  MRU			MRU on the tunnel interface
 *  @param[out]  localAddress		local ip address
 *  @param[out]  peerAddress		peer ip address
 *  @param[out]  defaultGateway	default gateway address
 *  @param[out]  primaryDNS		primary DNS if negotiated
 *  @param[out]  secondaryDNS  	secondary DNS if negotiated
 */
/******************************************************************************************/
void PPPD_SERVER_getOptions_bundle(PPPD_SERVER_DeviceInterface* device_info, PPPD_SERVER_OptionsMsg* ServerOptionsMsg)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	char* string_address;
	strcpy(ServerOptionsMsg->defaultGateway, PPP_DEFAULT_IP_ADDR);
	strcpy(ServerOptionsMsg->primaryDNS, PPP_DEFAULT_IP_ADDR );
	strcpy(ServerOptionsMsg->secondaryDNS, PPP_DEFAULT_IP_ADDR);
	ServerOptionsMsg->MTU = device_info->bundle_info->links->physical->link.lcp.cfg.mtu;
	ServerOptionsMsg->MRU = device_info->bundle_info->links->physical->link.lcp.cfg.mru;

	string_address = inet_ntoa(device_info->bundle_info->ncp.ipcp.my_ip);
	strcpy(ServerOptionsMsg->localAddress, string_address);

	string_address = inet_ntoa(device_info->bundle_info->ncp.ipcp.peer_ip);
	strcpy(ServerOptionsMsg->peerAddress, string_address);

	/*TODO no Gateway info in bundle returing ip */

	string_address = inet_ntoa(device_info->bundle_info->ncp.ipcp.my_ip);
	strcpy(ServerOptionsMsg->defaultGateway, string_address);

	if(device_info->bundle_info->ncp.ipcp.IPCPOptions & PPPD_IPCP_DNS_SERVERS)
	{

		string_address = inet_ntoa(device_info->bundle_info->ncp.ipcp.ns.dns[0]);
		strcpy(ServerOptionsMsg->primaryDNS, string_address);

		string_address = inet_ntoa(device_info->bundle_info->ncp.ipcp.ns.dns[1]);
		strcpy(ServerOptionsMsg->secondaryDNS, string_address);
	}

}
/******************************************************************************************/
/**  @brief PPPD_SERVER_HandleShutdownMsg function
 *
 *  This function handles PPPD_Sutdown message
 *
 *  @param[in]  itc_msg     pointer to PPPD_ITCMsg structure
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_HandleShutdownMsg(PPPD_ITCMsg* itc_msg)
{

    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_SERVER_ProcessList* processlist = server_info->processListHead;
    PPPD_SERVER_ProcessList* temp_processlist;
    /*flag to check any session in a process is active or not */
    bool process_active_falg = false;
    while(processlist)
    {
        process_active_falg = false;
        processlist->ipcStatus = IPC_CLOSED;
        PPPD_SERVER_DeviceInterface* sessionlist = processlist->sessionListHead;
        PPPD_SERVER_DeviceInterface* temp_sessionlist;
        temp_processlist = processlist->next;
        while(sessionlist)
        {
            temp_sessionlist = sessionlist->next;
            if((sessionlist->deviceState == OPENED)||
                (sessionlist->deviceState == OPEN_PROGRESS))
            {
                bundle_Close(sessionlist->bundle_info);
                process_active_falg = true;
            }
            else if(sessionlist->deviceState == OPEN_FAILED)
            {
                close_tunnel(sessionlist->bundle_info->tun_fd);
                PPPD_SERVER_removeListNode(sessionlist);
            }
            sessionlist = temp_sessionlist;
        }

        if(process_active_falg == false)
        {
            /*cleanup everything return from here*/
            PPPD_SERVER_DelProcessNode(processlist);
        }
        processlist = temp_processlist;
    }

    if(server_info->processListHead == NULL)
    {
        /*make shutdown  true */
        SHUTDOWN = 1;
    }

    return PPPD_STATUS_OK;

}
/******************************************************************************************/
/**  @brief PPPD_checkActiveSession function
 *
 *  This function check the active sessions ongoing
 *
 *  @param[in]  processlist		pointer to PPPD_SERVER_ProcessList structure
 *  @param[in]  session		pointer to a pointer of PPPD_SERVER_DeviceInterface
 *  @return PPPD_STATUS_OK if successful
 *  @return PPPD_STATUS_FAILURE in case of failure
 */
/******************************************************************************************/
bool PPPD_checkActiveSession(PPPD_SERVER_ProcessList* processlist,
		PPPD_SERVER_DeviceInterface** session)
{

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_SERVER_DeviceInterface* sessionlist = processlist->sessionListHead;
	for(;sessionlist;sessionlist = sessionlist->next)
	{
		if((sessionlist->deviceState == OPENED) || (sessionlist->deviceState == OPEN_PROGRESS))
		{
			PPPD_LOG_INFO(("session %p is active \n",sessionlist));
			*session = sessionlist;
			return true;
		}
	}

	PPPD_LOG_INFO(("No session is active \n"));
	return false;
}

