/****************************************************************************
*  Copyright (c) 2013 CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm_vendor_cbs.c
*  Author            :
*  Originated        :
*
*  Description       : This contains the definitions of the callbacks registered
*                      with UMS used for Vendor defined actions and state variable interfaces
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/
/* General includes */
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include "ucos.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
/* Intermodule includes */
#include "ums_common.h"
#include "ums_srs.h"
#include "ums_dm_plugin_common_utils.h"
#ifndef FEATURE_EMD_SUPPORT
#include "ums_srs_dm_cbs.h"
#include "ums_srs_dm.h"
#else
#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs_dm_dp.h"
#endif
#include "apievent.h"
#include "api_upnp.h"
#include "api_srs.h"
#include "upnp_mgr.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_srs.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"



/* ScheduledRecording Service Type */
#define SRS_ROOT_URI    "urn:schemas-upnp-org:service:ScheduledRecording:2"

/** Implemented version of SRS */
#define SRS_IMPLEMENTED_VER (2u)

/* Vendor defined Actions */
#define VENDOR_DEF_WRITE_PURCHASE_INFO_ACTION            "X_NDS_WritePurchaseInfo"

#define UMS_DM_SRS_MAX_FECM_SIZE  (1024)

#define UMS_DM_SRS_MAX_PIN_SIZE (4)

typedef enum
{
    UMS_SRS_DM_VENDOR_ACTION_UNDEF,
    UMS_SRS_DM_VENDOR_ACTION_CONFIRM_PDL_PURCHASE
}UMS_SRS_DM_VENDOR_ACTION;

/* vendor defined action callback structure */
typedef struct VENDOR_ACTION_RESPONSE_
{
    UMS_SRS_DM_VENDOR_ACTION vendor_action;
    SYSTEMUTIL_XML_Node_t response;
    void * request_handle;
}VENDOR_ACTION_RESPONSE ;

/* vendor defined action callback structure */
typedef struct VENDOR_ACTIONS_
{
    const char *action_name;
    UMS_SRS_VendorAction action_callback;
}VENDOR_ACTIONS;

STATUS Ums_Dm_SRS_Vendor_Action_Init(void);

const UBYTE * UMS_DM_NodeGetChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,const UBYTE * name);

extern SYSTEM_STATUS UMS_DM_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                          const DOMString element_name,
                                          const DOMString attr_ns_node_name,
                                          const DOMString attr_ns_value,
                                          SYSTEMUTIL_XML_Element_t *new_element);

/* vendor action and state variable registration routines */
static STATUS UMS_SRS_DM_RegisterVendorAction(void);

static ULONG UMS_SRS_DM_WritePurchaseInfo(SYSTEMUTIL_XML_Node_t action_request,
                                                                                            SYSTEMUTIL_XML_Node_t action_response,
                                                                                            void *request_handle);

static ULONG X_NDS_WritePurchaseInfo(SYSTEMUTIL_XML_Node_t action_request,
                                                         SYSTEMUTIL_XML_Node_t action_result,
                                                         void *priv,
                                                         void *request_action_handle);


static VENDOR_ACTIONS f_vendor_actions[] =
{
    {VENDOR_DEF_WRITE_PURCHASE_INFO_ACTION,         (UMS_SRS_VendorAction) X_NDS_WritePurchaseInfo}
};

/*******************************************************************************
 *  Function Name : Ums_Dm_SRS_Vendor_Action_Init
 *  Description   : function to register vendor defined SRS actions, state variables
                    and error codes with UMS
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : OK => Succes
 *                  NOT_OK => Failure
 ******************************************************************************/
