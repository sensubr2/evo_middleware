

/*Local include files*/
#include "rnc_msg.h"
#include "src_adpt_common.h"
#include "rnc2caGetID.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global Variables
 ****************************************************************************/
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Init(MSGSRC_CONTEXT *context);
static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Term(void);

/*****************************************************************************
 Function definitions
 ****************************************************************************/
 
static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Init(MSGSRC_CONTEXT *context)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    return status;
}

static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Term(void)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    return status;
}

const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_SUBSCRIBER_ID_Imp(void)
{
    static RNC_2_CA_GET_ID_Imp cardIdImp;

    cardIdImp._init = rnc_2_vgc_GetSubscriberId_Init;
    cardIdImp._term = rnc_2_vgc_GetSubscriberId_Term;

    return &cardIdImp;
}


