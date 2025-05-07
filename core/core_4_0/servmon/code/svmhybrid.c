/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : SVM
*  File Name        : svmhybrid.c
*  Author           : Thangarasu/Hemanth M
*  Originated       :
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.112  $$Author:   thangarasuk  $$Date:   Mar 19 2015 15:01:42  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicontext.h"

/* Intermodule includes*/
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dvb.h"
#include "svmdiags.h"
#include "coredbg.h"
#include "coresock.h"
#include "netutils.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "hdwrctrl.h"
#include "nwf_prod.h"
#include "context.h"
#include "null_cons_desc.h"
#include "svmhybrid.h"

/* function prototypes */

extern STATUS CLIENT_GetDefaultFETypeBasedOnConnectionType(_in_ SOURCE_CONNECTION_TYPE source_connection, _out_ FRONTEND_TYPE* front_end_source);

static FRONTEND_TYPE f_hybrid_service_front_end_source = INVALID_FRONTEND;

typedef struct null_cons_desc_registered_info
{
    /*
     * Incase of multiple delivery in hybrid mode, null consumer can be created in both delivery front ends.
     * Hence to store both null consumer descriptor informaiton, this is made as array.
     * [0] -> Primary front end descripor
     * [1] -> Secondary front end descripor
     */
    DELIVERY_DESC null_cons_desc_list[MAX_MULTIPLE_DELIVERY_FRONT_END_TYPES];

    /*
     * If multiple delivery is registered, primary front end needs to be configured
     * Primary front end shall be preferred for
     *  1. SI collection in hybrid mode.
     * If primary front end is not locked, alternate front shall be used for the same.
     */
    FRONTEND_TYPE primary_front_end;
}NULL_CONS_DESC_REGISTERED_INFO;

static NULL_CONS_DESC_REGISTERED_INFO f_registered_null_cons_desc_info;

