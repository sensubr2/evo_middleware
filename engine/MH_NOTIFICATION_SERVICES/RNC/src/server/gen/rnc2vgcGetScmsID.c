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
#include "vgc_hlp.h"

typedef struct RNC_2_VGC_TAG
{
    MSGSRC_CONTEXT                  *context;
    VGC_API_Handle                  card_handle;
    VGC_API_Handle                  handle;
    bool                            is_uniqeue_filtering_on;
    uint32_t                        ID;
}RNC_2_VGC_SCMS_ID;

static RNC_2_VGC_SCMS_ID *this = NULL;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static VGC_API_STATUS rnc4vgc_ScmsIdClientNotify(VGC_API_Handle obj_handle);
static VGC_API_STATUS rnc4vgc_CardClientNotify(VGC_API_Handle obj_handle);
static void rnc_GetScmsId(void *data, size_t len);
static void rnc_CloseIdFiltering(void *data, size_t len);
static void rnc_OpenIdFiltering(void *data, size_t len);

static RNC_MSG_STAT rnc_2_vgc_GetScmsId_Init(MSGSRC_CONTEXT *context);
static RNC_MSG_STAT rnc_2_vgc_GetScmsId_Term(void);
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
static RNC_MSG_STAT rnc_2_vgc_GetScmsId_Init(MSGSRC_CONTEXT *context)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetScmsId_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    this = NULL;
    this = (RNC_2_VGC_SCMS_ID*)RNC_UTILS_Alloc( sizeof(RNC_2_VGC_SCMS_ID) );
    E_AB_SET(NULL!=this,status,RNC_MSG_STATUS_FAILURE);
    memset( this, 0, sizeof(RNC_2_VGC_SCMS_ID) );
    this->context = context;

    status = VGC_API_Init(); E_AB(status);
    status = VGC_HLP_Init(); E_AB(status);

    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_CreateObject");
    status = VGC_API_ViewingCard_CreateObject( &this->card_handle );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_CreateObject",status);
    E_AB(status);
    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_SetClientNotify");
    status = VGC_API_ViewingCard_SetClientNotify( this->card_handle,
                                                (VGC_API_ClientNotify*)rnc4vgc_CardClientNotify );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_SetClientNotify",status);
    E_AB(status);

    CALL_EXT_API("VGC_API","VGC_API_SubscriberConfig_CreateObject");
    status = VGC_API_SubscriberConfig_CreateObject( &this->handle );
    EXT_API_RET("VGC_API","VGC_API_SubscriberConfig_CreateObject",status);
    E_AB(status);
    CALL_EXT_API("VGC_API","VGC_API_SubscriberConfig_SetClientNotify");
    status = VGC_API_SubscriberConfig_SetClientNotify ( this->handle,
                                                (VGC_API_ClientNotify*)rnc4vgc_ScmsIdClientNotify );
    EXT_API_RET("VGC_API","VGC_API_SubscriberConfig_SetClientNotify ",status);
    E_AB(status);
    status = RNC_MT_CallByVal( rnc_GetScmsId, (const void*)NULL, (size_t)0 ); E_AB( status );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&this );
    }
    LOG_F_ENDED(status);
    return status;
}

static RNC_MSG_STAT rnc_2_vgc_GetScmsId_Term(void)
{
    RNC_MSG_STAT    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetScmsId_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    CALL_EXT_API("VGC_API","VGC_API_SubscriberConfig_SetClientNotify");
    stat = VGC_API_SubscriberConfig_SetClientNotify( this->handle, NULL );
    EXT_API_RET("VGC_API","VGC_API_SubscriberConfig_SetClientNotify",stat);

    CALL_EXT_API("VGC_API","VGC_API_SubscriberConfig_DestroyObject");
    stat = VGC_API_SubscriberConfig_DestroyObject( this->handle );
    EXT_API_RET("VGC_API","VGC_API_SubscriberConfig_DestroyObject",stat);

    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_SetClientNotify");
    stat = VGC_API_ViewingCard_SetClientNotify( this->card_handle, NULL );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_SetClientNotify",stat);

    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_DestroyObject");
    stat = VGC_API_ViewingCard_DestroyObject( this->card_handle );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_DestroyObject",stat);

    (void)VGC_HLP_Term();
    (void)VGC_API_Term();
    RNC_UTILS_CheckFreeSetNull( (void**)&this );
    return stat;
}

