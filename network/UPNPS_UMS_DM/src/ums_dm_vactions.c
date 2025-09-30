/*****************************************************************************
 *  Copyright (c) 2001  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  UPNP
 *  Task/Module Name    :  UMS DM Vendor Defined Actions
 *  File Name           :  ums_dm_vactions.c
 *  Author              :  Thinesh kumar.P
 *  Originated          :  14/02/2013
 *
 *  Description:         This source file contains functions which implement
 *                           UMS Vendor Defined Actions.
 *
 *                           All the initialization & registration will be done as
 *                           part of middleware init.
 ******************************************************************************
 */


/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "systemutil_xml.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_cds.h"
#include "api_upnp.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"

#ifdef SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_lib.h"
#endif

SYSTEM_STATUS UMS_DM_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                             const DOMString element_name,
                                             SYSTEMUTIL_XML_Element_t *new_element);

SYSTEM_STATUS UMS_DM_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                         const DOMString text);

SYSTEM_STATUS UMS_DM_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                          const DOMString element_name,
                                          const DOMString text,
                                          SYSTEMUTIL_XML_Element_t *new_element);


SYSTEM_STATUS UMS_DM_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                          const DOMString element_name,
                                          const DOMString attr_ns_node_name,
                                          const DOMString attr_ns_value,
                                          SYSTEMUTIL_XML_Element_t *new_element);

STATUS Ums_Dm_CDS_Vendor_Action_Init(void);

static uint32_t X_NDS_GetDeviceLanguage(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle);

static uint32_t X_NDS_GetDeviceMode(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle);

static uint32_t X_NDS_GetSTBBouquetID(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle);

static uint32_t X_NDS_SetDeviceInformation(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      void *priv,
                                      void *request_handle);

static uint32_t X_NDS_SetPlaybackPin(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           void *priv,
                                           void *request_handle);

static uint32_t X_NDS_GetOfferDetails(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      void *priv,
                                      void *request_handle);

static uint32_t X_NDS_GetDeviceInformation(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      void *priv,
                                      void *request_handle);

static SYSTEM_STATUS GetDeviceLanguageResponse(SYSTEMUTIL_XML_Node_t action_response );
static SYSTEM_STATUS GetDeviceModeResponse(SYSTEMUTIL_XML_Node_t action_response);
static uint32_t GetSTBBouquetIDResponse(SYSTEMUTIL_XML_Node_t action_response);
extern STATUS X_NDS_SendSetFriendlyNameDescriptor(UBYTE *friendly_name, void *priv);
extern STATUS X_NDS_SendSetPlaybackPinDescriptor(UBYTE *playback_pin, void *priv);


#define UMS_DM_CDS_SERVICE_NAMESPACE_URI_2              "urn:schemas-upnp-org:service:ContentDirectory:2"
#define UMS_DM_CDS_STATE_VARIABLE_STBMENU_LANGUAGE      "STBMenuLanguage"
#define UMS_DM_CDS_STATE_VARIABLE_STBEVENT_LANGUAGE     "STBEventLanguage"
#define UMS_DM_CDS_STATE_VARIABLE_DEVICEMODE      "X_STBDeviceMode"
#define UMS_DM_CDS_STATE_VARIABLE_BOUQUETID      "X_STBBouquetID"
#define UMS_DM_CDS_STATE_VARIABLE_STBDELIVERY_MODE "X_STBDeliveryMode"

#define MAX_DEVICE_MODE_LENGTH 20

/** Adds required nodes to the Get Language response.
 *
 * @param[in] action_response - GetLanguage Data node.
 *
 * @return upnp error code
 */

static uint32_t GetDeviceLanguageResponse(SYSTEMUTIL_XML_Node_t action_response)