/*******************************************************************************
 *
 *  Function Name : ResetNULLConsDescList
 *  Description   : Reset null cosumer desc list
 *  Parameters    : frontend_type - primary front end (if multi frontends are enabled )
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ResetNULLConsDescList(FRONTEND_TYPE frontend_type)
{
    PRODUCER_DEV_TYPE prod_type;
    UBYTE front_end_count, count = 0;
    ULONG front_end_types[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {0};

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ResetNULLConsDescList", "frontend_type = %d", frontend_type));

    /* reset the null cons descriptors */
    memset(&f_registered_null_cons_desc_info, 0, sizeof(f_registered_null_cons_desc_info));

    /* Set primary front end */
    SetRegisteredNULLConsDescPrimaryFrontEnd(frontend_type);

    prod_type = ConvertAPIFETypeToCoreFEType(frontend_type);
    if(prod_type != PDT_UNSPECIFIED)
    {
        f_registered_null_cons_desc_info.null_cons_desc_list[0].tag = GetDeliveryDescTagFromProdType(prod_type);
    }

    /* Set secondary front end tag */
    if(APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &front_end_count) == OK)
    {
        for (count = 0; count < front_end_count; count++)
        {
            if (front_end_types[count] != frontend_type)
            {
                prod_type = ConvertAPIFETypeToCoreFEType(front_end_types[count]);
                f_registered_null_cons_desc_info.null_cons_desc_list[1].tag = GetDeliveryDescTagFromProdType(prod_type);
                break;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : InitFrontEndForNullCons
 *  Description   : Init null cosumer desc list
 *  Parameters    : frontend_type - primary front end (if multi frontends are enabled )
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void InitFrontEndForNullCons(void)
{
    FRONTEND_TYPE frontend_type = INVALID_FRONTEND;

    if(CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_SI, &frontend_type) == OK)
    {
        ResetNULLConsDescList(frontend_type);
    }
}

/*******************************************************************************
 *
 *  Function Name : InitFrontEndForHybridService
 *  Description   : Initializig the FrontEnd source for HybridService from Client Config(if defined)
 *  Parameters    : Void
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void InitFrontEndForHybridService(void)
{
    FRONTEND_TYPE frontend_type = INVALID_FRONTEND;

    if(CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_HYBRID_SERVICE, &frontend_type) == OK)
    {
        SetFrontEndForHybridService(frontend_type);
    }
}

/*******************************************************************************
 *
 *  Function Name : SetFrontEndForHybridService
 *  Description   : Setting front end type for hybrid service
 *                  1. Whenever primary instance is not locked,
 *                     hybrid service shall move to secondary instance and this front shall be updated
 *                  2. Whenvevr front ends are changed, this shall be reset to primary front end
 *  Parameters    : front_end_type
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void SetFrontEndForHybridService(FRONTEND_TYPE front_end_type)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetFrontEndForHybridService",
        "frontend_type is set to %d",
        front_end_type));

    f_hybrid_service_front_end_source = front_end_type;
}

/*******************************************************************************
 *
 *  Function Name : GetFrontEndForHybridService
 *  Description   : Getting front end type for hybrid service
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : FRONTEND_TYPE
 *
 ******************************************************************************/
FRONTEND_TYPE GetFrontEndForHybridService(void)
{
    return f_hybrid_service_front_end_source;
}

/*******************************************************************************
 *
 *  Function Name : SetRegisteredNULLConsDescPrimaryFrontEnd
 *  Description   : Set primary front end in null consumer desc list
 *                  Default value is SAT.
 *                  This value shall be configured from configuration.
 *  Parameters    : front_end_type
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void SetRegisteredNULLConsDescPrimaryFrontEnd(FRONTEND_TYPE front_end_type)
{
    f_registered_null_cons_desc_info.primary_front_end = front_end_type;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRegisteredNULLConsDescPrimaryFrontEnd",
        "frontend_type is set to %d",
        front_end_type));
}

/*******************************************************************************
 *
 *  Function Name : GetRegisteredNULLConsDescPrimaryFrontEnd
 *  Description   : Get primary front end in null consumer desc list
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
FRONTEND_TYPE GetRegisteredNULLConsDescPrimaryFrontEnd(void)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRegisteredNULLConsDescPrimaryFrontEnd",
        "frontend_type is %d",
        f_registered_null_cons_desc_info.primary_front_end));

    return f_registered_null_cons_desc_info.primary_front_end;
}

/*******************************************************************************
 *
 *  Function Name : ResetNullConsFrontEndInfo
 *  Description   : Reset null consumer front end  info will be reset with default client config value
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
STATUS ResetNullConsFrontEndInfo(void)
{
    STATUS ret_status = OK;
    FRONTEND_TYPE frontend_type = INVALID_FRONTEND;
    UBYTE num_of_frontend_types = 0;

    /* Since front end is changes, it is expected to get new null cons desc from APP
     * and initialise the list
     */
    if(IsMultiFrontEndEnabled())
    {
       ret_status = CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_SI, &frontend_type);
    }
    else
    {
       ret_status = GetFrontendTypes(&frontend_type, &num_of_frontend_types);
    }

    if(ret_status == OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ResetNullConsFrontEndInfo",
            "FRONT_END_CONNECTION_TYPE_SI: frontend_type[%d] %d",
            frontend_type));

        ResetNULLConsDescList(frontend_type);
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : ResetHybridServiceFrontEndInfo
 *  Description   : Hybrid service front end info will be reset with default client config value
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
STATUS ResetHybridServiceFrontEndInfo(void)
{
    STATUS ret_status = OK;
    FRONTEND_TYPE frontend_type = INVALID_FRONTEND;
    UBYTE num_of_frontend_types = 0;

    if(IsMultiFrontEndEnabled())
    {
        ret_status = CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_HYBRID_SERVICE, &frontend_type);
    }
    else
    {
        ret_status = GetFrontendTypes(&frontend_type, &num_of_frontend_types);
    }

    if(ret_status == OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ResetHybridServiceFrontEndInfo",
            "FRONT_END_CONNECTION_TYPE_SI: frontend_type[%d] %d",
            frontend_type));

        SetFrontEndForHybridService(frontend_type);
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateRegisteredNULLConsDesc
 *  Description   : Update null consumer desc list
 *  Parameters    : Null consumer list, update_null_cons_desc flag
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
STATUS UpdateRegisteredNULLConsDesc(DELIVERY_DESC *delivery_desc, BOOLEAN update_null_cons_desc)
{
    UBYTE indx = 0;
    STATUS ret_status = NOT_OK;

    if(NULL != delivery_desc)
    {
        for(indx = 0; indx<MAX_MULTIPLE_DELIVERY_FRONT_END_TYPES; indx++)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRegisteredNULLConsDesc",
                "Tag [%d]= 0x%x; input = 0x%x",indx,f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag,delivery_desc->tag));

            if(delivery_desc->tag == f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag)
            {
                memcpy(&f_registered_null_cons_desc_info.null_cons_desc_list[indx],
                        delivery_desc, sizeof(DELIVERY_DESC));

                if (TRUE == update_null_cons_desc)
                {
                    UpdateNULLConsumerDescriptor(delivery_desc);
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRegisteredNULLConsDesc",
                        "updated to null consumer descriptor"));
                }
                ret_status = OK;
                break;
            }
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetNULLConsumerDescbyTag
 *  Description   : Get null consumer desc based on Tag
 *  Parameters    : del_desc
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetNULLConsumerDescbyTag(DELIVERY_DESC *del_desc)
{
    UBYTE indx = 0;
    STATUS ret_status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNULLConsumerDescbyTag",
        "del_desc.tag = 0x%x", del_desc->tag));

    for(indx = 0; indx<MAX_MULTIPLE_DELIVERY_FRONT_END_TYPES; indx++)
    {
        if(del_desc->tag  == f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag)
        {
            memcpy(del_desc, &f_registered_null_cons_desc_info.null_cons_desc_list[indx], sizeof(DELIVERY_DESC));

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNULLConsumerDescbyTag",
                "del_desc.tag = 0x%x copied", del_desc->tag));

            ret_status = OK;
            break;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetNULLConsumerDescTagOfNonIpFrontEnd
 *  Description   : Get non-IP front end null consumer desc
 *  Parameters    : pointer to Null consumer desc
 *  Changes       : None
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS GetNULLConsumerDescTagOfNonIpFrontEnd(UBYTE *desc_tag)
{
    UBYTE indx = 0;
    STATUS ret_status = NOT_OK;

    *desc_tag = 0x0;

    for(indx = 0; indx<MAX_MULTIPLE_DELIVERY_FRONT_END_TYPES; indx++)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNULLConsumerDescTagOfNonIpFrontEnd",
            "null_cons_desc_list[indx].tag = 0x%x", f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag));

        if(DT_IP_DELIVERY_SYSTEM  != f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag)
        {
            *desc_tag = f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag;
            ret_status = OK;
            break;
        }
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetAlternateNULLConsumerDescriptor
 *  Description   : Get alternate null consumer desc
 *  Parameters    : desc tag and pointer to alternate Null consumer desc
 *  Changes       : None
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS GetAlternateNULLConsumerDescriptor(UBYTE desc_tag, DELIVERY_DESC *alternate_desc)
{
    UBYTE indx = 0;
    STATUS ret_status = NOT_OK;

    for(indx = 0; indx<MAX_MULTIPLE_DELIVERY_FRONT_END_TYPES; indx++)
    {
        if(desc_tag != f_registered_null_cons_desc_info.null_cons_desc_list[indx].tag)
        {
            memcpy(alternate_desc, &f_registered_null_cons_desc_info.null_cons_desc_list[indx], sizeof(DELIVERY_DESC));
            ret_status = OK;
            break;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : XCCheckCommonXconnOnIpStatus
 *  Description   : Common xconn is revisted on IP loss
 *  Parameters    : IP status
 *  Changes       : None
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
void XCCheckCommonXconnOnIpStatus(ULONG ip_status)
{
    UBYTE null_desc_tag = 0;
    STATUS ret_status = OK;
    DELIVERY_DESC delivery = {0};
    XCONNECTION ref_xconnection = 0;
    FRONTEND_TYPE default_frontend_type = INVALID_FRONTEND;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus","ip_status = %d",ip_status));

    do
    {
        /* If IP is lost or error case, switching should not happen in this context */
        if(ip_status < NU_IP_EV_CARRIER_LOST )
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "ip_status is valid one, hence need not handle"));
            break;
        }

        if(FALSE == IsMultiFrontEndEnabled())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "single front end registered, hence front end switch cannot be done"));
            break;
        }

        if(CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_SI, &default_frontend_type) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "CLIENT_GetDefaultFETypeBasedOnConnectionType is failed "));
            break;
        }

        if(GetRegisteredNULLConsDescPrimaryFrontEnd() != default_frontend_type)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "single front end registered and secondary is already initiated hence front end switch cannot be done"));
            break;
        }

        if(TRUE == GetIpNullXconnCreateFlag())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "ip null consumer is already created"));
            break;
        }

        if(XCONNECTION_INVALID != GetCommonXconnectionNumber())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "valid common xconn is available"));
            break;
        }

        null_desc_tag = GetNULLConsumerDescriptorTag();

        ret_status = GetAlternateNULLConsumerDescriptor(null_desc_tag, &delivery);
        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "GetAlternateNULLConsumerDescriptor is failed"));
            break;
        }

        if(delivery.tag == GetDeliveryDescTagFromProdType((ULONG)ConvertAPIFETypeToCoreFEType(default_frontend_type)))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "alternate front end selected [0x%x] is same as current primary; hence need not switch",delivery.tag));
            break;
        }

        UpdateNULLConsumerDescriptor(&delivery);

        SetRegisteredNULLConsDescPrimaryFrontEnd(ConvertCoreDelTagToAPIFEType(delivery.tag));

        /* Since null consumer is going to be created in non-IP, need not create when IP recovers */
        SetIpNullXconnCreateFlag();

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
            "null is going to be created with new null desc = 0x%x",delivery.tag));

        ret_status = XCCheckForNullConsumerCreation(&ref_xconnection );
        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnIpStatus",
                "XCCheckForNullConsumerCreation is failed"));
            break;
        }
    }
    while(0);

}

