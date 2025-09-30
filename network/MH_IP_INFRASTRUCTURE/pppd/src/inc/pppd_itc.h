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
 * This file contains internel structurs and API's related to itc for pppd server and pppd client.
 *  
 * @author Karim sayed 
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author Dinesh M. Bhoyar	
 * @version	1.1.0 
 * @date 21/10/1008
 */

#ifndef PPPD_ITC_H_
#define PPPD_ITC_H_

#include <ipc_common.h>

/*!< @brief Union holds Servers ITC Message */
typedef struct PPPD_SERVER_ITCMsgTag{
	void* recv_msg;                    /*!< @brief Message which can be sent internally to Client */
	uint32_t msg_len;                  /*!< @brief Message length*/
	IPC_MessageId	msg_id;            /*!< @brief Message Identification*/
	IPC_ConnectionHandle ConnHandle;   /*!< @brief IPC Connection handle*/
}PPPD_ITCMsg;


typedef struct PPPD_SERVER_itc_infoTag{
	SYSTEMITC_API_QUEUE* itc_handle;   /*!< @brief ITC handle for thread communication */
	int itcFd;                         /*!< @brief ITC file descriptors for communicaiton */
}PPPD_itc_info;	
#if PPPD_CLIENT
/*! @brief PPPD_itc_init initializes ITC for PPPD Client .
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_itc_init(PPPD_itc_info* itc_in );

/*! @brief PPPD_client_itc_send send message from PPPD server to PPPD client . 
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_itc_send(PPPD_itc_info* itc_in, PPPD_ITCMsg* itc_msg );

/*! @brief PPPD_client_itc_receive receives message from PPPD server to PPPD client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_itc_receive( PPPD_itc_info* itc_in, PPPD_ITCMsg* itc_msg, uint32_t msg_size, int32_t timeout );
/*! @brief PPPD_client_itc_destroy Destroy ITC for PPPD Client .
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_itc_destroy(PPPD_itc_info* itc_in );
#elif PPPD_SERVER
/*! @brief PPPD_itc_init initializes ITC for PPPD Server .
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_itc_init(PPPD_itc_info* itc_in );

/*! @brief PPPD_server_itc_send send message from PPPD server to PPPD server . 
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_itc_send(PPPD_itc_info* itc_in, PPPD_ITCMsg* itc_msg );

/*! @brief PPPD_server_itc_receive receives message from PPPD server to PPPD server.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_itc_receive( PPPD_itc_info* itc_in, PPPD_ITCMsg* itc_msg, uint32_t msg_size, int32_t timeout );
/*! @brief PPPD_server_itc_destroy Destroy ITC for PPPD Server .
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_itc_destroy(PPPD_itc_info* itc_in );
#endif

#endif

/* ICD RULE - must have final whitespace at end of header (and source files) */