{
   int32_t upnp_err = UMS_DM_SOAP_E_ACTION_FAILED;
   uint8_t BoxLangCode[4]={0};
   STATUS status = ERROR;
   SYSTEMUTIL_XML_Element_t lang_data={0};
   SYSTEM_STATUS sys_status =NOT_OK;


    if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_response,
                                       (uint8_t*)"vx:X_NDS_GetDeviceLanguageResponse",
                                       (uint8_t*)"xmlns:vx",
                                       (uint8_t*)UMS_DM_CDS_SERVICE_NAMESPACE_URI_2,
                                       &lang_data)))
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_DM_Vactions Failed to create <GetDeviceLanguageResponse> element.\n"));

    }
    else
    {
        status= UMS_DM_MW_GetOSDLanguage((UBYTE*)&BoxLangCode);

        if (OK == status)
        {
              sys_status = UMS_DM_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)lang_data,
                                                                    (uint8_t*)UMS_DM_CDS_STATE_VARIABLE_STBMENU_LANGUAGE,
                                                                    (uint8_t*)&BoxLangCode,
                                                                    NULL);
        }

        status= UMS_DM_MW_GetDefaultLanguage((UBYTE*)&BoxLangCode);

        if (OK == status)
        {
              sys_status = UMS_DM_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)lang_data,
                                                                    (uint8_t*)UMS_DM_CDS_STATE_VARIABLE_STBEVENT_LANGUAGE,
                                                                    (uint8_t*)&BoxLangCode,
                                                                    NULL);
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                        " UMS_DM_Vactions: Failed to create <STBMenuLanguage> element."));

        }
    }

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        upnp_err = UMS_DM_SOAP_E_ACTION_SUCCESS;
    }

    if (upnp_err != UMS_DM_SOAP_E_ACTION_SUCCESS)
    {
         UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_DM_Vactions: Freeing incomplete lang_data"));

        (void)SYSTEMUTIL_XML_Node_removeChild(action_response,
                                    (SYSTEMUTIL_XML_Node_t)lang_data,
                                    (SYSTEMUTIL_XML_Node_t *)&lang_data);
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)lang_data);
    }
    return upnp_err;
}

/** Adds required nodes to the Get Device Mode response.
 *
 * @param[in] action_response - GetDevice mode Data node.
 *
 * @return upnp error code
 */

static SYSTEM_STATUS GetDeviceModeResponse(SYSTEMUTIL_XML_Node_t action_response)

{
   uint8_t device_mode[MAX_DEVICE_MODE_LENGTH]={0};
   uint8_t delivery_mode[MAX_DEVICE_MODE_LENGTH] = {0};
   STATUS status = ERROR;
   SYSTEMUTIL_XML_Element_t device_mode_data={0};
   SYSTEM_STATUS sys_status =SYSTEMUTIL_STATUS_FAILED;


    if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_response,
                                       (uint8_t*)"vx:X_NDS_GetDeviceModeResponse",
                                       (uint8_t*)"xmlns:vx",
                                       (uint8_t*)UMS_DM_CDS_SERVICE_NAMESPACE_URI_2,
                                       &device_mode_data)))
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_DM_Vactions Failed to create <GetDeviceModeResponse> element.\n"));
    }
    else
    {
        status= UMS_DM_MW_GetDeviceMode((UBYTE*)&device_mode);

        if (OK == status)
        {
              sys_status = UMS_DM_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)device_mode_data,
                                                                    (uint8_t*)UMS_DM_CDS_STATE_VARIABLE_DEVICEMODE,
                                                                    (uint8_t*)&device_mode,
                                                                    NULL);
        }

        status = UMS_DM_MW_GetSTBDeliveryMode((UBYTE*)&delivery_mode);
        if (status == OK)
        {
            sys_status |= UMS_DM_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)device_mode_data,
                                                                    (uint8_t*)UMS_DM_CDS_STATE_VARIABLE_STBDELIVERY_MODE,
                                                                    (uint8_t*)&delivery_mode,
                                                                    NULL);
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                        " UMS_DM_Vactions: Failed to create <STBDeviceMode> element."));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
         UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_DM_Vactions: Freeing incomplete lang_data"));

        (void)SYSTEMUTIL_XML_Node_removeChild(action_response,
                                    (SYSTEMUTIL_XML_Node_t)device_mode_data,
                                    (SYSTEMUTIL_XML_Node_t *)&device_mode_data);
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)device_mode_data);
    }
    return sys_status;
}