/*******************************************************************************
 *
 *  Function Name : XCCheckCommonXconnOnSignalLoss
 *  Description   : Check and configure common xconn on signal loss received from a xconn
 *                : If common xconn is not locked, null consumer shall be created on
 *                : alternate front end for SI monitoring. This is applicable for
 *                : Hybrid mode and multiple front ends are enabled.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc Tag
 *
 ******************************************************************************/
void XCCheckCommonXconnOnSignalLoss(XCONNECTION xconnection)
{
    SVM_PL_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS pld_check_common_xconn_on_signal_loss = {0};

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
    XCXconnStatusDebug();
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnSignalLoss","xconnection = %d",xconnection));

    do
    {
        if(FALSE == IsMultiFrontEndEnabled())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnSignalLoss",
                "single front end registered, hence front end switch cannot be done"));
            break;
        }

        /* Currently common xconn stored in DBMAN is referred here. It is better to store common xconn in SVM as well.
         * Once SVM has commmon xconn, that needs to be referred here.
         */
        if(GetCommonXconnectionNumber() != xconnection)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnSignalLoss",
                "input xconn is not common xconn, hence front selection is not required"));
            break;
        }


        pld_check_common_xconn_on_signal_loss.xconnection = xconnection;

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnSignalLoss",
            "SVM_EV_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS is (self) posted"));

        if(OSQEasyPost (&pld_check_common_xconn_on_signal_loss,
            sizeof(pld_check_common_xconn_on_signal_loss),
            SVM_EV_QUEUE,
            SVM_TASK,
            SVM_TASK,
            SVM_EV_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS)!= OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckCommonXconnOnSignalLoss",
                "SVM_EV_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS posting failed"));
        }

    }
    while(0);
}

