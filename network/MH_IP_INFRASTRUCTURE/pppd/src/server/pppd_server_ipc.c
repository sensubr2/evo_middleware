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
 * pppd server ipc
 * This file API definations related to IPC on server side.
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
#include <pppd_messages.h>
#include <pppd_log.h>
#include <pppd_memman.h>


/** @brief  Poiner PPPD Server context structure */
static PPPD_SERVER_Info *pServerInfo_g = NULL;
static PPPD_itc_info* itc_info = NULL;

static
SYSTEM_STATUS PPPD_SERVER_ipc_msg_received(
							IPC_ConnectionHandle ConnectionHandle,
							IPC_MessageId MsgId,
							uint8_t* Message,
						    uint16_t MessageLen);
/******************************************************************************************/
/**  @brief PPPD_srv_ipc_EventListener function
  *
  *  This is the callback function on server side for IPC events
  *
  *  @param[in]  event			IPC event
  *  @param[in]  interfaceName		 pointer to interface name
  *  @param[in]  connectionHandle	Ipc connection Hanle
  *  @param[in]  IPC_ClientVersion	IPC event and client version
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
static
SYSTEM_STATUS PPPD_srv_ipc_EventListener(
							IPC_SERVER_ControlEvent event,
                            uint8_t *interfaceName,
                            IPC_ClientVersion clientVersion,
                            IPC_ConnectionHandle connectionHandle)
{
      PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(pServerInfo_g == NULL)
	{
		PPPD_LOG_ERROR(("Attempt to create connection before PPPD_State_Start"));
		return IPC_SERVER_STATUS_ERROR;
	}
	if (pServerInfo_g->ePPPD_State != PPPD_State_Start)
	{
		PPPD_LOG_ERROR(("Attempt to create connection before PPPD_State_Start"));
		return IPC_SERVER_STATUS_ERROR;
	}
	switch(event)
	{

		case IPC_SERVER_ControlEventConnectionCreated:
		case IPC_SERVER_ControlEventConnectionDestroyed:

			if(event == IPC_SERVER_ControlEventConnectionCreated) {
				PPPD_LOG_INFO(("connection created with the interface \
				%s handle %d\n", interfaceName,connectionHandle));
			}
			else if(event == IPC_SERVER_ControlEventConnectionDestroyed) {
			PPPD_LOG_INFO(("connection destroyed with the interface \
				%s handle %d\n", interfaceName,connectionHandle));
			}

			/*TODO close the ipc connection clean up the server*/
			PPPD_CLIENT_Msg* client_msg = PPPD_SERVER_ALLOC(sizeof(PPPD_CLIENT_Msg));
			if (client_msg == NULL)
			{
				PPPD_LOG_ERROR(("malloc of size %d failed",
									sizeof(PPPD_CLIENT_Msg)));
				return IPC_SERVER_STATUS_ERROR;
			}
			client_msg->ClientIpcEventMsg.type = PPPD_IPC_EVENT;
			client_msg->ClientIpcEventMsg.eventType = event;

			client_msg->ClientIpcEventMsg.ipcConnHandle =  connectionHandle;
			strcpy(client_msg->ClientIpcEventMsg.ifName, (char*) interfaceName);

			PPPD_ITCMsg itc_msg;
			SYSTEM_STATUS lret;

			itc_msg.recv_msg = client_msg;
			itc_msg.msg_id = 0;
			itc_msg.msg_len = sizeof(PPPD_CLIENT_Msg);
			/*take connecgtion handle from the list */
			itc_msg.ConnHandle = 0;
			PPPD_LOG_INFO((" itc_info->itc_handle %p\n", itc_info->itc_handle));
			lret = PPPD_server_itc_send(itc_info, &itc_msg );
			if ( lret != PPPD_STATUS_OK )
			{
				PPPD_LOG_ERROR(("MESSAGE SENT OVER ITC FAILED"));
			}
			else
			{
				PPPD_LOG_INFO(("MESSAGE SENT OVER ITC PASSED"));
			}
			break;

		case IPC_SERVER_ControlEventUNDEF:
			PPPD_LOG_INFO(("IPC IPC_SERVER_ControlEventUNDEF event recieved \n"));
			break;

		case IPC_SERVER_ControlEventLastValue:
			PPPD_LOG_INFO(("IPC IPC_SERVER_ControlEventLastValue event recieved \n"));
			break;

		default :
			PPPD_LOG_ERROR(("IPC unknown event recieved \n"));
			break;
	}
	return IPC_SERVER_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_ipc_msg_received function
  *
  *  This function does the handling of IPC message received on server side
  *
  *  @param[in] ConnectionHandle 	Ipc connection Hanle, MessageId, pointer to the message and message length
  *  @param[in] MsgId			Message Id
  *  @param[in] Message			pointer to the message
  *  @param[in] MessageLen		length of the message
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
static SYSTEM_STATUS PPPD_SERVER_ipc_msg_received(
            IPC_ConnectionHandle ConnectionHandle,
            IPC_MessageId MsgId,
            uint8_t* Message,
            uint16_t MessageLen)
{

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(MessageLen != sizeof(PPPD_CLIENT_Msg) )
	{
		PPPD_LOG_ERROR(("message received error rsize=%d Asize = %d",
				MessageLen,sizeof(PPPD_CLIENT_Msg)));
			return PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_INFO(("  message received size=%d\n",MessageLen));
	{
	PPPD_CLIENT_Msg* ipc_msg;
	ipc_msg = (PPPD_CLIENT_Msg *)Message;
	PPPD_LOG_INFO(("type =%d,msgId %d connHandle=%d\n",
				ipc_msg->ClientOpenMsg.type, MsgId, ConnectionHandle));
	}

	PPPD_ITCMsg itc_msg;
	itc_msg.recv_msg =
		(PPPD_CLIENT_Msg *)PPPD_SERVER_ALLOC(sizeof(PPPD_CLIENT_Msg));
	if (itc_msg.recv_msg == NULL)
	{
		PPPD_LOG_ERROR(("malloc of size %d failed ",
					sizeof(PPPD_CLIENT_Msg)));
		return PPPD_STATUS_NO_MEMORY;
	}
	itc_msg.msg_id = MsgId;
	itc_msg.msg_len = MessageLen;
	itc_msg.ConnHandle = ConnectionHandle;

	memcpy( itc_msg.recv_msg, Message, MessageLen );
	PPPD_LOG_INFO(("itc_info->itc_handle= %p, msg id = %d, msg len = %d \n", \
				itc_info->itc_handle, itc_msg.msg_id, itc_msg.msg_len));

	SYSTEM_STATUS   lret;

	lret = PPPD_server_itc_send(itc_info, &itc_msg );
	if( lret != PPPD_STATUS_OK)
	{
		PPPD_LOG_ERROR(("MESSAGE SENT OVER ITC FAILS"));
		lret = PPPD_STATUS_FAILURE ;
	}
	else
	{
		PPPD_LOG_INFO(("MESSAGE SENT OVER ITC PASSED"));
		lret = PPPD_STATUS_OK;
	}
	return lret;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_ipc_init function
  *
  *  This function does the initialisation of IPC on server side
  *
  *  @param[in]  pServerInfo	a pointer to an PPPD_SERVER_Info structure
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

SYSTEM_STATUS PPPD_SERVER_ipc_init(PPPD_SERVER_Info *pServerInfo)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));

    SYSTEM_STATUS           lret;
	PPPD_SERVER_ipc_info* ipc_in = &pServerInfo->ipc_info;
	PPPD_itc_info* itc_in = &pServerInfo->itc_info;

    lret = SSM_API_Init();
    if (lret != SSM_STATUS_OK)
    {
        PPPD_LOG_ERROR(("can not initialize SSM API" ));
        return PPPD_STATUS_FAILURE;
    }
    PPPD_LOG_INFO(("initialized SSM API" ));

    lret = IPC_SERVER_Init();
    if (lret != IPC_SERVER_STATUS_OK)
    {
        PPPD_LOG_ERROR(("IPC_SERVER_Init fails "));
	SSM_API_Term();
	return PPPD_STATUS_FAILURE;
    }
    PPPD_LOG_INFO(("IPC_SERVER_Init passed "));

    PPPD_LOG_INFO(("component name %s\n",PPPD_NAME));
    lret = IPC_SERVER_Create(
			(uint8_t*) PPPD_NAME,
                1,
                &PPPD_srv_ipc_EventListener,
                &ipc_in->srv_addr,
                &ipc_in->srv_ipc_handle );

    if (lret != IPC_SERVER_STATUS_OK)
    {
        PPPD_LOG_ERROR(("can not create IPC server"));
	IPC_SERVER_Term();
	SSM_API_Term();
	return PPPD_STATUS_FAILURE;
    }

	PPPD_LOG_INFO(("created IPC server addr %s",ipc_in->srv_addr.localAddress));
    PPPD_LOG_INFO(("Adding interface name %s\n",IPC_INTERFACE_NAME));

    lret = IPC_SERVER_AddInterface(
		    ipc_in->srv_ipc_handle,
			(uint8_t*) IPC_INTERFACE_NAME,
		    &PPPD_SERVER_ipc_msg_received);

    if (lret == IPC_SERVER_STATUS_OK)
    {
	PPPD_LOG_INFO((".Adding interface name %s passed.\n",IPC_INTERFACE_NAME));

	/* Create IPC address to store into SSM database */
	lret = SSM_API_ComponentRecord_Create(
		    &ipc_in->comp_record_hdl,
				(uint8_t*) PPPD_NAME,
		    &ipc_in->srv_addr);
    }
	else 
	{
		PPPD_LOG_INFO(("Adding interface name %s Failed.\n",IPC_INTERFACE_NAME));
	}
   /* check for status ok or not */	
    if(!SYSTEM_STATUS_IS_OK(lret))	
    {
   	PPPD_LOG_ERROR(("Adding interface name %s or component create failed ",IPC_INTERFACE_NAME));

	IPC_SERVER_Terminate(ipc_in->srv_ipc_handle);
	IPC_SERVER_Term();
	SSM_API_Term();
	return PPPD_STATUS_FAILURE;
    }

    /* Commit and store IPC address into SSM database */
    lret = SSM_API_ComponentRecord_Update(ipc_in->comp_record_hdl);
    if(lret == SSM_STATUS_OK)
    {
        PPPD_LOG_INFO(("created component record into SSM database"));
	itc_info = itc_in;
		pServerInfo_g = pServerInfo;
	return PPPD_STATUS_OK;
    }
    PPPD_LOG_ERROR(("can not commit component record into SSM database"));

    IPC_SERVER_Terminate(ipc_in->srv_ipc_handle);
    IPC_SERVER_Term();
    SSM_API_Term();

    return PPPD_STATUS_FAILURE;
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_ipc_send function
  *
  *  This function does the sending of IPC message server side
  *
  *  @param[in] connection_handle 	Ipc connection Hanle, MessageId, pointer to the message and message length
  *  @param[in] id			IPC_MessageId
  *  @param[in] msg			a pointer to the PPPD_SERVER_Msg structure
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

