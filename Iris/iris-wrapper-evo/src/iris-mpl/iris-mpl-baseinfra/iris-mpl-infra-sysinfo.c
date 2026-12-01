/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-SDK
*  Task/Module Name   : IRIS-MPL
*  File Name          : iris-mpl-sysinfo.c
*  Originated         :
*  Description        :
*
******************************************************************************/

/* DAI Includes */
#include "iris-impl-types.h"
#include <string.h>
#include "type.h"

#include "apicagen.h"
#include "apicaprv.h"

#include "iris-mpl-infra-sysinfo-impl.h"
#include "iris-mpl-sysinfo.h"
#include "iris-impl-util-log.h"
#include "iris-impl-common.h"
#include "iris-mpl-data-serv-api.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/*@brief IRIS MPL SysInfo diag id for logs*/
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_SysInfo_IMPL_logging_id

#define DAI_MPL_SYSINFO_SEGMENT_NAME                     "MPL_SYSINFO"

#define IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT                   3
#define IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT                   1
/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_SysInfo_IMPL_logging_id;

/*@brief reference count to avoid multiple Init and Term from Clients*/
static uint32_t f_iris_mpl_sysinfo_init_ref_count = 0U;

/*@brief Clients Array to store listener data*/
IRIS_MPL_SYSINFO_PROP_UPDATE_LISTENER UniqueId_Clients_listener[IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT]={NULL,NULL,NULL};
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
IRIS_MPL_SYSINFO_PROP_UPDATE_LISTENER Tenantid_Clients_listener[IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT]={NULL};
static uint8_t g_tenantid_clients_registered_count = 0;
#endif
/*@brief maintain ca card current status by notification received from CA EVENTS */
static uint32_t f_iris_mpl_ca_card_status = IRIS_MPL_CA_CARD_INSERTED;

/*@brief maintain count to avoid multiple register ca callback handler to MW */
static uint8_t g_uniqueid_clients_registered_count = 0;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void iris_mpl_sysinfo_ca_ClientNotify(CA_EVENT_INFO *event_info);
static void iris_mpl_sysinfo_client_clbks_reset(void);
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
static void IRIS_MPL_TenantIdProperty_Change_Listener(char *p_tenant_id);
#endif
/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : iris_mpl_sysinfo_client_clbks_reset
 ****************************************************************************/
 /*!
 *  \brief          Set the sysnfo client attributes to default values
 *
 *  \return         void.
 *
 *****************************************************************************/
static void iris_mpl_sysinfo_client_clbks_reset(void)
{
    uint16_t client_idx = 0U;

   /*Initialize all clients attributes to default values*/
    for(client_idx=0; client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; client_idx++)
    {
        UniqueId_Clients_listener[client_idx] = NULL;
    }
    g_uniqueid_clients_registered_count =0;

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
    for(client_idx=0; client_idx < IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT; client_idx++)
    {
        Tenantid_Clients_listener[client_idx] = NULL;
    }
    g_tenantid_clients_registered_count = 0;
#endif
}

/*****************************************************************************
 *  Function Name : iris_mpl_sysinfo_ca_ClientNotify
 ****************************************************************************/
 /*!
 *  \brief          Notify ca info to clients
 *
 *  \return         void.
 *
 *****************************************************************************/