/** Adds required nodes to the Get STB bouquet id response.
 *
 * @param[in] action_response - Get STB bouquet id Data node.
 *
 * @return upnp error code
 */

static SYSTEM_STATUS GetSTBBouquetIDResponse(SYSTEMUTIL_XML_Node_t action_response)

{
   uint16_t bouquet_id = 0;
   uint8_t buffer[UMS_DM_STR_FORMATTED_UINT_STORAGE];
   STATUS status = ERROR;
   SYSTEMUTIL_XML_Element_t bouquet_id_data={0};
   SYSTEM_STATUS sys_status =SYSTEMUTIL_STATUS_FAILED;


    if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_response,
                                       (uint8_t*)"vx:X_NDS_GetSTBBouquetIDResponse",
                                       (uint8_t*)"xmlns:vx",
                                       (uint8_t*)UMS_DM_CDS_SERVICE_NAMESPACE_URI_2,
                                       &bouquet_id_data)))
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_DM_Vactions Failed to create <GetGetSTBBouquetIDResponse> element.\n"));

    }
    else
    {
        status= UMS_DM_MW_GetBouquetID(&bouquet_id);

        if (OK == status)
        {
            (void)snprintf((char *)buffer, sizeof(buffer), "%u", bouquet_id);

            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " GetSTBBouquetIDResponse  BouquetID=%d ", bouquet_id));

            sys_status = UMS_DM_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)bouquet_id_data,
                                                                    (uint8_t*)UMS_DM_CDS_STATE_VARIABLE_BOUQUETID,
                                                                    (uint8_t*)&buffer,
                                                                    NULL);

             if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                            " UMS_DM_Vactions: Failed to create <STBBouquetID> element."));
            }

        }

    }


    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
         UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
            " UMS_DM_Vactions: Freeing incomplete lang_data"));

        (void)SYSTEMUTIL_XML_Node_removeChild(action_response,
                                    (SYSTEMUTIL_XML_Node_t)bouquet_id_data,
                                    (SYSTEMUTIL_XML_Node_t *)&bouquet_id_data);
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)bouquet_id_data);
    }
    return sys_status;
}


/** @brief Callback for vendor X_NDS_GetDeviceLanguage CDS action.
  * @param [in] action_request - request XML document.
  * @param [in] action_result - result XML document.
  * @param [in] priv - private data passed into UMS_CDS_RegisterVendorAction(). (NULL)
  * @param [in] request_handle - UMS action request handle.
  * @return upnp error
  */
uint32_t X_NDS_GetDeviceLanguage(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle)
{
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const DOMString str = SYSTEMUTIL_XML_Node_getLocalName(action_request);

    if (( str != NULL) && (strcmp("X_NDS_GetDeviceLanguage", (char*)str) == 0))
    {
       return_val = GetDeviceLanguageResponse(action_result);
       if (return_val == UMS_DM_SOAP_E_ACTION_SUCCESS)
       {
            if (UMS_CDS_SendVendorActionResp(request_handle,
                                             action_result,
                                             (uint32_t)return_val)
                                             != UMS_CDS_STATUS_OK)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " UMS_DM_Vactions: Response not Sent "));
            }
       }
    }

    return (uint32_t)return_val;
}

/** @brief Callback for vendor X_NDS_GetDeviceMode CDS action.
  * @param [in] action_request - request XML document.
  * @param [in] action_result - result XML document.
  * @param [in] priv - private data passed into UMS_CDS_RegisterVendorAction(). (NULL)
  * @param [in] request_handle - UMS action request handle.
  * @return upnp error
  */
