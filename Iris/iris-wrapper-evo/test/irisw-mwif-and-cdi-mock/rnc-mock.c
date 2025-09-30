/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/test
*  File Name           : dai-mw-rnc-mock.c
*  Author              :
*  Originated          :
*  Description         : EVO MW Remote Notification Services releated Mock interface.
*
******************************************************************************/

/* ======================================================================== */
/*                            INCLUDES                                      */
/* ======================================================================== */

#ifdef ENABLE_NOTIFICATION_SERVICES
#include "type.h"
#include "apitype.h"

/*Remote Notification Services Includes*/
#include "rnc_msg.h"
#include "rnc_cfg.h"

/*CA Includes*/
#include "apicagen.h"
#include "apicaprv.h"

#include "dai-sdk-mpl-common.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define DAI_RNC_MOCK_LISTENER_HANDLE    ((RNC_MSG_EVENT_LISTENER_H)20)

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
extern ULONG ENGAPIVideoguardGetSubscriberId (void);
extern STATUS ENGAPIVideoguardGetSmartCardNumber(_out_ ULONG* card_id);

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : RNC_MSG_Init
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_Init (void)
{
    return RNC_MSG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_MSG_Term
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_Term (void)
{
    return RNC_MSG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_CFG_Init
 *****************************************************************************/
RNC_CFG_STAT RNC_CFG_Init (void)
{
    return RNC_CFG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_CFG_Term
 *****************************************************************************/
RNC_CFG_STAT RNC_CFG_Term(void)
{
    return RNC_CFG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_CFG_Signal
 *****************************************************************************/
RNC_CFG_STAT RNC_CFG_Signal(RNC_CFG_SIGNAL cfgSignal)
{
    return RNC_CFG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_MSG_RegisterEventListener
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
                                            RNC_MSG_EVENT_LISTENER_CB cb,
                                            uintptr_t prv_data,
                                            RNC_MSG_EVENT_LISTENER_H *listener_h)
{
    *listener_h = DAI_RNC_MOCK_LISTENER_HANDLE;

    return RNC_MSG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_MSG_UnregisterEventListener
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
    return RNC_MSG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_MSG_GetBodySize
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size)
{
    return RNC_MSG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_MSG_CopyBodyToBuf
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_CopyBodyToBuf (RNC_MSG_H msg_h, int *size, uint8_t *buffer)
{
    return RNC_MSG_STATUS_OK;
}

/******************************************************************************
 *  Function Name : RNC_MSG_FreeHandle
 *****************************************************************************/
RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h)
{
    return RNC_MSG_STATUS_OK;
}

#endif /*ENABLE_NOTIFICATION_SERVICES*/

