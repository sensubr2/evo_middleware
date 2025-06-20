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
#include "rnc2caGetID.h"
#include "adptr_mngr.h"
#include "rnc_mt.h"
#include "rnc_err.h"
#include "rnc_utils.h"

typedef struct RNC_2_VGC_TAG
{
    MSGSRC_CONTEXT                  *context;
    VGC_API_Handle                  card_handle;
    bool                            is_card_present;
    uint32_t                        ID;
}RNC_2_VGC_CARD_ID;

static RNC_2_VGC_CARD_ID *this = NULL;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static VGC_API_STATUS rnc4vgc_CardIdClientNotify(VGC_API_Handle obj_handle);
static void rnc_GetCardIdCb(void *data, size_t len);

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

    this = NULL;
    this = (RNC_2_VGC_CARD_ID*)RNC_UTILS_Alloc( sizeof(RNC_2_VGC_CARD_ID) );
    E_AB_SET(NULL!=this,status,RNC_MSG_STATUS_FAILURE);
    memset( this, 0, sizeof(RNC_2_VGC_CARD_ID) );
    this->context = context;

    status = VGC_API_Init(); E_AB(status);
    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_CreateObject");
    status = VGC_API_ViewingCard_CreateObject( &this->card_handle );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_CreateObject",status);
    E_AB(status);
    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_SetClientNotify");
    status = VGC_API_ViewingCard_SetClientNotify( this->card_handle,
                                                (VGC_API_ClientNotify*)rnc4vgc_CardIdClientNotify );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_SetClientNotify",status);
    E_AB(status);
    (void)rnc4vgc_CardIdClientNotify( this->card_handle );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&this );
    }
    LOG_F_ENDED(status);
    return status;
}

static RNC_MSG_STAT rnc_2_vgc_GetCardId_Term(void)
{
    RNC_MSG_STAT    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetCardId_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_SetClientNotify");
    stat = VGC_API_ViewingCard_SetClientNotify( this->card_handle, NULL );
    EXT_API_RET_WARN("VGC_API","VGC_API_ViewingCard_SetClientNotify",stat);

    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_DestroyObject");
    stat = VGC_API_ViewingCard_DestroyObject( this->card_handle );
    EXT_API_RET_WARN("VGC_API","VGC_API_ViewingCard_DestroyObject",stat);

    (void)VGC_API_Term();
    RNC_UTILS_CheckFreeSetNull( (void**)&this );
    return stat;
}

/*===========================================================================*/
static VGC_API_STATUS rnc4vgc_CardIdClientNotify( VGC_API_Handle obj_handle )
{
    VGC_API_STATUS  stat = VGC_API_STATUS_OK;
    DVB_CARD_INFO   card_info;
    DIAG_DECLARE_FUNCTION("rnc4vgc_CardIdClientNotify");

    memset( &card_info, 0, sizeof(DVB_CARD_INFO) );
    card_info.obj_handle = obj_handle;
    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_GetStatus");
    stat = VGC_API_ViewingCard_GetStatus( obj_handle, &card_info.card_status, &card_info.card_type );
    EXT_API_RET_WARN("VGC_API","VGC_API_ViewingCard_GetStatus",stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("card_status:%d", card_info.card_status));

    if( IS_OK(stat) )
    {
        if( VGC_API_CARD_STATUS_READY == card_info.card_status )
        {
            CALL_EXT_API("VGC_API","VGC_API_ViewingCard_GetId");
            stat = VGC_API_ViewingCard_GetId( obj_handle, &card_info.card_id, &card_info.id_check_digit );
            EXT_API_RET_WARN("VGC_API","VGC_API_ViewingCard_GetId",stat);
            E_AB(stat);
        }
        (void)RNC_MT_CallByVal( rnc_GetCardIdCb, (const void*)&card_info, sizeof(DVB_CARD_INFO) );
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    return stat;
}

/*===========================================================================*/
static void rnc_GetCardIdCb(void *data, size_t len)
{
    DVB_CARD_INFO   *card_info = ((DVB_CARD_INFO*)data);
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("rnc_GetCardIdCb");

    E_AB_CND(sizeof(DVB_CARD_INFO)==len);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. current_ID:%u[0x%08X] new_ID:%u[0x%08X]",
                                        this->ID, this->ID,
                                        card_info->card_id, card_info->card_id));

    if( this->is_card_present &&
            ( ( VGC_API_CARD_STATUS_READY != card_info->card_status ) ||
              ( card_info->card_id != this->ID ) )
      )
    {
        this->ID = card_info->card_id;
        this->is_card_present = ( VGC_API_CARD_STATUS_READY == card_info->card_status );

        nfy.type = E_RNC_ADPTR_NFY_TYPE_CARD_ID_CLOSE_FILTERING;
        nfy.val = (RNC_ADPTR_NFY_VAL)this->ID;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Need CloseFiltering"));
        RNC_ADPTR_MNGR_Notify( this->context, nfy );
    }
    if( VGC_API_CARD_STATUS_READY == card_info->card_status )
    {
        this->ID = card_info->card_id;
        this->is_card_present = true;
        nfy.type = E_RNC_ADPTR_NFY_TYPE_CARD_ID_OPEN_FILTERING;
        nfy.val = (RNC_ADPTR_NFY_VAL)this->ID;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Need OpenFiltering. Card ID:%u[0x%08X]", this->ID, this->ID));
        RNC_ADPTR_MNGR_Notify( this->context, nfy );
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_VIEWING_CARD_ID_Imp(void)
{
    static RNC_2_CA_GET_ID_Imp cardIdImp;

    cardIdImp._init = rnc_2_vgc_GetCardId_Init;
    cardIdImp._term = rnc_2_vgc_GetCardId_Term;
    return &cardIdImp;
}
