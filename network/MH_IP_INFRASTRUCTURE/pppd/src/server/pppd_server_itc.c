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
 * pppd itc
 * This file API definations related to ITC on server side.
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

#include <systemitc_api.h>
#include <pppd_messages.h>
#include <pppd_memman.h>
#include <pppd_log.h>
#include <pppd_itc.h>
#include <pppd_server.h>

/******************************************************************************************/
/**  @brief PPPD_server_itc_init function
  *
  *  This function does the initailization of ITC on server side
  *
  *  @param[in] itc_in			a pointer to PPPD_itc_info structure
  *  @param[out] 			itc handle
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_server_itc_init(PPPD_itc_info* itc_in )
{
	SYSTEM_STATUS   lret = PPPD_STATUS_FAILURE;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(itc_in == NULL) 
	{
		PPPD_LOG_ERROR(("itc_in is NULL \n"));
		return lret;
	}

	lret = SYSTEMITC_API_Init();
	if(lret != SYSTEMITC_OK) 
	{
		PPPD_LOG_ERROR(("SYSTEMITC_API_Init failed \n"));
		return lret;
	}
	PPPD_LOG_INFO(("SYSTEMITC_API_Init Success \n"));

	itc_in->itc_handle = PPPD_SERVER_ALLOC(sizeof(SYSTEMITC_API_QUEUE));

	if(itc_in->itc_handle == NULL) 
	{
		PPPD_LOG_ERROR(("Malloc failed for ITC Handle \n"));
		if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
		{
			PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
		}
		else 
		{
			PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
		}
		return PPPD_STATUS_FAILURE;
	}

	lret = SYSTEMITC_API_CreateEventQueue(itc_in->itc_handle);
	if (lret == SYSTEMITC_OK) 
	{
		PPPD_LOG_INFO(("SYSTEMITC_API_CreateEventQueue success.. ITC Queue Index = %p \n",itc_in->itc_handle));
		lret = SYSTEMITC_API_GetFileDescriptor(itc_in->itc_handle, &itc_in->itcFd);

		if (lret != SYSTEMITC_OK)
		{
			PPPD_LOG_ERROR(("ITC GetFileDescriptor fails"));
			if(SYSTEMITC_API_DeleteEventQueue(itc_in->itc_handle) != SYSTEMITC_OK) 
			{
				PPPD_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("SYSTEMITC_API_DeleteEventQueue success \n"));
			}
		}
		else
		{ 
			PPPD_LOG_INFO(("ITC GetFileDescriptor success"));
			return PPPD_STATUS_OK;
		}
	}
	if (lret != SYSTEMITC_OK) 
	{
		PPPD_SERVER_FREE(itc_in->itc_handle);
		if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
		{
			PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
		}
		else 
		{
			PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
		}

		return PPPD_STATUS_FAILURE;
	}
	/* to satisfy compiler */
	return PPPD_STATUS_OK;
	
}
/******************************************************************************************/
/**  @brief PPPD_server_itc_send function
  *
  *  This function does the sending of messages across ITC on server side
  *
  *  @param[in]  itc_in			a pointer to PPPD_itc_info structure
  *  @param[in]  itc_msg		a pointer to itc message
  *
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
inline SYSTEM_STATUS PPPD_server_itc_send(PPPD_itc_info* itc_in, PPPD_ITCMsg* itc_msg )
{
	SYSTEM_STATUS   lret = PPPD_STATUS_FAILURE;

	PPPD_LOG_FN_ENTRY(( __FUNCTION__));

	if((itc_in == NULL) || (itc_msg == NULL)) 
	{
		PPPD_LOG_ERROR(("itc_in = %p, itc_msg = %p \n",itc_in, itc_msg));
		return lret;
	}

	PPPD_LOG_INFO(("Message sent to itc handle = %p, msg_id = %d \n",itc_in->itc_handle, itc_msg->msg_id));
	lret = SYSTEMITC_API_PostEvent(itc_in->itc_handle,
			1, itc_msg,	sizeof(PPPD_ITCMsg));
	if (lret != SYSTEMITC_OK) 
	{
		PPPD_LOG_ERROR(("SYSTEMITC_API_PostEvent failed for handle = %p\n", itc_in->itc_handle));
	}
	else 
	{
		PPPD_LOG_INFO(("SYSTEMITC_API_PostEvent success for handle = %p\n", itc_in->itc_handle));
		lret = PPPD_STATUS_OK;
	}
	PPPD_LOG_FN_EXIT(lret);
	return lret;
}

/******************************************************************************************/
/**  @brief PPPD_server_itc_receive function
  *
  *  This function does the receiving of messages across ITC on server side
  *
  *  @param[in]  itc_in			a pointer to PPPD_itc_info structure
  *  @param[in]  itc_msg		a pointer to itc message
  *  @param[in]	 msg_size		message length
  *  @param[in]	 timeout		timeout value
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

inline SYSTEM_STATUS PPPD_server_itc_receive(PPPD_itc_info* itc_in, 
		PPPD_ITCMsg* itc_msg, uint32_t msg_size, int32_t timeout )
{
	SYSTEM_STATUS   lret = PPPD_STATUS_FAILURE;
	uint32_t        levent;

	PPPD_LOG_FN_ENTRY(( __FUNCTION__));

	if((itc_in == NULL) || (itc_msg == NULL)) 
	{
		PPPD_LOG_ERROR(("itc_in = %p, itc_msg = %p \n",itc_in, itc_msg));
		return lret;
	}
	PPPD_LOG_INFO((" Message to be recvd from itc handle = %p, timeout = %d, \
				msg_size = %d \n",itc_in->itc_handle, timeout, msg_size));
	lret = SYSTEMITC_API_PendEvent(itc_in->itc_handle, timeout);
	if (lret == SYSTEMITC_TIMEOUT) 
	{
		PPPD_LOG_ERROR(("Message not recieved :Timeout happened \n"));
		return PPPD_STATUS_FAILURE;
	}
	else if(lret == SYSTEMITC_OK)
	{
		PPPD_LOG_INFO(("Message received... Now to read data \n"));
	}
	else
	{
		PPPD_LOG_ERROR(("SYSTEMITC_API_PendEvent failed = %d\n",lret));
		return PPPD_STATUS_FAILURE;
	}

	uint32_t lsize = msg_size;
	lret = SYSTEMITC_API_ReadEvent(itc_in->itc_handle,
			&levent, itc_msg, &lsize);
	if((lret != SYSTEMITC_OK) || (lsize != msg_size)) 
	{
		PPPD_LOG_ERROR(("SYSTEMITC_API_ReadEvent failed or less data read, \
					lret = %d, OK = %d lsize = %d \n", lret, SYSTEMITC_OK, lsize));
		lret = PPPD_STATUS_FAILURE;
	}
	else 
	{
		PPPD_LOG_INFO(("SYSTEMITC_API_ReadEvent sucess;Data received = %d, \
					msg_id = %d \n",lsize, itc_msg->msg_id));
		lret = PPPD_STATUS_OK;
	}
	return lret;
}
/******************************************************************************************/
/**  @brief PPPD_server_itc_destroy function
  *
  *  This function does the termination of ITC on server side
  *
  *  @param[in]  itc_in		a pointer to PPPD_itc_info structure
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

SYSTEM_STATUS PPPD_server_itc_destroy(PPPD_itc_info* itc_in )
{
	PPPD_LOG_FN_ENTRY(( __FUNCTION__));

	if(itc_in == NULL) 
	{
		PPPD_LOG_ERROR(("itc_in is NULL \n"));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_LOG_INFO(("itc handle %p to destroy\n",itc_in->itc_handle));
	if(SYSTEMITC_API_DeleteEventQueue(itc_in->itc_handle) != SYSTEMITC_OK) 
	{
		PPPD_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("SYSTEMITC_API_DeleteEventQueue success \n"));
	}
	PPPD_SERVER_FREE(itc_in->itc_handle);

	if(SYSTEMITC_API_Term() != SYSTEMITC_OK) 
	{
		PPPD_LOG_ERROR(("SYSTEMITC_API_Term failed \n"));
	}
	else 
	{
		PPPD_LOG_INFO(("SYSTEMITC_API_Term success \n"));
	}

	PPPD_LOG_FN_EXIT(PPPD_STATUS_OK);
	return PPPD_STATUS_OK;
}
