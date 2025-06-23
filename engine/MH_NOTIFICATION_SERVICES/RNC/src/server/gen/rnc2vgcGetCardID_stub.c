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

/*System include files*/

/*Local include files*/
#include "rnc_msg.h"
#include "rnc_utils.h"
#include "src_adpt_common.h"
#include "rnc2caGetID.h"

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/

static RNC_MSG_STAT rnc_2_vgc_GetCardId_Init(MSGSRC_CONTEXT *context);
static RNC_MSG_STAT rnc_2_vgc_GetCardId_Term(void);
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
static RNC_MSG_STAT rnc_2_vgc_GetCardId_Init(MSGSRC_CONTEXT *context)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetCardId_Init");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    LOG_F_ENDED(status);
    return status;
}

static RNC_MSG_STAT rnc_2_vgc_GetCardId_Term(void)
{
    RNC_MSG_STAT    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetCardId_Term");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));


    return stat;
}

const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_VIEWING_CARD_ID_Imp(void)
{
    static RNC_2_CA_GET_ID_Imp cardIdImp;

    cardIdImp._init = rnc_2_vgc_GetCardId_Init;
    cardIdImp._term = rnc_2_vgc_GetCardId_Term;
    return &cardIdImp;
}