/*******************************************************************************
 *
 *  Function Name : ActionCheckCommonXconnOnSignalLoss
 *  Description   : Check and configure common xconn on signal loss received from a xconn
 *                : If common xconn is not locked, null consumer shall be created on
 *                : alternate front end for SI monitoring. This is applicable for
 *                : Hybrid mode and multiple front ends are enabled.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc Tag
 *
 ******************************************************************************/
STATUS ActionCheckCommonXconnOnSignalLoss(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    DELIVERY_DESC delivery = {0};
    UBYTE null_desc_tag, default_desc_tag = 0;
    STATUS ret_status = OK;
    XCONNECTION xconnection = ((SVM_PL_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS *)payload)->xconnection;
    XCONNECTION ref_xconnection = 0;
    FRONTEND_TYPE default_frontend_type = INVALID_FRONTEND;
    XC_FRONTEND_PRODUCER *pprod = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss","xconnection = %d",xconnection));

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
    XCXconnStatusDebug();
#endif

    do
    {
        /* Though front end validation is done before posting event, it is better to confirm while handling */
        if(FALSE == IsMultiFrontEndEnabled())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "single front end registered, hence front end switch cannot be done"));
            break;
        }

        if(CLIENT_GetDefaultFETypeBasedOnConnectionType(SOURCE_CONNECTION_TYPE_SI, &default_frontend_type) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "CLIENT_GetDefaultFETypeBasedOnConnectionType is failed "));
            break;
        }

        if(GetRegisteredNULLConsDescPrimaryFrontEnd() != default_frontend_type)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "single front end registered and secondary is already initiated hence front end switch cannot be done"));
            break;
        }

        ret_status= XCGetCoreConnection(xconnection, &pcc);
        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "XCGetCoreConnection is failed or pcc is null"));
            break;
        }

        pprod = (XC_FRONTEND_PRODUCER *)pcc->pprod;
        if ((NULL != pprod) &&
            (pprod->current_service.signal_quality_enabled == TRUE))
        {
            /* If the requested xconn is sharing is sharing for tuning monitoring ,
             * then reconfig cannot be done.
             */
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "signal quality is monitored on xconn[%d] of type[%d] and service_state[%d] hence no reconfig",
                pcc->xconnection,
                pcc->conn_type,
                pcc->service_state.status));
            break;
        }

        /* Currently common xconn stored in DBMAN is referred here. It is better to store common xconn in SVM as well.
         * Once SVM has commmon xconn, that needs to be referred here.
         */
        if((GetCommonXconnectionNumber() != xconnection) || ((GetCommonXconnectionNumber() == xconnection) && (pcc->conn_type != XCONNTYPE_NULL_CONSUMER) && (IsNullConsumerPresent())))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "input xconn is not common xconn or null present but it is not common xconn, hence front selection is not required"));
            break;
        }

        null_desc_tag = GetNULLConsumerDescriptorTag();

        ret_status = GetAlternateNULLConsumerDescriptor(null_desc_tag, &delivery);
        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "GetAlternateNULLConsumerDescriptor is failed"));
            break;
        }

        default_desc_tag = GetDeliveryDescTagFromProdType((ULONG)ConvertAPIFETypeToCoreFEType(default_frontend_type));
        if((delivery.tag == default_desc_tag) || (null_desc_tag != default_desc_tag))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "alternate front end selected [0x%x] is same as current primary or current null is not same as default; hence need not switch",delivery.tag));
            break;
        }

        /* set selected delivery as null consumer */
        /* Delivery descriptor of null needs to be changed irrespective of type of common xconn
         * If common xconn is  null consumer, null has to be destroyed before creating new null consumer
         * If common xconn is not null cosumer, there is no null consumer, hence create new null consumer
         */
        UpdateNULLConsumerDescriptor(&delivery);

        if (delivery.tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)
        {
            /* Doing this change as ActionSVMIpStatusNotification() expects delivery tag but
             * not the delivery sytem type. Similar to the mapping that is done in APIManualTune().
             */
            delivery.tag = (UBYTE)IP_DELIVERY_TAG;

            ret_status = UpdateIPManualTuneDeliveryDescriptor(&delivery);

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "UpdateIPManualTuneDeliveryDescriptor ret_status = 0x%x",ret_status));

        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
            "null_desc_tag = 0x%x which is going to be changed with 0x%x",null_desc_tag, delivery.tag));

        if (delivery.tag == (UBYTE)IP_DELIVERY_TAG)
        {
            SetRegisteredNULLConsDescPrimaryFrontEnd(IP_FRONTEND);
        }
        else
        {
            SetRegisteredNULLConsDescPrimaryFrontEnd(ConvertCoreDelTagToAPIFEType(delivery.tag));
        }

        if(IsNullConsumerPresent())
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "null consumer exists, hence it need to be destroyed"));

            ret_status = XCDestroyNullConsumer();
            if(OK != ret_status)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                    "XCDestroyNullConsumer is failed"));
                break;
            }
        }

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
        XCXconnStatusDebug();