static void iris_mpl_sysinfo_ca_ClientNotify(CA_EVENT_INFO *event_info)
{
    bool        unique_id_notify_flag = false;
    uint16_t Uid_client_idx = 0U;

    IRIS_LOG_FN_ENTRY("iris_mpl_sysinfo_ca_ClientNotify");

    if(event_info != NULL)
    {
        IRIS_LOG_INFO(("CA Notifying Listener for event_type[%d]",event_info->event));

        switch(event_info->event)
        {
            case CA_EVENT_CARD_VIEWING_CONFIG:
            {
                IRIS_LOG_INFO(("CARD CONFIG card_id[%u]subscriber_id[%u]subscriber_id[%u]unchecked_card_id[%u]",
                                                                  event_info->config.viewing_config.card_id,
                                                                  event_info->config.viewing_config.subscriber_id,
                                                                  event_info->config.viewing_config.card_type,
                                                                  event_info->config.viewing_config.unchecked_card_id));
                unique_id_notify_flag = true;
            }
            break;

            case CA_EVENT_EVENT_CARD_STATUS:
            {
                IRIS_LOG_INFO(("CARD STATUS card_type[%u] card_status[%u]",
                                                                  event_info->config.card_status.card_type,
                                                                  event_info->config.card_status.card_status));

                f_iris_mpl_ca_card_status = event_info->config.card_status.card_status;

                if(event_info->config.card_status.card_status == IRIS_MPL_CA_CARD_REMOVED)
                {
                    unique_id_notify_flag = true;
                }
            }
            break;

            default:
                break;
        }

        /*send notification to the sysinfo property registered clients */
        if(unique_id_notify_flag == true)
        {
            for(Uid_client_idx=0; Uid_client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; Uid_client_idx++)
            {
                if ( UniqueId_Clients_listener[Uid_client_idx] != NULL )
                {
                    UniqueId_Clients_listener[Uid_client_idx](E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,NULL);
                }
            }
        }
    }

    IRIS_LOG_FN_EXIT(0);
}

/******************************************************************************
 *  Function Name : IRIS_MPL_SYSINFO_Init
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_SYSINFO_Init  (void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_SYSINFO_Init ");

    /*Safe check to confirm IRIS_MPL_CA is already intialised confirm reference count is zero*/
    if(f_iris_mpl_sysinfo_init_ref_count == 0U)
    {

        status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(DAI_MPL_SYSINFO_SEGMENT_NAME,
                                                                    (uint32_t)strlen(DAI_MPL_SYSINFO_SEGMENT_NAME),
                                                                    &g_IRIS_SysInfo_IMPL_logging_id);

        IRIS_CHECK_STATUS_AB(status,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                DAI_MPL_SYSINFO_SEGMENT_NAME, status);

        if(status == IRIS_IMPL_STATUS_OK)
        {
           /*Set the sysinfo client attributes to default values*/
            iris_mpl_sysinfo_client_clbks_reset();
            f_iris_mpl_sysinfo_init_ref_count++;
            IRIS_LOG_MIL(("SysInfo MPL Initialized ref_count[%d]",f_iris_mpl_sysinfo_init_ref_count));

        }
    }
    else
    {
        /*Increment Init reference count to avoid multiple Init and Term from Clients*/
        f_iris_mpl_sysinfo_init_ref_count++;
        IRIS_LOG_INFO(("Already Initialized, ref_count[%d]..!!",f_iris_mpl_sysinfo_init_ref_count));
    }