static uint32_t X_NDS_GetDeviceMode(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle)
{
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const DOMString str = SYSTEMUTIL_XML_Node_getLocalName(action_request);
    SYSTEM_STATUS sys_status =SYSTEMUTIL_STATUS_FAILED;


    if (( str != NULL) && (strcmp("X_NDS_GetDeviceMode", (char*)str) == 0))
    {
       sys_status = GetDeviceModeResponse(action_result);

       if (SYSTEM_STATUS_IS_OK(sys_status))
       {
            return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;

            if (UMS_CDS_SendVendorActionResp(request_handle,
                                             action_result,
                                             (uint32_t)return_val)
                                             != UMS_CDS_STATUS_OK)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " UMS_DM_Vactions: Response not Sent "));

                return_val = UMS_DM_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            return_val = UMS_DM_SOAP_E_ACTION_FAILED;
        }
    }

    return  return_val;
}


/** @brief Callback for vendor X_NDS_GetSTBBouquetID CDS action.
  * @param [in] action_request - request XML document.
  * @param [in] action_result - result XML document.
  * @param [in] priv - private data passed into UMS_CDS_RegisterVendorAction(). (NULL)
  * @param [in] request_handle - UMS action request handle.
  * @return upnp error
  */
static uint32_t X_NDS_GetSTBBouquetID(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle)
{
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const DOMString str = SYSTEMUTIL_XML_Node_getLocalName(action_request);
    SYSTEM_STATUS sys_status =SYSTEMUTIL_STATUS_FAILED;

    if (( str != NULL) && (strcmp("X_NDS_GetSTBBouquetID", (char*)str) == 0))
    {
       sys_status = GetSTBBouquetIDResponse(action_result);

       if (SYSTEM_STATUS_IS_OK(sys_status))
       {
            return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;

            if (UMS_CDS_SendVendorActionResp(request_handle,
                                             action_result,
                                             (uint32_t)return_val)
                                             != UMS_CDS_STATUS_OK)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " UMS_DM_Vactions: Response not Sent "));

                return_val = UMS_DM_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            return_val = UMS_DM_SOAP_E_ACTION_FAILED;
        }
    }

    return  return_val;
}

static uint32_t X_NDS_SetDeviceInformation(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           void *priv,
                                           void *request_handle)
{
    STATUS status = NOT_OK;
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const DOMString str = SYSTEMUTIL_XML_Node_getLocalName(action_request);
    const UMS_String device_info_type = NULL;
    const UMS_String device_info_value = NULL;
    ULONG difference = 0;
    USHORT str_len = 0;

    str_len = strnlen_s((const char *)str, UMS_CDS_MAX_ACTION_NAME_LEN);
    if ((str != NULL) && (EOK == strncmp_s("X_NDS_SetDeviceInformation", UMS_CDS_MAX_ACTION_NAME_LEN,
                 (char*)str, str_len, (int *)&difference)) && (difference == 0))
    {
        device_info_type = UMS_IXML_NodeGetChildElementValue(action_request,
                                     (const UMS_String )("X_DeviceInfoType"));
        device_info_value = UMS_IXML_NodeGetChildElementValue(action_request,
                                   (const UMS_String )("X_DeviceInfoValue"));

        if ((device_info_type == NULL) || (device_info_value == NULL))
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                   "Device Information is NULL \n"));
            return_val = UMS_DM_SOAP_E_ACTION_FAILED;
        }
        else
        {
            return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;

            if ((status = X_NDS_SendSetFriendlyNameDescriptor((UBYTE *)device_info_value, priv)) == OK)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " Success "));
                return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;
            }
            else if (status == ILLEGAL_PARAMETER)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " invalid arguments "));
                return_val = UMS_DM_SOAP_E_INVALID_ARG_VALUE;
            }
            else
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " Not able to send Payload "));
                return_val = UMS_DM_SOAP_E_ACTION_FAILED;
            }

            if (UMS_DM_SOAP_E_ACTION_SUCCESS == return_val)
            {
                if (!SYSTEM_STATUS_IS_OK(UMS_DM_AppendNewChildElementNS(action_result,
                                           (uint8_t*)"vx:X_NDS_SetDeviceInformationResponse",
                                           (uint8_t*)"xmlns:vx",
                                           (uint8_t*)UMS_DM_CDS_SERVICE_NAMESPACE_URI_2,
                                           NULL)))
                {
                    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                        " UMS_DM_Vactions Failed to create <X_NDS_SetDeviceInformationResponse> element.\n"));
                }
                else if (UMS_CDS_SendVendorActionResp(request_handle,
                                                 action_result,
                                                 (uint32_t)return_val)
                                                 != UMS_CDS_STATUS_OK)
                {
                    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                        " UMS_DM_Vactions: Response not Sent "));
                    return_val = UMS_DM_SOAP_E_ACTION_FAILED;
                }
                else
                {
                    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                        " UMS_DM_Vactions: Response Sent, request_handle[%x]", request_handle));
                }
            }
        }
    }
    return  return_val;
}