#endif

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
            "null is going to be created with new null desc = 0x%x",delivery.tag));

        SetIpNullXconnCreateFlag();
        ret_status = XCCheckForNullConsumerCreation(&ref_xconnection );
        if(OK != ret_status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
                "XCCheckForNullConsumerCreation is failed"));
            break;
        }

    }
    while(0);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckCommonXconnOnSignalLoss",
        "final status = 0x%x",ret_status));

    return OK;
}

/***************************************************************************
 Name:          ActionRegisterAlternateFrontEndDeliveryDescriptor
 Function:      Registers the delivery descriptor for the alternate front-end
 Parameters:    Message  payload containing a delivery descriptor.
 Changes:       Registered null consumer descriptor
 Returns:       OK on Success, ERROR on failure.
 ***************************************************************************/
STATUS ActionRegisterAlternateFrontEndDeliveryDescriptor(void *payload)
{
    DELIVERY_DESC *requested_delivery_descriptor = NULL;
    STATUS status = NOT_OK;

    if (payload != NULL)
    {
        requested_delivery_descriptor = (DELIVERY_DESC *)payload;

        XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionRegisterAlternateFrontEndDeliveryDescriptor",
            "requested_delivery_descriptor:tag[%d]", requested_delivery_descriptor->tag));