EXIT_POINT:

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_SYSINFO_Term
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_SYSINFO_Term  (void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_SYSINFO_Term ");

    if(f_iris_mpl_sysinfo_init_ref_count > 0)
    {
        /*Terminate only if Init reference count is one*/
        if(f_iris_mpl_sysinfo_init_ref_count == 1U)
        {
            if(IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_SysInfo_IMPL_logging_id))
            {
                IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment failed..!!"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
            else
            {
                /*Set the sysinfo client attributes to default values*/
                iris_mpl_sysinfo_client_clbks_reset();
                status = IRIS_IMPL_STATUS_OK;
                f_iris_mpl_sysinfo_init_ref_count = 0U;
            }
        }
        else
        {
            /*Decrement Init reference count to avoid multiple Init and Term from Clients*/
            f_iris_mpl_sysinfo_init_ref_count--;
            IRIS_LOG_INFO(("Term Pending ref_count[%d]",f_iris_mpl_sysinfo_init_ref_count));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("SysInfo MPL not initialized yet count[%d]..!!",f_iris_mpl_sysinfo_init_ref_count));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    IRIS_LOG_FN_EXIT(status);
    return status;
}


IRIS_MPL_STATUS IRIS_MPL_SYSINFO_GetPropertyUi32(E_IRIS_MPL_SYSINFO_PROPID propid,
                                                 uint32_t *p_value)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    GCA_STATUS ca_status = GCA_OK;
    CA_EVENT_INFO_CARD_VIEWING_CONFIG card_viewing_config ={0};
    CA_STB_IDENTITY_INFO ca_stb_id = {{{0},}, 0, 0, {0}};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_SYSINFO_GetPropertyUi32");

    /*Verify IRIS MPL CA is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_sysinfo_init_ref_count != 0U),status,IRIS_MPL_STATUS_NOT_READY,"Sysinfo MPL not initialized yet..!!");

    /*Verify propid is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((( propid > E_IRIS_MPL_SYSINFO_PROPID_UNDEF)&&\
                                (propid < E_IRIS_MPL_SYSINFO_PROPID_LAST)),
                                 status,IRIS_MPL_STATUS_INVALID_PARAM,"Sysinfo MPL Prop Id Invalid.!!");

    /*Check p_value pointer is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((p_value != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid p_value Pointer..!!");

    switch(propid)
    {
        /* Smart card without checksum digit*/
        case E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID:
        {
            ca_status = APIGetCardViewingConfigInfo(&card_viewing_config);
            if(GCA_OK != ca_status)
            {
                status = IRIS_MPL_STATUS_FAILURE;
                IRIS_LOG_ERROR(("Failed to Get Card Viewing ConfigInfo..!!"));
                GOTO_EXIT_LABEL;
            }

            IRIS_LOG_MIL(("PropId[%u] Smart Card Info, card_id:%u",propid,card_viewing_config.unchecked_card_id));

#ifdef ENABLE_VSTB_PROFILE
            *p_value = 700000055; //Used the Smart card for which Ads availale in the stream;
#else
            *p_value = card_viewing_config.unchecked_card_id;
#endif

            /* For subscriber_id expecting to add separate sysinfo propid to get the value like below
               *p_value = card_viewing_config.subscriber_id;
            */

            if ( f_iris_mpl_ca_card_status == IRIS_MPL_CA_CARD_REMOVED)
            {
                *p_value = 0;
                 IRIS_LOG_MIL(("CA card removed event received so card_id value set to 0"));
            }
        }
        break;

        /* Smart card with checksum digit*/
        case E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID_1:
        {
            ca_status = APIGetCardViewingConfigInfo(&card_viewing_config);
            if(GCA_OK != ca_status)
            {
                status = IRIS_MPL_STATUS_FAILURE;
                IRIS_LOG_ERROR(("Failed to Get Card Viewing ConfigInfo..!!"));
                GOTO_EXIT_LABEL;
            }

            IRIS_LOG_MIL(("PropId[%u] Smart Card Info, card_id_with_checksum:%u",propid,card_viewing_config.card_id));

#ifdef IRIS_UUID_WITH_UNCHECKED_CARD
#ifdef ENABLE_VSTB_PROFILE
            *p_value = 700000055; //Used the Smart card for which Ads availale in the stream;
#else
            *p_value = card_viewing_config.unchecked_card_id;
#endif
#else
            *p_value = card_viewing_config.card_id;
#endif /* IRIS_UUID_WITH_UNCHECKED_CARD */

            if ( f_iris_mpl_ca_card_status == IRIS_MPL_CA_CARD_REMOVED)
            {
                *p_value = 0;
                 IRIS_LOG_MIL(("CA card removed event received so card_id value set to 0"));
            }
        }
        break;

        case E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID_2:
        {
            ca_status = APICAGetSTBIdentity(&ca_stb_id);
            if(GCA_OK != ca_status)
            {
                status = IRIS_MPL_STATUS_FAILURE;
                IRIS_LOG_ERROR(("Failed to STB Identity Number..!!"));
                GOTO_EXIT_LABEL;
            }
            *p_value = ca_stb_id.stb_id;
            IRIS_LOG_MIL(("PropId:[%u] STB SerialNumber:[%u]",propid,*p_value));
        }
        break;

        default:
        {
            status =  IRIS_MPL_STATUS_NOT_IMPLEMENTED;
            IRIS_LOG_WARN(("Invalid propid [%u]",propid));
        }
            break;
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

IRIS_MPL_STATUS IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener( _in_ E_IRIS_MPL_SYSINFO_PROPID propid,
                                                       _in_ IRIS_MPL_SYSINFO_PROP_UPDATE_LISTENER update_listener)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    uint16_t client_idx = 0U;
    GCA_STATUS ca_status = GCA_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener");

    /*Verify IRIS MPL CA is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_sysinfo_init_ref_count != 0U),status,IRIS_MPL_STATUS_NOT_READY,"Sysinfo MPL  not initialized yet..!!");

    /*Verify propid is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((( propid > E_IRIS_MPL_SYSINFO_PROPID_UNDEF)&&\
                                (propid < E_IRIS_MPL_SYSINFO_PROPID_LAST)),
                                 status,IRIS_MPL_STATUS_INVALID_PARAM,"Sysinfo MPL Prop Id Invalid.!!");

    /*Protect from Invalid parameters*/
    IRIS_CHECK_STATUS_E_SET_AB((update_listener != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid Sysinfo client clbk..!!");

    /*Register the propid Listener now*/
    switch(propid)
    {
        case E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID:
        {
            if ( g_uniqueid_clients_registered_count == 0)
            {
               /*Register to get notifications from ca for unique id*/
               ca_status = APICaRegisterCallback(iris_mpl_sysinfo_ca_ClientNotify);
               IRIS_CHECK_STATUS_E_SET_AB((ca_status == GCA_OK),status,IRIS_MPL_STATUS_FAILURE,"APICaRegisterCallback failed..!!");
               IRIS_LOG_MIL(("CA EVENT Listener registered to MW CA module[%p]",iris_mpl_sysinfo_ca_ClientNotify));
            }

            for(client_idx=0; client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; client_idx++)
            {
                if ( UniqueId_Clients_listener[client_idx] == NULL )
                {
                    UniqueId_Clients_listener[client_idx]= update_listener;

                    IRIS_LOG_MIL(("Listener registered: IRIS_UNIQUE_ID clbk[%p]",
                                                UniqueId_Clients_listener[client_idx] ));
                   /*CA property values updated in ca moduel init itself. 
                     so here we calling the registered callback to further
                     retrive card unique id.
                    */
                    UniqueId_Clients_listener[client_idx](propid,NULL);
                    g_uniqueid_clients_registered_count++;
                    status = IRIS_MPL_STATUS_OK;
                    break;
                }
            }
            IRIS_CHECK_STATUS_E_SET_AB((client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT),
                                        status,IRIS_MPL_STATUS_FAILURE,
                                        "Sysinfo unique id Max client support reached..!!");
        }
        break;
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
        case E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID:
        {
            for(client_idx=0; client_idx < IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT; client_idx++)
            {
                if ( Tenantid_Clients_listener[client_idx] == NULL )
                {
                    Tenantid_Clients_listener[client_idx]= update_listener;

                    IRIS_LOG_MIL(("Listener registered: TENANTID clbk[%p]",
                                                Tenantid_Clients_listener[client_idx] ));
                    status = IRIS_MPL_STATUS_OK;
                    /*Register after callback is updated*/
                    if(g_tenantid_clients_registered_count == 0)
                    {
                        IRIS_MPL_DATA_RegisterTenantIdChangeListener(IRIS_MPL_TenantIdProperty_Change_Listener);
                    }
                    g_tenantid_clients_registered_count++;
                    break;
                }
            }
            IRIS_CHECK_STATUS_E_SET_AB((client_idx < IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT),
                                        status,IRIS_MPL_STATUS_FAILURE,
                                        "Sysinfo unique id Max client support reached..!!");
        }
        break;
#endif
        default:
        {
            status =  IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_WARN(("Invalid propid [%u]",propid));
        }
        break;
    }

EXIT_POINT:

    IRIS_LOG_FN_EXIT(status);
    return status;
}

IRIS_MPL_STATUS IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(
                            _in_ E_IRIS_MPL_SYSINFO_PROPID propid,
                            _in_ IRIS_MPL_SYSINFO_PROP_UPDATE_LISTENER update_listener)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    uint16_t client_idx = 0U;
    GCA_STATUS ca_status = GCA_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener");

    IRIS_LOG_INFO(("Unregister propid[%u]",propid));

    /*Verify IRIS MPL CA is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_sysinfo_init_ref_count != 0U),status,IRIS_MPL_STATUS_NOT_READY,"Sysinfo MPL  not initialized yet..!!");

    /*Verify propid is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((( propid > E_IRIS_MPL_SYSINFO_PROPID_UNDEF)&&\
                                (propid < E_IRIS_MPL_SYSINFO_PROPID_LAST)),
                                 status,IRIS_MPL_STATUS_INVALID_PARAM,"Sysinfo MPL Prop Id Invalid.!!");

    /*Verify Listener is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((update_listener != NULL), status,IRIS_MPL_STATUS_INVALID_PARAM," Invalid Sysinfo update_listener .!!");

    switch(propid)
    {
        case E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID:
        {
            for(client_idx=0; client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; client_idx++)
            {
                if ( UniqueId_Clients_listener[client_idx] == update_listener )
                {
                    IRIS_LOG_MIL(("Listener Unregistered: IRIS_UNIQUE_ID clbk[%p]",
                                                UniqueId_Clients_listener[client_idx]));
                    UniqueId_Clients_listener[client_idx]= NULL;
                    g_uniqueid_clients_registered_count--;
                    status = IRIS_MPL_STATUS_OK;
                    break;
                }
            }
            IRIS_CHECK_STATUS_E_SET_AB((client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT),
                                        status,IRIS_MPL_STATUS_FAILURE,
                                        "Sysinfo unique id given listener not registered !!");

            if ( g_uniqueid_clients_registered_count == 0)
            {
                /*Un register the notifications callback from ca*/
                ca_status = APICaUnRegisterCallback(iris_mpl_sysinfo_ca_ClientNotify);
                IRIS_CHECK_STATUS_E_SET_AB((ca_status == GCA_OK),status,IRIS_MPL_STATUS_FAILURE,"APICaUnRegisterCallback failed..!!");
                IRIS_LOG_MIL(("CA EVENT Listener unregistered with MW CA module[%p]",iris_mpl_sysinfo_ca_ClientNotify));
            }

        }
        break;
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
        case E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID:
        {
            for(client_idx=0; client_idx < IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT; client_idx++)
            {
                if ( Tenantid_Clients_listener[client_idx] == update_listener )
                {
                    IRIS_LOG_MIL(("Listener Unregistered: IRIS_TENANT_ID clbk[%p]",
                                                Tenantid_Clients_listener[client_idx]));
                    Tenantid_Clients_listener[client_idx]= NULL;
                    status = IRIS_MPL_STATUS_OK;
                    g_tenantid_clients_registered_count--;
                    break;
                }
            }
            IRIS_CHECK_STATUS_E_SET_AB((client_idx < IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT),
                                        status,IRIS_MPL_STATUS_FAILURE,
                                        "Sysinfo Tenant id given listener not registered !!");

            if(g_tenantid_clients_registered_count == 0)
            {
                IRIS_MPL_DATA_UnRegisterTenantIdChangeListener(IRIS_MPL_TenantIdProperty_Change_Listener);
            }
        }
        break;
