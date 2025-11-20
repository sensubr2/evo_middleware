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

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/*@brief IRIS MPL SysInfo diag id for logs*/
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_SysInfo_IMPL_logging_id

#define DAI_MPL_SYSINFO_SEGMENT_NAME                     "MPL_SYSINFO"

#define IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT                   3

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_SysInfo_IMPL_logging_id;

/*@brief reference count to avoid multiple Init and Term from Clients*/
static uint32_t f_iris_mpl_sysinfo_init_ref_count = 0U;

/*@brief Clients Array to store listener data*/
IRIS_MPL_SYSINFO_PROP_UPDATE_LISTENER UniqueId_Clients_listener[IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT]={NULL,NULL,NULL};

/*@brief maintain ca card current status by notification received from CA EVENTS */
static uint32_t f_iris_mpl_ca_card_status = IRIS_MPL_CA_CARD_INSERTED;

/*@brief maintain count to avoid multiple register ca callback handler to MW */
static uint8_t g_uniqueid_clients_registered_count = 0;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void iris_mpl_sysinfo_ca_ClientNotify(CA_EVENT_INFO *event_info);
static void iris_mpl_sysinfo_client_clbks_reset(void);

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
    uint16_t Uid_client_idx = 0U;

   /*Initialize all clients attributes to default values*/
    for(Uid_client_idx=0; Uid_client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; Uid_client_idx++)
    {
        UniqueId_Clients_listener[Uid_client_idx] = NULL;
    }
    g_uniqueid_clients_registered_count =0;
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
                    UniqueId_Clients_listener[Uid_client_idx](E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID);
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

            *p_value = card_viewing_config.unchecked_card_id;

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
    uint16_t Uid_client_idx = 0U;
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

            for(Uid_client_idx=0; Uid_client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; Uid_client_idx++)
            {
                if ( UniqueId_Clients_listener[Uid_client_idx] == NULL )
                {
                    UniqueId_Clients_listener[Uid_client_idx]= update_listener;

                    IRIS_LOG_MIL(("Listener registered: IRIS_UNIQUE_ID clbk[%p]",
                                                UniqueId_Clients_listener[Uid_client_idx] ));
                   /*CA property values updated in ca moduel init itself. 
                     so here we calling the registered callback to further
                     retrive card unique id.
                    */
                    UniqueId_Clients_listener[Uid_client_idx](propid);
                    g_uniqueid_clients_registered_count++;
                    status = IRIS_MPL_STATUS_OK;
                    break;
                }
            }
            IRIS_CHECK_STATUS_E_SET_AB((Uid_client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT),
                                        status,IRIS_MPL_STATUS_FAILURE,
                                        "Sysinfo unique id Max client support reached..!!");
        }
        break;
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
    uint16_t Uid_client_idx = 0U;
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
            for(Uid_client_idx=0; Uid_client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT; Uid_client_idx++)
            {
                if ( UniqueId_Clients_listener[Uid_client_idx] == update_listener )
                {
                    UniqueId_Clients_listener[Uid_client_idx]= NULL;
                    g_uniqueid_clients_registered_count--;
                    IRIS_LOG_MIL(("Listener registered: IRIS_UNIQUE_ID clbk[%p]",
                                                UniqueId_Clients_listener[Uid_client_idx]));
                    status = IRIS_MPL_STATUS_OK;
                    break;
                }
            }
            IRIS_CHECK_STATUS_E_SET_AB((Uid_client_idx < IRIS_MPL_UNIQUEID_MAX_CLIENTS_SUPPORT),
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