SYSTEM_STATUS PPPD_SERVER_ipc_send(IPC_ConnectionHandle connection_handle, IPC_MessageId id,
						 PPPD_SERVER_Msg* msg )
{
    SYSTEM_STATUS lret = PPPD_STATUS_FAILURE;
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO(("msg size %d\n",sizeof(PPPD_SERVER_Msg)));
    lret = IPC_SERVER_Send(
                connection_handle,
                id,
                (uint8_t *)msg,
                (uint16_t)sizeof(PPPD_SERVER_Msg));

    if (lret != IPC_SERVER_STATUS_OK)
    {
        PPPD_LOG_ERROR(("can not send request\n"));
        lret = PPPD_STATUS_FAILURE;
    }
    else
    {
	PPPD_LOG_INFO(("return success"));
        lret = PPPD_STATUS_OK;
    }

    return lret;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_ipc_destroy function
  *
  *  This function does the termination of IPC connection on server side
  *
  *  @param[in]  ipchandle		IPC connection handle
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

SYSTEM_STATUS PPPD_SERVER_ipc_destroy( IPC_ConnectionHandle ipchandle )
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
	SYSTEM_STATUS lret;
	lret = IPC_SERVER_Terminate(ipchandle);
	if(lret != IPC_SERVER_STATUS_OK)
	{
            PPPD_LOG_ERROR(("can not destroy ipc connection\n"));
	    lret = PPPD_STATUS_FAILURE;
        }
        else
        {
            PPPD_LOG_INFO(("destroyed ipc connection\n"));
            lret = PPPD_STATUS_OK;
        }

    return lret;
}