#endif
        default:
        {
            status =  IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_WARN(("Invalid propid [%u]",propid));
        }
        break;
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *!
 *  \brief       IRIS-SDK calls this interface to get the value of a sysinfo
 *               property of type string with given PropertyId.
 *
 *  \param[in]   propid  - PropertyId to retrieve the value
 *  \param[out]  p_prop_str - valid tenant string if status is IRIS_MPL_STATUS is OK
 *  \param[out]  p_prop_str_buf_len - valid tenant string length if status is IRIS_MPL_STATUS is OK 
                 otherwise 0 ll be copied
 *
 *  \return      IRIS_MPL_STATUS_OK if value retrieved successfully
 *               IRIS_MPL_STATUS_INVALID_PARAM if any of param not valid
 *               IRIS_MPL_STATUS_NIT_NOT_FOUND - if NIT not received but tenantid is queried
 *               IRIS_MPL_STATUS_TENANT_NOT_FOUND_IN_NIT - if NIT received but no tenantid signaled in linkage desc
 *               IRIS_MPL_STATUS_FAILURE for any other errors
 *
 ******************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROPID propid,
                                                   char *p_prop_str,
                                                   uint32_t *p_prop_str_buf_len)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
    IRIS_IMPL_STATUS impl_status = IRIS_IMPL_STATUS_OK;
