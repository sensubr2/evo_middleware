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
 * pppd client ipc
 * This file API definations of client ipc internal to pppd.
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

#include <stdbool.h>
#include <sys/time.h>
#include <pppd_api.h>
#include <pppd_common.h>
#include <pppd_messages.h>
#include <pppd_client.h>
#include <pppd_itc.h>
#include <ssm_api_componentrecord.h>
#include <ssm_common.h>
#include <ssm_api_searchcriteria.h>
#include <ssm_api_search.h>
#include <ssm_api.h>
#include <pppd_memman.h>
#include <pppd_log.h>
#include <string.h>
#include <semaphore.h>
#include <time.h>
#include <errno.h>


#define CLIENT_SEM_WAIT_TIME 10
/** @brief PPPD Client Data Structure */
extern PPPD_CLIENT_Info pppClientInfo;

typedef struct PPPD_CLIENT_ipc_searchinfoTag{
	SSM_API_Search_Hdl searchHdl;
	SSM_API_Search_NResults nResults;
}PPPD_CLIENT_ipc_searchinfo;

static sem_t IpcSearchSync; /* Semaphore used for Timed wait for the IPC search response */
static PPPD_CLIENT_ipc_searchinfo ipc_searchinfo; /* One time used for storing Search results for proper IPC handle */

#if 0
extern PPPD_callBackEntry_t g_PPPD_Client_CallBackEntry;
#endif



SYSTEM_STATUS  PPPD_CLIENT_ipcListner(IPC_MessageId msgId, uint8_t *message,
		uint16_t messageLen);
/******************************************************************************************/
/**  @brief PPPDSearch_ResultsCb function
  *
  *  This is the callback function for SSM search results
  *
  *  @param[in] handle	Hnadle required by SSM COmponet
  *  @param[in] result_count    Count for searching keyword
  */
