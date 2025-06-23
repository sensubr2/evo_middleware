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
/* Added to resolve: warning: implicit declaration of function ‘RNC_ADPTR_MNGR_Notify’*/
#include "adptr_mngr.h"

#include "apicagen.h"
#include "apicaprv.h"
/* Added to resolve: warning: implicit declaration of function ‘memset_s’*/
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Different filtering mode types */
typedef enum RNC_TMS_FILTERING_MODE_TAG
{
    E_RNC_TMS_FILTERING_MODE_TYPE_NONE,
    E_RNC_TMS_FILTERING_MODE_TYPE_SUBSCRIBER_ID,
    E_RNC_TMS_FILTERING_MODE_TYPE_SMART_CARD_ID,
    E_RNC_TMS_FILTERING_MODE_TYPE_LAST
}RNC_TMS_FILTERING_MODE_TYPE;
/* END_IRIS_DATA_TMS_PAM */

typedef struct RNC_2_VGC_TAG
{
    MSGSRC_CONTEXT                  *context;
    VGC_API_Handle                  card_handle;
    bool                            is_uniqeue_filtering_on;
    uint32_t                        ID;
}RNC_2_VGC_SUBSCRIBER_ID;

static RNC_2_VGC_SUBSCRIBER_ID *this = NULL;
static bool        smart_card_access = 0u;

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Init(MSGSRC_CONTEXT *context);
static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Term(void);
static void rnc_GetSubscriberId(void *data, size_t len);
static void rnc_OpenIdFiltering(void *data, size_t len);
static void rnc_CloseIdFiltering(void *data, size_t len);
static void rnc4vgc_CardClientNotify(CA_EVENT_INFO *event_info);

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Init(MSGSRC_CONTEXT *context)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    GCA_STATUS          ca_status = GCA_OK;
    CA_EVENT_INFO_CARD_INFO card_info;
    CA_EVENT_INFO_CARD_VIEWING_CONFIG card_viewing_config;

    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetSubscriberId_Init");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    this = NULL;
    this = (RNC_2_VGC_SUBSCRIBER_ID*)RNC_UTILS_Alloc( sizeof(RNC_2_VGC_SUBSCRIBER_ID) );
    E_AB_SET(NULL!=this,status,RNC_MSG_STATUS_FAILURE);

    if(OK !=(memset_s(this, sizeof(RNC_2_VGC_SUBSCRIBER_ID), 0, sizeof(RNC_2_VGC_SUBSCRIBER_ID))))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("memset_s() is failing while resetting subscriber ID Info"));
    }
    this->context = context;

    smart_card_access = RNC_UTILS_GetSmartCardAccessEnableStatus( );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Smart Card Access Enabled Status is[%u]", smart_card_access));

    /* Registring CASM call back, if retrieving subscriber id value from smart card
     * Otherwise read subscriber_id value from rnc.cfg */
    if (smart_card_access)
    {
        ca_status = APICaRegisterCallback(rnc4vgc_CardClientNotify);
        E_AB(ca_status);

        /* If verifier may initialise before rnc component and give card notification. In such case, rnc may miss the notification.
         * So retrieving subscriber id based on card paired status and then doing the filtering part*/
        ca_status = APIGetCardInfo(&card_info);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Smart Card Info, Card Paired Status[%u]", card_info.card_paired));
        if((ca_status == GCA_OK) && (card_info.card_paired == TRUE))
        {
            ca_status = APIGetCardViewingConfigInfo(&card_viewing_config);
            E_AB(ca_status);

            DIAG_LOG_INFO(g_rnc_diag_handle, ("Smart Card Info, Card Subscriber ID[%u]", card_viewing_config.subscriber_id));

            status =RNC_MT_CallByVal( rnc_GetSubscriberId, (const void*)(&card_viewing_config), sizeof(CA_EVENT_INFO_CARD_VIEWING_CONFIG)); E_AB(status);
        }
    }
    else
    {
        /* If smart card access is false, hence we are reading subscirber value from config*/
        status = RNC_MT_CallByVal( rnc_GetSubscriberId, (const void*)NULL, (size_t)0 );E_AB(status);
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&this );
    }
    LOG_F_ENDED(status);
    return status;
}

static RNC_MSG_STAT rnc_2_vgc_GetSubscriberId_Term(void)
{
    GCA_STATUS      ca_status = GCA_OK;
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("rnc_2_vgc_GetSubscriberId_Term");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    if (smart_card_access)
    {
        ca_status = APICaUnRegisterCallback(rnc4vgc_CardClientNotify);
        E_AB(ca_status);
    }

    smart_card_access = 0u;

    RNC_UTILS_CheckFreeSetNull( (void**)&this );

E_AB_EXIT_LABEL /* special macro for "no warn" */

    LOG_F_ENDED(status);

    return status;
}