static uint32_t X_NDS_SetPlaybackPin(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           void *priv,
                                           void *request_handle)
{
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    STATUS status = ERROR;
    const DOMString action_name = SYSTEMUTIL_XML_Node_getLocalName(action_request);
    const UMS_String playback_pin = NULL;
    ULONG difference = 0;
    USHORT str_len = 0;

    str_len = strnlen_s((const char *)action_name, UMS_CDS_MAX_ACTION_NAME_LEN);
    if ((action_name != NULL) && (EOK == strncmp_s("X_NDS_SetPlaybackPin", UMS_CDS_MAX_ACTION_NAME_LEN,
                 (char*)action_name, str_len, (int *)&difference)) && (difference == 0))
    {
        return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;
        playback_pin = UMS_IXML_NodeGetChildElementValue(action_request,
            (const UMS_String )("PlaybackPin"));
        if (playback_pin == NULL)
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                   "playback pin is NULL \n"));
            return_val = UMS_DM_SOAP_E_ACTION_FAILED;
        }
        else
        {
            status = X_NDS_SendSetPlaybackPinDescriptor((UBYTE *)playback_pin, request_handle);
            if (OK != status)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                   "Not able to send Payload \n"));
                return_val = UMS_DM_SOAP_E_ACTION_FAILED;
            }
        }
    }
    return  return_val;
}

static uint32_t X_NDS_GetOfferDetails(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_result,
                                      void *priv,
                                      void *request_handle)
{
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const DOMString str = SYSTEMUTIL_XML_Node_getLocalName(action_request);
    const UMS_String offer_id = NULL;
    const UMS_String program_code = NULL;
    const UMS_String fecm_string = NULL;
    ULONG difference = 0;
    USHORT str_len = 0;

    str_len = strnlen_s((const char *)str, UMS_CDS_MAX_ACTION_NAME_LEN);
    if ((str != NULL) && (EOK == strncmp_s("X_NDS_GetOfferDetails",
                UMS_CDS_MAX_ACTION_NAME_LEN, (char*)str, str_len, (int *)&difference))
            && (difference == 0))
    {
        offer_id = UMS_IXML_NodeGetChildElementValue(action_request,
                                    (const UMS_String )("OfferId"));
        program_code = UMS_IXML_NodeGetChildElementValue(action_request,
                                    (const UMS_String )("ScheduledProgramCode"));
        fecm_string = UMS_IXML_NodeGetChildElementValue(action_request,
                                    (const UMS_String)("OfferPayload"));

        if ((NULL == offer_id) || (NULL == program_code) || (NULL == fecm_string))
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                   "Offer Details is NULL"));
            return_val = UMS_DM_SOAP_E_INVALID_ARG_VALUE;
        }
        else
        {
            if (OK == X_NDS_SendGetOfferDetails(offer_id, program_code,
                    fecm_string, request_handle))
            {
                return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " Not able to send Payload "));
                return_val = UMS_DM_SOAP_E_ACTION_FAILED;
            }
        }
    }
    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                   "X_NDS_GetOfferDetails: %d", return_val));
    return  return_val;
}