/******************************************************************************************/
void PPPDSearch_ResultsCb(SSM_API_Search_Hdl handle,SSM_API_Search_NResults result_count)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("PPPDSearch_ResultsCb: result count= %d\n", result_count));

	ipc_searchinfo.searchHdl = handle;
	ipc_searchinfo.nResults = result_count;
	if(sem_post(&IpcSearchSync) != 0) 
	{
		PPPD_LOG_ERROR(("sem_post failed for IpcSearchSync \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("sem_post success for IpcSearchSync \n"));
	}
}
/******************************************************************************************/
/**  @brief PPPD_CLIENT_ipc_GetSearchResults function
  *
  *  This is creates the connection handle for IPC
  *
  *  @param[in]  ipc_conn_handle	pointer to ipc_connection handle
  *  @param[out] ipc_conn_handle
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_CLIENT_ipc_GetSearchResults(IPC_ConnectionHandle* ipc_conn_handle)
{
	uint32_t loop_cnt = 0;
	SYSTEM_STATUS lret;
	IPC_ConnectionHandle ipc_conn_hdl;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	for(loop_cnt = 0; loop_cnt < ipc_searchinfo.nResults; loop_cnt++)
	{
		SSM_API_ComponentRecord_Hdl resultHdl;
		lret = SSM_API_Search_GetResult(ipc_searchinfo.searchHdl, loop_cnt, &resultHdl);
		if(lret != SSM_STATUS_OK) 
		{
			PPPD_LOG_ERROR(("SSM_API_Search_GetResult returned error\n"));
			continue;
		}

		IPC_ComponentVersion componentVersion;
		uint8_t ipcAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];

		/* Get the IPC address for a component */
		lret = SSM_API_ComponentRecord_GetIpcAddress(resultHdl, ipcAddress);
		if(lret != SSM_STATUS_OK) 
		{
			PPPD_LOG_ERROR(("SSM_API_ComponentRecord_GetIpcAddress failed \n"));
			continue;
		}

		PPPD_LOG_INFO(("Nb_Results = %d\n", ipc_searchinfo.nResults));
		PPPD_LOG_INFO(("ipcAddress = %s\n", ipcAddress));
		PPPD_LOG_INFO(("PPPD_VERSION_NUMBER = %d\n", PPPD_VERSION_NUMBER));

		/* Open IPC client to send/receive request */
		lret = IPC_CLIENT_Open(ipcAddress, (uint8_t *)IPC_INTERFACE_NAME, (uint8_t)PPPD_VERSION_NUMBER,
				&PPPD_CLIENT_ipcListner, &ipc_conn_hdl,
				&componentVersion);
		if(lret != IPC_CLIENT_STATUS_OK) 
		{
			PPPD_LOG_ERROR(("IPC_CLIENT_Open failed \n"));
			continue;
		}
		else 
		{
			PPPD_LOG_INFO((" IPC_CLIENT_Open success, ipc_conn_hdl = %x, ComponentVersion = %d \n",ipc_conn_hdl, componentVersion));
		}
		break;
	}

	/* plz don't rearrange code here get weird probs*/
	if(lret == IPC_CLIENT_STATUS_OK) 
	{
		*ipc_conn_handle = ipc_conn_hdl;
		lret = PPPD_STATUS_OK;
	}

	if(SSM_API_Search_Delete(ipc_searchinfo.searchHdl) != SSM_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("SSM_API_Search_Delete failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("SSM_API_Search_Delete success \n"));
	}
	return lret;
}
/******************************************************************************************/
/**  @brief PPPD_CLIENT_ipc_init function
  *
  *  This is does the initialization of client IPC and SSM search
  *
  *  @param[in]  ipc_conn_handle	pointer to ipc_connection handle
  *  @param[out] ipc_conn_handle
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_CLIENT_ipc_init(IPC_ConnectionHandle* ipc_conn_handle)
{
	SYSTEM_STATUS lret;
	SSM_API_Search_Hdl searchHdl;
	SSM_API_SearchCriteria_Hdl criteriaHdl;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(sem_init(&IpcSearchSync, 0, 0))
	{
		PPPD_LOG_ERROR(("sem_init failed for IpcSearchSync \n"));
		return PPPD_STATUS_FAILURE;
	}

	lret = SSM_API_SearchCriteria_Create(&criteriaHdl);
	if(lret != SSM_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("SSM_API_SearchCriteria_Create failed = %d",lret));
		if(sem_destroy(&IpcSearchSync) != 0) 
		{
			PPPD_LOG_ERROR(("sem_destroy failed for IpcSearchSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("SSM_API_SearchCriteria_Create success.. Setting Component name = %s\n",PPPD_NAME));

	lret = SSM_API_SearchCriteria_SetComponentName(criteriaHdl, (uint8_t *)PPPD_NAME);
	if(lret == SSM_STATUS_OK)
	{ 

		PPPD_LOG_INFO(("SSM_API_SearchCriteria_SetComponentName success.. \n"));

		lret = SSM_API_Search_Create(&searchHdl, criteriaHdl, &PPPDSearch_ResultsCb);
	}
	if(lret != SSM_STATUS_OK)
	{
		if(SSM_API_SearchCriteria_Delete(criteriaHdl) != SSM_STATUS_OK) 
		{
			PPPD_LOG_ERROR(("SSM_API_SearchCriteria_Delete failed \n"));
		}
		else 
		{
			PPPD_LOG_INFO(("SSM_API_SearchCriteria_Delete success \n"));
		}

		if(sem_destroy(&IpcSearchSync) != 0) 
		{
			PPPD_LOG_ERROR(("sem_destroy failed for IpcSearchSync \n"));
		}
		else 
		{
			PPPD_LOG_INFO(("sem_destroy success for IpcSearchSync \n"));
		}
		return PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_INFO(("SSM_API_Search_Create success .. \n"));
	/* Information available */
	struct timeval tcurrent;
	struct timeval timeout;

	if(gettimeofday(&tcurrent, NULL) != 0) 
	{
		PPPD_LOG_ERROR(("gettimeofday failed \n"));
		tcurrent.tv_sec = tcurrent.tv_usec = 0;
	}

	timeout.tv_sec  = tcurrent.tv_sec  + CLIENT_SEM_WAIT_TIME ;
	timeout.tv_usec = tcurrent.tv_usec * PPPD_SEC_MSEC ;

	PPPD_LOG_INFO(("Waiting on semaphore for response from SSM Component.... \n"));
	if(sem_timedwait(&IpcSearchSync, (struct timespec *)&timeout) == -1) 
	{
		/* Handle the request event */
		switch(errno)
		{
			case ETIMEDOUT:
				PPPD_LOG_INFO(("SSM search timedout...\n"));
				lret = PPPD_STATUS_FAILURE;
				break;

			default: /* Call error */
				PPPD_LOG_INFO(("SSM search failed \n"));
				lret = PPPD_STATUS_FAILURE;
		}
	}
	else
	{
		PPPD_LOG_INFO(("SSM search passed \n"));
		IPC_ConnectionHandle ipc_connection_handle;
		lret = PPPD_CLIENT_ipc_GetSearchResults(&ipc_connection_handle);
		if(lret == PPPD_STATUS_OK) 
		{
			PPPD_LOG_INFO(("PPPD_CLIENT_ipc_GetSearchResults success \n"));
			*ipc_conn_handle = ipc_connection_handle;
		}
		else 
		{
			PPPD_LOG_ERROR(("PPPD_CLIENT_ipc_GetSearchResults failed \n"));
		}
	}

	if(SSM_API_SearchCriteria_Delete(criteriaHdl) != SSM_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("SSM_API_SearchCriteria_Delete failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("SSM_API_SearchCriteria_Delete success \n"));
	}

	if(sem_destroy(&IpcSearchSync) != 0) 
	{
		PPPD_LOG_ERROR(("sem_destroy failed for IpcSearchSync \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("sem_destroy success for IpcSearchSync \n"));
	}

	return lret;
}
/******************************************************************************************/
/**  @brief PPPD_CLIENT_ipc_term function
  *
  *  This is does the termination of IPC on client side
  *
  *  @param[in]  ipc_conn_handle	ipc_connection handle
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

SYSTEM_STATUS PPPD_CLIENT_ipc_term(IPC_ConnectionHandle ipc_conn_handle)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(IPC_CLIENT_Close(ipc_conn_handle) != IPC_CLIENT_STATUS_OK) 
	{
		PPPD_LOG_ERROR(("IPC_CLIENT_Close failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("IPC_CLIENT_Close success \n"));
	}
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_CLIENT_ipcListner function
  *
  *  This is the callback function for IPC on client side
  *
  *  @param[in] MessageId	Message Id
  *  @param[in] message		pointer to the message
  *  @param[in] messageLen	length of the message
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS  PPPD_CLIENT_ipcListner(IPC_MessageId msgId, uint8_t *message,
		uint16_t messageLen)
{
	PPPD_SERVER_Msg* server_msg = NULL;
	SYSTEM_STATUS ret = IPC_CLIENT_STATUS_OK;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if((message == NULL) || (messageLen == 0)) 
	{
		PPPD_LOG_ERROR(("PPPD_CLIENT_ipcListner: message = %p, messageLen = %d \n", message, messageLen));
		return IPC_CLIENT_STATUS_ERROR;
	}
	server_msg = (PPPD_SERVER_Msg *)message;

	PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner:  msg type= %d msgid= %d \n", server_msg->ServerOpenMsg.type, msgId));

	PPPD_itc_info itc_info;
	itc_info.itc_handle = (SYSTEMITC_API_QUEUE *)msgId;

	PPPD_ITCMsg itc_msg;
	itc_msg.msg_id = msgId;
	itc_msg.msg_len = messageLen;
	itc_msg.ConnHandle = 0;

	switch(server_msg->ServerOpenMsg.type)
	{
		case PPPD_OPEN:
			{
				PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_OPEN Message "));
				itc_msg.recv_msg =
					(PPPD_SERVER_OpenMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_OpenMsg));
				if (itc_msg.recv_msg == NULL) 
				{
					PPPD_LOG_ERROR(("PPPD_Open Message: malloc of size = %d failed",
								sizeof(PPPD_SERVER_Msg)));

					return IPC_CLIENT_STATUS_ERROR;
				}
				memcpy(itc_msg.recv_msg, message, sizeof(PPPD_SERVER_OpenMsg));
				ret = PPPD_client_itc_send(&itc_info, &itc_msg );
				if(ret != PPPD_STATUS_OK) 
				{
					PPPD_LOG_ERROR(("PPPD_Open Message: PPPD_client_itc_send failed \n"));
					PPPD_CLIENT_FREE(itc_msg.recv_msg);
					return IPC_CLIENT_STATUS_OK;
				}
				else 
				{
					PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
				}
				break;
			}

		case PPPD_CLOSE:
			{
				PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_CLOSE Message "));
				itc_msg.recv_msg =
					(PPPD_SERVER_CloseMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_CloseMsg));
				if(itc_msg.recv_msg == NULL)
				{
					PPPD_LOG_ERROR(("PPPD_CLOSE Message: malloc of size= %d failed",
								sizeof(PPPD_SERVER_CloseMsg)));

					return IPC_CLIENT_STATUS_ERROR;
				}
				memcpy(itc_msg.recv_msg, message,sizeof(PPPD_SERVER_CloseMsg));
				PPPD_LOG_INFO(("Sending message to itc_info %x\n",itc_info.itc_handle));
				ret = PPPD_client_itc_send(&itc_info, &itc_msg);
				if(ret != PPPD_STATUS_OK) 
				{
					PPPD_LOG_ERROR(("PPPD_CLOSE Message: PPPD_client_itc_send failed \n"));
					PPPD_CLIENT_FREE(itc_msg.recv_msg);
					return IPC_CLIENT_STATUS_OK;
				}
				else 
				{
					PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
				}
				break;
			}


		case PPPD_OPTIONS:
			{
				PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_OPTIONS Message"));
				itc_msg.recv_msg =
					(PPPD_SERVER_OptionsMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_OptionsMsg));
				if (itc_msg.recv_msg == NULL)
				{
					PPPD_LOG_ERROR(("PPPD_OPTIONS Message: malloc of size = %d failed",
								sizeof(PPPD_SERVER_OptionsMsg)));
					return IPC_CLIENT_STATUS_ERROR;
				}
				memcpy(itc_msg.recv_msg, message,sizeof(PPPD_SERVER_OptionsMsg));
				ret = PPPD_client_itc_send(&itc_info, &itc_msg );
				if(ret != PPPD_STATUS_OK) 
				{
					PPPD_LOG_ERROR(("PPPD_OPTIONS Message: PPPD_client_itc_send failed \n"));
					PPPD_CLIENT_FREE(itc_msg.recv_msg);
					return IPC_CLIENT_STATUS_OK;
				}
				else 
				{
					PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
				}
				break;
			}

        
        case PPPD_REGISTER_CLIENT:
            #if 0
            {
                PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_REGISTER_CLIENT Message"));
                itc_msg.recv_msg =
                    (PPPD_SERVER_RegisterClientMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_RegisterClientMsg));
                if (itc_msg.recv_msg == NULL)
                {
                    PPPD_LOG_ERROR(("PPPD_REGISTER_CLIENT Message: malloc of size = %d failed",
                                sizeof(PPPD_SERVER_RegisterClientMsg)));
                    return IPC_CLIENT_STATUS_ERROR;
                }
                memcpy(itc_msg.recv_msg, message,sizeof(PPPD_SERVER_RegisterClientMsg));
                ret = PPPD_client_itc_send(&itc_info, &itc_msg );
                if(ret != PPPD_STATUS_OK) 
                {
                    PPPD_LOG_ERROR(("PPPD_REGISTER_CLIENT Message: PPPD_client_itc_send failed \n"));
                    PPPD_CLIENT_FREE(itc_msg.recv_msg);
                    return IPC_CLIENT_STATUS_OK;
                }
                else 
                {
                    PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
                }
                break;
            }
            #endif

        case PPPD_UNREGISTER_CLIENT:
            #if 0
            {
                PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_UNREGISTER_CLIENT Message"));
                itc_msg.recv_msg =
                    (PPPD_SERVER_RegisterClientMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_RegisterClientMsg));
                if (itc_msg.recv_msg == NULL)
                {
                    PPPD_LOG_ERROR(("PPPD_REGISTER_CLIENT Message: malloc of size = %d failed",
                                sizeof(PPPD_SERVER_RegisterClientMsg)));
                    return IPC_CLIENT_STATUS_ERROR;
                }
                memcpy(itc_msg.recv_msg, message,sizeof(PPPD_SERVER_RegisterClientMsg));
                ret = PPPD_client_itc_send(&itc_info, &itc_msg );
                if(ret != PPPD_STATUS_OK) 
                {
                    PPPD_LOG_ERROR(("PPPD_REGISTER_CLIENT Message: PPPD_client_itc_send failed \n"));
                    PPPD_CLIENT_FREE(itc_msg.recv_msg);
                    return IPC_CLIENT_STATUS_OK;
                }
                else 
                {
                    PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
                }
                break;
            }
            #endif

        case PPPD_NETWORK_CONFIGURATION_RESP:
            #if 0
            {
                PPPD_SERVER_XnetResponseMsg  *xnet_resp_msg;
                uint32_t num_configuration;
                size_t num;
                PPPD_ClientHandle handle;   
                uint32_t index;
                PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_NETWORK_CONFIGURATION_RESP Message"));
                itc_msg.recv_msg =
                    (PPPD_SERVER_XnetResponseMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_XnetResponseMsg));
                if (itc_msg.recv_msg == NULL)
                {
                    PPPD_LOG_ERROR(("PPPD_NETWORK_CONFIGURATION_RESP Message: malloc of size = %d failed",
                                sizeof(PPPD_SERVER_XnetResponseMsg)));
                    return IPC_CLIENT_STATUS_ERROR;
                }
                xnet_resp_msg = (PPPD_SERVER_XnetResponseMsg *)itc_msg.recv_msg;
                num_configuration = xnet_resp_msg->num_configuration;
                xnet_resp_msg->xnet_configuration = (PPPD_NetworkConfiguration*)PPPD_CLIENT_ALLOC(num_configuration*sizeof(PPPD_NetworkConfiguration));
                num = sizeof(PPPD_SERVER_XnetResponseMsg) + (num_configuration*sizeof(PPPD_NetworkConfiguration));
                memcpy(itc_msg.recv_msg, message,num);
                /* This is quite ugly but seems to be only option now */
                handle = g_PPPD_Client_CallBackEntry.handle;
                if (g_PPPD_Client_CallBackEntry.notifyCallback != NULL)
                {
                    PPPD_LOG_INFO(("num_configuration %d \n",num_configuration));
                    for (index = 0U;index<num_configuration;index++)
                    {
                        PPPD_LOG_INFO(("Option %d \n",
                                    xnet_resp_msg->xnet_configuration[index].option));

                        switch(xnet_resp_msg->xnet_configuration[index].option)
                        {
                            case PPPD_XNET_OPTION_UNDEF:
                            case PPPD_XNET_OPTION_LAST_VALUE:
                                PPPD_LOG_INFO(("Invaild option\n"));
                            break;                            

                            case PPPD_XNET_OPTION_SET_MTU:
                                PPPD_LOG_INFO(("MTU: 0x%x\n",
                                    xnet_resp_msg->xnet_configuration[index].payload.mtu_payload->ifMTU));
                            break;

                            case PPPD_XNET_OPTION_ADD_ADDRESS:
                                PPPD_LOG_INFO(("prefixLen:0x%x\n",
                                    xnet_resp_msg->xnet_configuration[index].payload.set_address_payload->prefixLen));
                            break;

                            case PPPD_XNET_OPTION_SET_DNS_SERVER:
                                PPPD_LOG_INFO(("num_dns_address: 0x%x\n",
                                    xnet_resp_msg->xnet_configuration[index].payload.dns_server_payload->num_dns_address));
                            break;

                            case PPPD_XNET_OPTION_SET_FLAGS:
                                PPPD_LOG_INFO(("flags : 0x%x\n",
                                    xnet_resp_msg->xnet_configuration[index].payload.set_flags_payload->flags));
                            break;

                            case PPPD_XNET_OPTION_DELETE_ADDRESS:
                                PPPD_LOG_INFO(("prefixLen:0x%x\n",
                                    xnet_resp_msg->xnet_configuration[index].payload.set_address_payload->prefixLen));
                            break;

                            default:
                                break;
                                
                        }
                    }
                    g_PPPD_Client_CallBackEntry.notifyCallback(handle,
                                                xnet_resp_msg->xnet_configuration,
                                                num_configuration,
                                                g_PPPD_Client_CallBackEntry.user_context);
                }
                

                #if 0
                /* Did not find any suitable way to */
                ret = PPPD_client_itc_send(&itc_info, &itc_msg );
                #endif
                if(ret != PPPD_STATUS_OK) 
                {
                    PPPD_LOG_ERROR(("PPPD_NETWORK_CONFIGURATION_RESP Message: PPPD_client_itc_send failed \n"));
                    PPPD_CLIENT_FREE(xnet_resp_msg->xnet_configuration);
                    PPPD_CLIENT_FREE(itc_msg.recv_msg);
                    return IPC_CLIENT_STATUS_OK;
                }
                else 
                {
                    PPPD_CLIENT_FREE(xnet_resp_msg->xnet_configuration);
                    PPPD_CLIENT_FREE(itc_msg.recv_msg);
                    PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
                }
                break;
            }
            #endif
            

		case PPPD_ASYNC_ERROR:
			{
				PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: Recieved the PPPD_ASYNC_ERROR message, code = %s \n",
							server_msg->ServerAsyncErrorMsg.interfaceName));
				PPPD_CLIENT_DeviceInterface* node;

				PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: List head = %p\n", pppClientInfo.dlist_head));

				ret = PPPD_GetNode_ifname(pppClientInfo.dlist_head,
						server_msg->ServerAsyncErrorMsg.interfaceName, &node);
				if((ret == PPPD_STATUS_FAILURE) || (node == NULL)) 
				{
					PPPD_LOG_ERROR(("PPPD_GetNode_ifname failed - could not find the connection with name = %s\n",
								server_msg->ServerAsyncErrorMsg.interfaceName));
					return IPC_CLIENT_STATUS_OK;
				}

				if(node->progress_info != NULL) {
					if(node->progress_info->ReportCB == NULL) {
						PPPD_LOG_INFO(("No ReportCB callback registered \n"));
						return IPC_CLIENT_STATUS_OK;
					}
					PPPD_LOG_INFO(("PPPD_ASYNC_ERROR: Calling Application Report Callback \n"));
					ret = node->progress_info->ReportCB(
							server_msg->ServerAsyncErrorMsg.interfaceName,
							server_msg->ServerAsyncErrorMsg.error_code,
							node->progress_info->ReportUserData);
					PPPD_LOG_INFO(("PPPD_ASYNC_ERROR: Returned from Application Report Callback \n"));
					if(!SYSTEM_STATUS_IS_OK(ret)) 
					{
						PPPD_LOG_ERROR(("Async Error callback return error code %d\n",ret));
					}
					else 
					{
						PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
					}
				}
				else {
					PPPD_LOG_INFO(("No progress callback registered \n"));
					return IPC_CLIENT_STATUS_OK;
				}
			}
			break;

		case PPPD_ASYNC_PROGRESS:
			{
				PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: Recieved the PPPD_ASYNC_PROGRESS message, state = %d \n",
					server_msg->ServerAsyncStateMsg.currentState));

				PPPD_SERVER_AsyncStateMsg stateMsg = server_msg->ServerAsyncStateMsg;
				PPPD_LOG_INFO(("progresscb add %p\n",(PPPD_ProgressCB*)stateMsg.ptprogressCb));
				PPPD_ProgressCB* ptProgressCB = (PPPD_ProgressCB*)stateMsg.ptprogressCb;

				PPPD_LOG_INFO(("PPPD_ASYNC_PROGRESS: Calling Application State Callback \n"));
				if(ptProgressCB != NULL)
				{
					if(ptProgressCB->StateCB == NULL)
					{
						PPPD_LOG_INFO(("No statecb callback registered \n"));
						return IPC_CLIENT_STATUS_OK;
					}
					PPPD_LOG_INFO(("PPPD_ASYNC_PROGRESS: Returned from Application State Callback \n"));
					ret = ptProgressCB->StateCB(stateMsg.currentState,ptProgressCB->StateUserData);

					if(!SYSTEM_STATUS_IS_OK(ret)) 
					{
						PPPD_LOG_INFO(("Async progress callback return code %d\n",ret));
					}
					else
					{
						PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
					}
				}
				else
			        {
					PPPD_LOG_INFO(("No progress callback registered \n"));
					return IPC_CLIENT_STATUS_OK;
				}
			}
			break;
	case PPPD_OPEN_ABORTED:
						{
							PPPD_LOG_INFO(("PPPD_CLIENT_ipcListner: PPPD_OPEN_ABORTED Message "));
							itc_msg.recv_msg =
								(PPPD_SERVER_OpenMsg *)PPPD_CLIENT_ALLOC(sizeof(PPPD_SERVER_OpenMsg));
							if (itc_msg.recv_msg == NULL) 
							{
								PPPD_LOG_ERROR(("PPPD_Open Message: malloc of size = %d failed",
											sizeof(PPPD_SERVER_Msg)));
			
								return IPC_CLIENT_STATUS_ERROR;
							}
							memcpy(itc_msg.recv_msg, message, sizeof(PPPD_SERVER_OpenMsg));
							ret = PPPD_client_itc_send(&itc_info, &itc_msg );
							if(ret != PPPD_STATUS_OK) 
							{
								PPPD_LOG_ERROR(("PPPD_Open Message: PPPD_client_itc_send failed ret is %x\n",ret));
								PPPD_CLIENT_FREE(itc_msg.recv_msg);
								return IPC_CLIENT_STATUS_OK;
							}
							else 
							{
								PPPD_LOG_INFO(("PPPD_client_itc_send success \n"));
							}
							break;
						}

		default:
			PPPD_LOG_ERROR(("PPPD_CLIENT_ipcListner: Received Default Event = %d\n", server_msg->ServerOpenMsg.type));
	}

	PPPD_LOG_INFO(("PPPD_CLIENT_ipcListener exit\n"));
	return IPC_CLIENT_STATUS_OK;
}
