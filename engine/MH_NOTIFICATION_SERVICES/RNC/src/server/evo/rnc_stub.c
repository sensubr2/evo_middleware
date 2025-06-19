/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include "rnc_stub.h"
#include "rnc_msg_common.h"
#include "rnc_msg.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_mt.h"
#include "rnc_utils.h"

#include "rnc_network_mngr.h"

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
RNC_MSG_STAT RNC_IPC_SERVER_Init(void)
{
#if 0
    SYSTEM_STATUS           status  = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_IPC_SERVER_Init");

E_EXIT:
    LOG_F_ENDED(status);
	return status;
#else
	return RNC_MSG_STATUS_OK;
#endif
}

/*=========================================================================*/
RNC_MSG_STAT RNC_IPC_SERVER_Term(void)
{
#if 0
    SYSTEM_STATUS status  = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_IPC_SERVER_Term");

E_AB_EXIT_LABEL
    return RNC_MSG_STATUS_OK;
#else
    return RNC_MSG_STATUS_OK;
#endif
}
/*=========================================================================*/

RNC_MSG_STAT RNC_NETWORK_MNGR_Init(RNC_NETWORK_MNGR_LISTENER_CB cb, uint16_t udpInternalPort)
{
    return RNC_MSG_STATUS_OK;
}

RNC_MSG_STAT RNC_NETWORK_MNGR_Term(void)
{
    return RNC_MSG_STATUS_OK;
}