#ifdef CORE_XCONN_LEVEL2_DBG
        if(requested_delivery_descriptor->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRegisterAlternateFrontEndDeliveryDescriptor","Satellite %u-%u-%u-%u-%u-%u-%u",
                requested_delivery_descriptor->network.satellite.frequency,
                requested_delivery_descriptor->network.satellite.symbol_rate,
                requested_delivery_descriptor->network.satellite.orbital_position,
                requested_delivery_descriptor->network.satellite.modulation,
                requested_delivery_descriptor->network.satellite.FEC_inner,
                requested_delivery_descriptor->network.satellite.west_east_flag,
                requested_delivery_descriptor->network.satellite.polarisation));
        }
#endif /* CORE_XCONN_LEVEL2_DBG */

        status = UpdateRegisteredNULLConsDesc(requested_delivery_descriptor, FALSE);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionRegisterAlternateFrontEndDeliveryDescriptor",
        "Status = 0x%X", status));

    return status;
}

/***************************************************************************
 Name:          UpdateIPManualTuneDeliveryDescriptor
 Function:      Updates manual tune IP delivery descriptor and Invokes IPHandler
 Parameters:    DELIVERY_DESC *delivery_desc
 Changes:       Will change the cached manual tune IP delivery descriptor
 Returns:       OK on Success, ERROR on failure.
 ***************************************************************************/
STATUS UpdateIPManualTuneDeliveryDescriptor(DELIVERY_DESC *delivery_desc)
{
    STATUS status = OK;

    if (delivery_desc == NULL)
    {
        status = NOT_OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UpdateIPManualTuneDeliveryDescriptor",
            "delivery_desc:tag[%d]", delivery_desc->tag));

        /* As part of APIManual tune(), this global variable will be set to TRUE, hence resetting
                   it here so that null consumer can be created on secondary front-end when there is
                   a signal loss on primary front-end.*/
        ResetIpNullXconnCreateFlag();
        status = SvmStoreIPManualTuneDeliveryDesc(delivery_desc);

        status |= InvokeIPHandlersOnManualTune(delivery_desc);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UpdateIPManualTuneDeliveryDescriptor",
        "Status = 0x%X", status));

    return status;
}