static uint32_t X_NDS_GetDeviceInformation(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           void *priv,
                                           void *request_handle)
{
    uint32_t return_val = UMS_DM_SOAP_E_INVALID_ACTION;
    const DOMString action_name = SYSTEMUTIL_XML_Node_getLocalName(action_request);
    const UMS_String device_info_type = NULL;
    ULONG difference = 0;
    USHORT str_len = 0;

    str_len = strnlen_s((const char *)action_name, UMS_CDS_MAX_ACTION_NAME_LEN);
    if ((action_name != NULL) && (str_len != 0) && 
        (EOK == strncmp_s("X_NDS_GetDeviceInformation", UMS_CDS_MAX_ACTION_NAME_LEN,
                 (char*)action_name, str_len, (int *)&difference)) && (difference == 0))
    {
        device_info_type = UMS_IXML_NodeGetChildElementValue(action_request,
                                     (const UMS_String )("X_DeviceInfoType"));

        if (device_info_type != NULL)
        {
            if (OK == X_NDS_SendGetDeviceInformation(device_info_type, request_handle))
            {
                return_val = UMS_DM_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
                    " Not able to send Payload "));
                return_val = UMS_DM_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                "Device Information is NULL \n"));
            return_val = UMS_DM_SOAP_E_ACTION_FAILED;
        }
    }

    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                   "X_NDS_GetDeviceInformation: %d", return_val));
    return  return_val;
}



/** @brief Function to register the VendorDefinedAction.
  * @param [in] void
  * @return OK / NOT_OK
  */

STATUS Ums_Dm_CDS_Vendor_Action_Init(void)
{
    STATUS status = OK;
    SYSTEM_STATUS reg_Status;

    reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_GetDeviceLanguage",
                                     NULL,
                                     X_NDS_GetDeviceLanguage);

    if ( reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction FAILED to register X_NDS_GetDeviceLanguage reg_Status = %x ", reg_Status));
    }

    reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_GetDeviceMode",
                                     NULL,
                                     X_NDS_GetDeviceMode);

    if ( reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction FAILED to register X_NDS_GetDeviceMode  reg_Status = %x ", reg_Status));
    }

     reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_GetSTBBouquetID",
                                     NULL,
                                     X_NDS_GetSTBBouquetID);

    if ( reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction  FAILED to register X_NDS_GetSTBBouquetID FAILED reg_Status = %x ", reg_Status));
    }

    reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_SetDeviceInformation",
                                     NULL,
                                     X_NDS_SetDeviceInformation);

    if ( reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction FAILED to register X_NDS_SetDeviceInformation reg_Status = %x ", reg_Status));
    }

    reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_SetPlaybackPin",
                                     NULL,
                                     X_NDS_SetPlaybackPin);

    if ( reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction FAILED to register X_NDS_SetPlaybackPin reg_Status = %x ", reg_Status));
    }

    reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_GetOfferDetails",
                                         NULL,
                                         X_NDS_GetOfferDetails);

    if (reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction FAILED to register X_NDS_GetOfferDetails reg_Status = %x ", reg_Status));
    }

    reg_Status = UMS_CDS_RegisterVendorAction("X_NDS_GetDeviceInformation",
                                     NULL,
                                     X_NDS_GetDeviceInformation);

    if (reg_Status != UMS_CDS_STATUS_OK)
    {
        status = NOT_OK;
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,__FUNCTION__,
            " UMS_CDS_RegisterVendorAction FAILED to register X_NDS_GetDeviceInformation reg_Status = %x ", reg_Status));
    }

    return status;
}