#endif
    IRIS_LOG_FN_ENTRY("IRIS_MPL_SYSINFO_GetPropertyString");

    /*Verify propid is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((( propid > E_IRIS_MPL_SYSINFO_PROPID_UNDEF)&&\
                                (propid < E_IRIS_MPL_SYSINFO_PROPID_LAST)),
                                 status,IRIS_MPL_STATUS_INVALID_PARAM,"Sysinfo MPL Prop Id Invalid.!!");


    switch(propid)
    {
        case E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID:
        {
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
            /*Check p_prop_str pointer is valid*/
            IRIS_CHECK_STATUS_E_SET_AB((p_prop_str != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid p_prop_str Pointer..!!");
            IRIS_CHECK_STATUS_E_SET_AB((p_prop_str_buf_len != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid p_prop_str_buf_len Pointer..!!");

            impl_status = IRIS_IMPL_GetTenantID(p_prop_str);
            if(impl_status!= IRIS_IMPL_STATUS_OK)
            {
                *p_prop_str_buf_len = 0;
                if(impl_status == IRIS_IMPL_STATUS_NIT_NOTFOUND)
                {
                    status = IRIS_MPL_STATUS_NIT_NOT_FOUND;
                }
                else if(impl_status == IRIS_IMPL_STATUS_TENANT_NOT_FOUND_IN_NIT)
                {
                    status = IRIS_MPL_STATUS_TENANT_NOT_FOUND_IN_NIT;
                }
                else
                {
                    status = IRIS_MPL_STATUS_FAILURE;
                }
            }
            else
            {
                *p_prop_str_buf_len = strlen(p_prop_str);
            }
#else
            status =  IRIS_MPL_STATUS_NOT_IMPLEMENTED;
#endif
        }
        break;
        case E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID:
        {
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
            /*Check p_prop_str pointer is valid*/
            IRIS_CHECK_STATUS_E_SET_AB((p_prop_str != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid  Pointer..!!");
            IRIS_CHECK_STATUS_E_SET_AB((p_prop_str_buf_len != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid buffer lenght ..!!");

            impl_status = IRIS_IMPL_GetEndPointURL(p_prop_str);
            if(impl_status!= IRIS_IMPL_STATUS_OK)
            {
                *p_prop_str_buf_len = 0;
                status = IRIS_MPL_STATUS_FAILURE;
            }
            else
            {
                *p_prop_str_buf_len = strlen(p_prop_str);
            }
#else
            status =  IRIS_MPL_STATUS_NOT_IMPLEMENTED;
#endif /* ENABLE_IRIS_MPL_IP_SUPPORT */
        }
        break;

        case E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_USER_AGENT_ID:
        {
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
            /*Check p_prop_str pointer is valid*/
            IRIS_CHECK_STATUS_E_SET_AB((p_prop_str != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid  Pointer..!!");
            IRIS_CHECK_STATUS_E_SET_AB((p_prop_str_buf_len != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid buffer lenght ..!!");

            impl_status = IRIS_IMPL_GetUserAgentID(p_prop_str);
            if(impl_status!= IRIS_IMPL_STATUS_OK)
            {
                *p_prop_str_buf_len = 0;
                status = IRIS_MPL_STATUS_FAILURE;
            }
            else
            {
                *p_prop_str_buf_len = strlen(p_prop_str);
            }
#else
            status =  IRIS_MPL_STATUS_NOT_IMPLEMENTED;
#endif /* ENABLE_IRIS_MPL_IP_SUPPORT */
        }
        break;

        default:
        {
            status =  IRIS_MPL_STATUS_NOT_IMPLEMENTED;
            IRIS_LOG_WARN(("Invalid propid [%u]",propid));
        }
            break;
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
/*Notified to registered listenrs when Tenantid Changes*/
static void IRIS_MPL_TenantIdProperty_Change_Listener(char *p_tenant_id)
{
    uint32_t client_idx;
    for(client_idx=0; client_idx < IRIS_MPL_TENANTID_MAX_CLIENTS_SUPPORT; client_idx++)
    {
        if ( Tenantid_Clients_listener[client_idx] != NULL )
        {
            Tenantid_Clients_listener[client_idx](E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,(void *)p_tenant_id);
        }
    }
}
#endif