/*===========================================================================*/
static void rnc_GetSubscriberId(void *data, size_t len)
{
    uint32_t value = 0u;
    CA_EVENT_INFO_CARD_VIEWING_CONFIG *card_viewing_info = NULL;

    DIAG_DECLARE_FUNCTION("rnc_GetSubscriberId");

    if (smart_card_access)
    {
        card_viewing_info = ((CA_EVENT_INFO_CARD_VIEWING_CONFIG*)data);
        if (NULL == card_viewing_info)
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle,("card_viewing_info is NULL"));
        }
        else
        {
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Retreives subscriber id based on filtering mode */
            switch(RNC_UTILS_GetTMSFilteringMode())
            {
                case E_RNC_TMS_FILTERING_MODE_TYPE_SMART_CARD_ID:
                    value = card_viewing_info->unchecked_card_id;
                    break;

                case E_RNC_TMS_FILTERING_MODE_TYPE_SUBSCRIBER_ID:
                default:
                    value = card_viewing_info->subscriber_id;
                    break;
            }
/* END_IRIS_DATA_TMS_PAM */
        }
    }
    else
    {
        value = RNC_UTILS_GetSubscriberIDValuefromConfig();
        DIAG_LOG_INFO(g_rnc_diag_handle, ("SUBSCRIBER_ID:%u[0x%08X]", value, value));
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

    return;
}

/*
 * Notification triggered by casm (API registered in APICaRegisterCallback) 
 * Doing filtering only for CA_EVENT_CARD_INFO
 * CA_EVENT_CARD_INFO: Notification received for card_authorised, card_paired status change
 */
static void rnc4vgc_CardClientNotify(CA_EVENT_INFO *event_info)
{

    DIAG_DECLARE_FUNCTION("rnc4vgc_CardClientNotify");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("rnc4vgc_CardClientNotify"));

    if(event_info != NULL)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("event_info->event=%d",event_info->event));

        switch(event_info->event)
        {
            /* case CA_EVENT_CARD_VIEWING_CONFIG: Notification received for card_id, subscriber_id and card_type changes*/
            case CA_EVENT_CARD_VIEWING_CONFIG:
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Received CA_EVENT_CARD_VIEWING_CONFIG notification, card_id[%u] subscriber_id[%u] card_type[%u] unchecked_card_id[%u]"
                                                                        , event_info->config.viewing_config.card_id
                                                                        , event_info->config.viewing_config.subscriber_id
                                                                        , event_info->config.viewing_config.card_type
                                                                        , event_info->config.viewing_config.unchecked_card_id));
                break;
            case CA_EVENT_CARD_CONFIG:
                break;
            /* case CA_EVENT_CARD_INFO: Notification received for card_authorised, card_paired status change*/
            case CA_EVENT_CARD_INFO:
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Received CA_EVENT_CARD_INFO notification, card_authorised[%u] card_paired[%u]"
                                                                        , event_info->config.card_info.card_authorised
                                                                        , event_info->config.card_info.card_paired));

                break;
            case CA_EVENT_PERSONAL_BIT_MODIFIED:
                break;
            case CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE:
                break;
            case CA_EVENT_EVENT_CARD_STATUS:
                break;
            default:
                break;
        }
        if (CA_EVENT_CARD_VIEWING_CONFIG == event_info->event )
        {
            DIAG_LOG_MIL(g_rnc_diag_handle,("RNC_MT_CallByVal => rnc_GetSubscriberId"));
            (void)RNC_MT_CallByVal( rnc_GetSubscriberId, (const void*)(&event_info->config.viewing_config), sizeof(CA_EVENT_INFO_CARD_VIEWING_CONFIG) );
        }
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("Ignoring CA Event Notification[%u]",event_info->event));
        }
    }
}

/*===========================================================================*/
static void rnc_CloseIdFiltering(void *data, size_t len)
{
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("rnc_CloseIdFiltering");

    nfy.type = E_RNC_ADPTR_NFY_TYPE_SUBSCRIBER_ID_CLOSE_FILTERING;
    nfy.val = (RNC_ADPTR_NFY_VAL)this->ID;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Need CloseFiltering"));
    RNC_ADPTR_MNGR_Notify( this->context, nfy );

    return;
}

/*===========================================================================*/
static void rnc_OpenIdFiltering(void *data, size_t len)
{
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("rnc_OpenIdFiltering");

    nfy.type = E_RNC_ADPTR_NFY_TYPE_SUBSCRIBER_ID_OPEN_FILTERING;
    nfy.val = (RNC_ADPTR_NFY_VAL)this->ID;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Need OpenFiltering. SUBSCRIBER_ID:%u[0x%08X]", this->ID, this->ID));
    RNC_ADPTR_MNGR_Notify( this->context, nfy );
}
/*===========================================================================*/


const RNC_2_CA_GET_ID_Imp* _RNC_2_VGC_GET_SUBSCRIBER_ID_Imp(void)
{
    static RNC_2_CA_GET_ID_Imp cardIdImp;

    cardIdImp._init = rnc_2_vgc_GetSubscriberId_Init;
    cardIdImp._term = rnc_2_vgc_GetSubscriberId_Term;
    return &cardIdImp;
}