/* This function appends a new child element with a given namespace, e.g.
 *
 * <p:element_name xmlns:p="http://mynamespace.com"/>
 * <element_name xmlns="http://mynamespace.com"/>
 */

SYSTEM_STATUS UMS_DM_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                          const DOMString element_name,
                                          const DOMString attr_ns_node_name,
                                          const DOMString attr_ns_value,
                                          SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS retval;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc;

    /* Get pointer to owner document of parent node. */
    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    /* To fully populate the metadata in the XML DOM tree we should
     * explicitly set the namespace on each element and attribute. The
     * XML library does not require us to do this. However certain SSM
     * calls assume the metadata is present on the top level element.
     *
     * Therefore we set the namespace on the element here. Note that
     * we do not set the namespace on the namespace attribute, as in
     * the case where we are setting the default namespace there is no
     * namespace (and this would cause a segfault).
     */
    retval = SYSTEMUTIL_XML_Document_createElementNS(parent_doc,
                                                     attr_ns_value,
                                                     element_name,
                                                     &new_element_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = SYSTEMUTIL_XML_Element_setAttribute(new_element_node,
                                                     attr_ns_node_name,
                                                     attr_ns_value);

        if (SYSTEM_STATUS_IS_OK(retval))
        {
            retval = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                (SYSTEMUTIL_XML_Node_t)new_element_node);

            if (SYSTEM_STATUS_IS_OK(retval) && (new_element != NULL))
            {
                *new_element = new_element_node;
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(retval) &&
        (new_element_node != NULL))
    {
        SYSTEMUTIL_XML_Element_free(new_element_node);
    }

    return retval;
}


/* This function adds the following to an existing parent node:
 *
 * <element_name>text</element_name>
 */
SYSTEM_STATUS UMS_DM_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                          const DOMString element_name,
                                          const DOMString text,
                                          SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEMUTIL_XML_Element_t new_element_node;
    SYSTEM_STATUS retval = UMS_DM_AppendNewChildElement(parent_node,
                                                          element_name,
                                                          &new_element_node);

    if ((SYSTEM_STATUS_IS_OK(retval)) &&
        (text != NULL))
    {
        retval = UMS_DM_AppendNewTextNode(new_element_node, text);

        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            SYSTEMUTIL_XML_Element_free(new_element_node);
        }
    }

    if ((SYSTEM_STATUS_IS_OK(retval)) &&
        (new_element != NULL))
    {
        *new_element = new_element_node;
    }

    return retval;
}


/* This function appends a text node to an existing element node */
SYSTEM_STATUS UMS_DM_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                         const DOMString text)
{
    SYSTEMUTIL_XML_Text_t text_node;
    SYSTEMUTIL_XML_Document_t owner_document =
        SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);

    SYSTEM_STATUS retval = SYSTEMUTIL_XML_Document_createTextNode(
                                          owner_document,
                                          text,
                                          (SYSTEMUTIL_XML_Node_t *)&text_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = SYSTEMUTIL_XML_Node_appendChild(
                                     (SYSTEMUTIL_XML_Node_t)parent_node,
                                     (SYSTEMUTIL_XML_Node_t)text_node);

        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            /* there is no dedicated text node free function */
            SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)text_node);
        }
    }

    return retval;
}


/* The following function appends a new child element to an existing
 * parent node. */
SYSTEM_STATUS UMS_DM_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                             const DOMString element_name,
                                             SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t owner_document =
                                    SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    SYSTEM_STATUS retval = SYSTEMUTIL_XML_Document_createElement(owner_document,
                                              element_name,
                                              &new_element_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                     (SYSTEMUTIL_XML_Node_t)new_element_node);

        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            SYSTEMUTIL_XML_Element_free(new_element_node);
        }
    }

    if (SYSTEM_STATUS_IS_OK(retval) &&
        (new_element != NULL))
    {
        *new_element = new_element_node;
    }

    return retval;
}