STATUS Ums_Dm_SRS_Vendor_Action_Init(void)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    /* Register vendor defined SRS actions with UMS */
    if(OK != UMS_SRS_DM_RegisterVendorAction())
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_DM_SRS_RegisterVendorAction", " failed !!"));
    }
    else
    {
        /* successful registration of vendor actions, state variables and error codes  */
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : UMS_SRS_DM_RegisterVendorAction
 *  Description   : register vendor defined SRS actions with UMS
 *                      ("X_NDS_GetPurchaseCondition", "X_NDS_GetPINStatus")
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : OK => Succes
 *                  NOT_OK => Failure
 ******************************************************************************/
static STATUS UMS_SRS_DM_RegisterVendorAction(void)
{
    STATUS status = OK;
    ULONG indx = 0;
    UBYTE num_vendor_actions=ARRAY_SIZE(f_vendor_actions);

    UMS_SRS_DM_FUNC_ENTRY();


    for(indx = 0; indx < num_vendor_actions; indx++)
    {
        if(UMS_SRS_STATUS_OK != UMS_SRS_RegisterVendorAction((const char *)f_vendor_actions[indx].action_name,
                                                            NULL, /* private data */
                                                            f_vendor_actions[indx].action_callback))
        {
            status = NOT_OK;
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Init Failed for","action %s ", (const char *)f_vendor_actions[indx].action_name));

            break;
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_DM_SRS_RegisterVendorAction", " Success !!"));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/***********************************************************************************
 *  Function Name : UMS_DM_GetSrsUriRoot
 *  Description   : root element of the request xml.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : const char *string
 ************************************************************************************/
static const char *UMS_DM_GetSrsUriRoot(void)
{
    const char *srs_uri_root = NULL;

    srs_uri_root = SRS_ROOT_URI;

    return (srs_uri_root);
}

/***********************************************************************************
 *  Function Name : UMS_DM_ValidateActionNode
 *  Description   : validate action_request XM Node.
 *  Parameters    : [in] action_request => action request XML Node.
 *                  [in] action => action name string
 *                  [in] action_bufsize => action name buffer size
 *                  [out] namespace =>  xml namespace
 *                  [out] version =>  xml http version
 *  Changes       :
 *  Returns       : OK on success
 *                  NOT_OK, on failure
 ************************************************************************************/
static STATUS UMS_DM_ValidateActionNode(SYSTEMUTIL_XML_Node_t action_request,
                                            const char *action,
                                            size_t action_bufsize,
                                            const UMS_String *namespace,
                                            ULONG *version)
{
    STATUS status = NOT_OK;
    const UMS_String ns;
    const char *upnp_srs_uri_root = NULL;

    UMS_SRS_DM_FUNC_ENTRY();

    /* get service type */
    upnp_srs_uri_root = UMS_DM_GetSrsUriRoot();

    ns = SYSTEMUTIL_XML_Node_getNamespaceURI(action_request);
    if (ns != NULL)
    {
        size_t len = strlen((const char *)upnp_srs_uri_root);

        if (strncmp(upnp_srs_uri_root, (const char *)ns, len) == 0)
        {
            const UMS_String el_name;

            el_name = SYSTEMUTIL_XML_Node_getLocalName(action_request);
            if (el_name != NULL)
            {
                if (strncmp((const char *)action, (const char *)el_name, action_bufsize) == 0)
                {
                    UBYTE ver = 0;

                    /* Works for single digit versions */
                    ver = ns[len-1];
                    ver -= (UBYTE)'0';

                    if ((ver <= 0u) || (ver > SRS_IMPLEMENTED_VER))
                    {
                        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Error","%s:%u version not supported", action, ver));
                    }
                    else
                    {
                        status = OK;
                    }
                }
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/**********************************************************************************
 *Function Name : UMS_DM_NodeGetChildElementValue
 *  Description   : The following function assumes a node structure of the following sort
 *                  and returns the child element value:
 *                  <parent>
 *                  <element_1>Text1</element_1>
 *                  <element_2>Text2</element_2>
 *                  <element_3>Text3</element_3>
 *                  </parent>
 *  Parameters    : [in] nodeptr =>  request XML Node.
 *                  [in] name =>  name of the element
 *                  [out] string of the child element
 *
************************************************************************************/
const UBYTE * UMS_DM_NodeGetChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                          const UBYTE * name)
{
    SYSTEMUTIL_XML_Node_t node;
    const UBYTE * value;
    SYSTEMUTIL_XML_Node_t test_node;
    const UBYTE * string = NULL;
    value = NULL;

    UMS_SRS_DM_FUNC_ENTRY();

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        const UBYTE * test_name = SYSTEMUTIL_XML_Node_getNodeName(test_node);

        if (test_name != NULL)
        {
            if (strcmp((const char*)test_name,(const char*) name) == 0)
            {
                break;
            }
        }

        test_node = SYSTEMUTIL_XML_Node_getNextSibling(test_node);
    }

    if (test_node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(test_node) == eELEMENT_NODE)
        {

            node = SYSTEMUTIL_XML_Node_getFirstChild(test_node);

            if (node != NULL)
            {
                if (SYSTEMUTIL_XML_Node_getNodeType(node) == eTEXT_NODE)
                {
                    string = SYSTEMUTIL_XML_Node_getNodeValue(node);
                }
            }
        }
    }

    return string;
}

/***********************************************************************************
 *  Function Name : GetBookingId
 *
 *  Description   : Retrieves booking ID from input XML node.
 *
 *  Parameters    : [in] request =>  request XML Node.
 *                  [out] booking_id => extracted bookingID
 *
 ************************************************************************************/
static ULONG GetBookingId(SYSTEMUTIL_XML_Node_t request,
                              ULONG *booking_id)
{
    ULONG upnp_error_code = UMS_DM_SOAP_E_INVALID_ARGS;
    const UBYTE * srs_obj_id;
    BOOLEAN is_signup_id = FALSE;

    UMS_SRS_DM_FUNC_ENTRY();

    srs_obj_id = UMS_DM_NodeGetChildElementValue(request, (const UMS_String)("RecordScheduleID"));

    if (srs_obj_id != NULL)
    {
        if (UMS_SRS_STATUS_OK == UMS_SRS_ParseRecordScheduleID(srs_obj_id,(uint32_t *)booking_id,(bool *)&is_signup_id))
        {
            upnp_error_code = UMS_DM_SOAP_E_ACTION_SUCCESS;
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Error in parsing RecordTask ID "));
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Invalid input argument"));
    }

    UMS_SRS_DM_FUNC_EXIT(upnp_error_code);

    return upnp_error_code;
}


 /***********************************************************************************
 *  Function Name : GetFECMString
 *
 *  Description   :Retrieves FECM from input fecm hex string.
 *  Parameters    : [in] request =>  request XML Node.
 *                  [out] fecm => extracted fecm
 *                  [out] fecm_length => length of the extracted fecm
 *
 ************************************************************************************/
static ULONG GetFECMString(SYSTEMUTIL_XML_Node_t request,
                              UBYTE **fecm,
                              USHORT *fecm_length)
{
    STATUS status = OK;
    ULONG upnp_error_code = UMS_DM_SOAP_E_INVALID_ARGS;
    const UBYTE * fecm_string;

    UMS_SRS_DM_FUNC_ENTRY();

    fecm_string = UMS_DM_NodeGetChildElementValue(request, (const UMS_String)("OfferPayload"));

    if (fecm_string != NULL)
    {

        status = ParseHexString((UBYTE *)fecm_string,fecm,(ULONG *)fecm_length);


        if (status == OK)
        {
            if (*fecm_length <= UMS_DM_SRS_MAX_FECM_SIZE)
            {
                upnp_error_code = UMS_DM_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                upnp_error_code = UMS_DM_SOAP_E_INVALID_ARG_VALUE;

                UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"FECM string length incorrect"," fecm_length=%d",*fecm_length));
            }
        }
        else
        {
            upnp_error_code = UMS_DM_SOAP_E_INVALID_ARG_VALUE;
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Failure to Parse FECM hex string"," status=%d ",status));
        }

    }
    else
    {
        /*The CD will not be able to retrieve the FECM from UHE as of now. So temporarily,
        UMS DM should support NULL input for FECM.*/
        upnp_error_code = UMS_DM_SOAP_E_ACTION_SUCCESS;

    }

    UMS_SRS_DM_FUNC_EXIT(upnp_error_code);

    return upnp_error_code;
}
/***********************************************************************************
 *  Function Name : X_NDS_WritePurchaseInfo
 *  Description   : Vendor action to confirm a temporarily booked PDL asset
 *  Parameters    : [in] action_request => action request XML Node.
 *                  [in_out] action_result => action result XML Node
 *                  [in] priv => private data registered with UMS while registering Action
 *                   [in] request_action_handle => action request handle
 *  Changes       :
 *  Returns       : UMS_DM_SOAP_E_ACTION_SUCCESS if success
 *                  UPNP error code otherwise
 ************************************************************************************/
static ULONG X_NDS_WritePurchaseInfo(SYSTEMUTIL_XML_Node_t action_request,
                                                         SYSTEMUTIL_XML_Node_t action_result,
                                                         void *priv,
                                                         void *request_action_handle)
{
    ULONG return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const char *action_name = VENDOR_DEF_WRITE_PURCHASE_INFO_ACTION; /* purchase condition action name */
    const UBYTE * ns;
    ULONG version;

    UMS_SRS_DM_FUNC_ENTRY();

    if(OK != UMS_DM_ValidateActionNode(action_request,
                                        action_name,
                                        strlen(action_name),
                                        &ns,
                                        (ULONG *)&version))
    {
        /* action node is invalid */
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Invalid Action Node !"));
    }
    else
    {
        return_val = UMS_SRS_DM_WritePurchaseInfo(action_request,action_result,request_action_handle);

       if (return_val != UMS_DM_SOAP_E_ACTION_SUCCESS)
        {

           UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_SRS_DM_WritePurchaseInfo Failed !"));
        }
        else
        {
            /*Action was sent to Engine successfully, ums dm will await response from Engine and then send the reponse to CD.*/
        }
    }

    UMS_SRS_DM_FUNC_EXIT(return_val);

    return  return_val;
}

/***********************************************************************************
 *  Function Name : UMS_SRS_DM_WritePurchaseInfo
 *  Description   : Extracts the booking ID and FECM from the input and posts to Engine
 *  Parameters    : [in] action_request => action request XML Node.
 *                  [in_out] action_result => action result XML Node
 *                  [in] priv => private data reqistered with UMS while registering Action
*                   [in] request_action_handle=> request action handle
 *  Changes       :
 *  Returns       : UMS_DM_SOAP_E_ACTION_SUCCESS if success
 *                  UPNP error code otherwise
 ************************************************************************************/
static ULONG UMS_SRS_DM_WritePurchaseInfo(SYSTEMUTIL_XML_Node_t action_request,SYSTEMUTIL_XML_Node_t action_response,void *request_handle)
{

    ULONG  booking_id = 0;
    ULONG  upnp_error = UMS_DM_SOAP_E_ACTION_FAILED;
    UBYTE  *fecm_buffer = NULL;
    UBYTE *pin = NULL;
    VENDOR_ACTION_RESPONSE *reply = NULL;
    USHORT fecm_length = 0;
    UBYTE pin_length = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_response,
                                       (UBYTE*)"u:X_NDS_WritePurchaseInfoResponse",
                                       (UBYTE*)"xmlns:u",
                                       (UBYTE*)SRS_ROOT_URI,
                                       NULL)))
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_SRS_DM_WritePurchaseInfo Failed to create response element.\n"));

    }
    else
    {
        reply = UPNP_MGR_MemoryAllocate(sizeof(VENDOR_ACTION_RESPONSE));
        if (NULL != reply)
        {
            reply->vendor_action = UMS_SRS_DM_VENDOR_ACTION_CONFIRM_PDL_PURCHASE;
            reply->response= action_response;
            reply->request_handle = request_handle;

        /*Extract the BookingID and FECM from the request*/
            upnp_error= GetBookingId(action_request, &booking_id);

            if(UMS_DM_SOAP_E_ACTION_SUCCESS != upnp_error)
            {
                upnp_error = UMS_DM_SOAP_E_INVALID_ARGS;
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    "Failed to extract Booking ID"," upnp_error_code=%d ",upnp_error));

            }
            else
            {
                upnp_error = GetFECMString(action_request, &fecm_buffer, &fecm_length);

                if (UMS_DM_SOAP_E_ACTION_SUCCESS == upnp_error)
                {
                    pin = UMS_DM_NodeGetChildElementValue(action_request, (const UMS_String)("PurchasePin"));
                    if (pin != NULL)
                    {
                        pin_length = strnlen_s((const char *)pin, UMS_DM_SRS_MAX_PIN_SIZE);
                    }
                   /*Post to engine*/

                    if (UMS_BM_STATUS_OK != UMS_DM_BM_ConfirmPurchase(booking_id, fecm_buffer, fecm_length, pin, pin_length, reply))
                    {
                        upnp_error = UMS_DM_SOAP_E_ACTION_FAILED;

                        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                        "Posting event to Engine failed "));

                    }
                    else
                    {
                        upnp_error = UMS_DM_SOAP_E_ACTION_SUCCESS;
                    }
                }

                if (fecm_buffer != NULL)
                {
                    (void)UPNP_MGR_MemoryFree(fecm_buffer);
                }
            }
            if (UMS_DM_SOAP_E_ACTION_SUCCESS != upnp_error )
            {
                /*There was a failure in processing the input or posting to Engine, send the appropriate error to UMS
                to propogate to the CD*/
                UMS_SRS_DM_WritePurchaseInfoComplete(upnp_error,reply);
                upnp_error = UMS_DM_SOAP_E_ACTION_SUCCESS;

            }
        }
        else
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            "UPNP_MGR_MemoryAllocate failed "));

        }

    }


    UMS_SRS_DM_FUNC_EXIT(upnp_error);

    return upnp_error;
}

/***********************************************************************************
 *  Function Name : UMS_DM_WritePurchaseInfoComplete
 *  Description   : Response from Engine for a confirm purchase request
 *  Parameters    : [in] action_request => action request XML Node.
 *                  [in_out] action_result => action result XML Node
 *                  [in] priv => private data reqistered with UMS while registering Action
 *                   [in] request_action_handle=> request action handle
 ************************************************************************************/
void UMS_SRS_DM_WritePurchaseInfoComplete(ULONG upnp_error, void * private_data)
{
    VENDOR_ACTION_RESPONSE * resp = private_data;

    UMS_SRS_DM_FUNC_ENTRY();

    if (resp != NULL)
    {
        if (UMS_SRS_STATUS_OK !=UMS_SRS_SendVendorActionResp(resp->request_handle,
                                                            resp->response,
                                                            upnp_error))
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                " UMS_SRS_DM_WritePurchaseInfoComplete: Response not Sent "));
        }

        (void)UPNP_MGR_MemoryFree(resp);
    }
    else
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                " UMS_SRS_DM_WritePurchaseInfoComplete: ERROR private_data is NULL! "));

    }
}