/*===========================================================================*/
static VGC_API_STATUS rnc4vgc_ScmsIdClientNotify( VGC_API_Handle obj_handle )
{
    VGC_API_STATUS  stat = VGC_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc4vgc_ScmsIdClientNotify");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    obj_handle = obj_handle; /* no warn. */
    stat = RNC_MT_CallByVal( rnc_GetScmsId, (const void*)NULL, (size_t)0 ); E_AB( stat );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return stat;
}

/*===========================================================================*/
static VGC_API_STATUS rnc4vgc_CardClientNotify( VGC_API_Handle obj_handle )
{
    VGC_API_STATUS  stat = VGC_API_STATUS_OK;
    DVB_CARD_INFO   card_info;
    DIAG_DECLARE_FUNCTION("rnc4vgc_CardClientNotify");

    memset( &card_info, 0, sizeof(DVB_CARD_INFO) );
    card_info.obj_handle = obj_handle;
    CALL_EXT_API("VGC_API","VGC_API_ViewingCard_GetStatus");
    stat = VGC_API_ViewingCard_GetStatus( obj_handle, &card_info.card_status, &card_info.card_type );
    EXT_API_RET("VGC_API","VGC_API_ViewingCard_GetStatus",stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("card_status:%d", card_info.card_status));

    if( IS_OK(stat) )
    {
        if( ( VGC_API_CARD_STATUS_READY != card_info.card_status ) &&
            ( true == this->is_uniqeue_filtering_on ) )
        {
            this->is_uniqeue_filtering_on = false;
            this->ID = 0u;
            (void)RNC_MT_CallByVal( rnc_CloseIdFiltering, (const void*)NULL, (size_t)0 );
        }
    }

/* E_AB_EXIT_LABEL */ /* special macro for "no warn" */
/*    LOG_F_ENDED(stat); */
    return stat;
}

/*===========================================================================*/
static void rnc_GetScmsId(void *data, size_t len)
{
    VGC_API_STATUS  stat = VGC_API_STATUS_OK;
    uint32_t        value = 0u;
    DIAG_DECLARE_FUNCTION("rnc_GetScmsId");

    CALL_EXT_API("VGC_API","VGC_HLP_GetSubscriberProperty");
    stat = VGC_HLP_GetSubscriberProperty( VGC_HLP_USER_PROPERTY_SCMS_ID, &value );
    EXT_API_RET_INFO("VGC_API","VGC_HLP_GetSubscriberProperty",stat);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("SCMS_ID:%u[0x%08X]", value, value));
    if( !IS_OK(stat) )
    {
        value = 0u; /* all errors eq. CARD MISSING */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("SCMS_ID:%u[0x%08X]", value, value));
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("new_ID:%u[0x%08X] current_ID:%u[0x%08X]",
                                       value, value, this->ID, this->ID));

    if( value != this->ID )
    {
        this->is_uniqeue_filtering_on = ( 0u != value );
        if( 0 != this->ID )
        {
            this->ID = 0u;
            rnc_CloseIdFiltering( NULL, (size_t)0 );
        }
        if( true == this->is_uniqeue_filtering_on )
        {
            this->ID = value;
            rnc_OpenIdFiltering( NULL, (size_t)0 );
        }
    }

/* E_AB_EXIT_LABEL */ /* special macro for "no warn" */
    return;
}

/*===========================================================================*/
static void rnc_CloseIdFiltering(void *data, size_t len)
{
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("rnc_CloseIdFiltering");

    nfy.type = E_RNC_ADPTR_NFY_TYPE_SCMS_ID_CLOSE_FILTERING;
    nfy.val = (RNC_ADPTR_NFY_VAL)this->ID;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Need CloseFiltering"));
    RNC_ADPTR_MNGR_Notify( this->context, nfy );

/* E_AB_EXIT_LABEL */ /* special macro for "no warn" */
    return;
}

/*===========================================================================*/
static void rnc_OpenIdFiltering(void *data, size_t len)
{
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("rnc_OpenIdFiltering");

    nfy.type = E_RNC_ADPTR_NFY_TYPE_SCMS_ID_OPEN_FILTERING;
    nfy.val = (RNC_ADPTR_NFY_VAL)this->ID;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Need OpenFiltering. SCMS_ID:%u[0x%08X]", this->ID, this->ID));
    RNC_ADPTR_MNGR_Notify( this->context, nfy );
}

const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_SCMS_ID_Imp(void)
{
    static RNC_2_CA_GET_ID_Imp cardIdImp;

    cardIdImp._init = rnc_2_vgc_GetScmsId_Init;
    cardIdImp._term = rnc_2_vgc_GetScmsId_Term;
    return &cardIdImp;
}
