/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */


/***************************************************************************
 *          Includes
 ***************************************************************************/

#include <string.h>

#include <ncm_common.h>
#include <ncm_server_util.h>
#include <ncm_server_main.h>
#include <ncm_server_wanip.h>
#include <ncm_server_ip.h>
#include <ncm_server_portmapping.h>
#include <ncm_server_portmapping_mng.h>

#include <ncm_server_igd_client_wanip.h>
#include <ncm_server_igd_client_interface.h>
#include <ncm_server_igd_client.h>

#include <ncm_xml.h>

#include <ssm_upnp_client.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define ARRAY_SIZE(array)    (sizeof(array)/sizeof(array[0]))

#define ACTION_PREFIX                               "u:"
#define ACTION_GET_EXTERNAL_IP_ADDRESS              "GetExternalIPAddress"
#define ACTION_ADD_PORT_MAPPING                     "AddPortMapping"
#ifndef NCM_WANIPCONNECTION_VERSION_1
#define ACTION_ADD_ANY_PORT_MAPPING                 "AddAnyPortMapping"
#endif
#define ACTION_GET_GENERIC_PORT_MAPPING_ENTRY       "GetGenericPortMappingEntry"
#define ACTION_DELETE_PORT_MAPPING                  "DeletePortMapping"
#define ACTION_GET_STATUS_INFO                      "GetStatusInfo"

/* Arguments given for an ation and their responce*/
#define ACTION_VARIABLE_EXTERNAL_IP_ADDRESS          "NewExternalIPAddress"
#define ACTION_VARIABLE_REMOTE_HOST                  "NewRemoteHost"
#define ACTION_VARIABLE_EXTERNAL_PORT                "NewExternalPort"
#define ACTION_VARIABLE_RESERVERD_PORT               "NewReservedPort"
#define ACTION_VARIABLE_PROTOCOL                     "NewProtocol"
#define ACTION_VARIABLE_INTERNAL_PORT                "NewInternalPort"
#define ACTION_VARIABLE_INTERNAL_CLIENT              "NewInternalClient"
#define ACTION_VARIABLE_ENABLED                      "NewEnabled"
#define ACTION_VARIABLE_PORT_MAPPING_DESCRIPTION     "NewPortMappingDescription"
#define ACTION_VARIABLE_LEASE_DURATION               "NewLeaseDuration"
#define ACTION_VARIABLE_PORT_MAPPING_INDEX           "NewPortMappingIndex"
#define ACTION_VARIABLE_CONNECTION_STATUS            "NewConnectionStatus"
#define ACTION_VARIABLE_LAST_CONNECTION_ERROR        "NewLastConnectionError"
#define ACTION_VARIABLE_UPTIME                       "NewUptime"

/* Event gives the STATE variables*/
#define STATE_VARIABLE_EXTERNAL_IP_ADDRESS          "ExternalIPAddress"
#define STATE_VARIABLE_CONNECTION_STATUS            "ConnectionStatus"

#define NCM_IP_ADDRESS_STR_LEN                      (16U)
#define NCM_PORT_MAPPING_PROTOCOL_STR_LEN           (4U)
#define NCM_PORT_MAPPING_DESCR_SIZE                 (256U)

#define NCM_PORT_MAPPING_DEFAULT_EXTERNAL_PORT    ((NCM_Port_t)49501U)
#ifdef NCM_WANIPCONNECTION_VERSION_1
#define NCM_PORT_MAPPING_MAX_NB_RETRIALS    (10U)
#endif
#define NCM_PORTMAPPING_LEASE_DURATION_RECOMMENDED      (3600U)     /* Port mapping lease duration recommended in UPnP WANIPConnection V2 service. */

#define NCM_PORT_MAPPING_PROTOCOL_TCP    "TCP"
#define NCM_PORT_MAPPING_PROTOCOL_UDP    "UDP"

/* WANIPConnectionService (WCS) error codes. */
#define WCS_E_INVALID_ARGS                              (402)
#define WCS_E_ACTION_FAILED                             (501)
#define WCS_E_WILDCARD_NOT_PERMITTED_IN_SRC_IP          (715)
#define WCS_E_WILDCARD_NOT_PERMITTED_IN_EXT_PORT        (716)
#define WCS_E_CONFLICT_IN_MAPPING_ENTRY                 (718)
#define WCS_E_SAME_PORT_VALUES_REQUIRED                 (724)
#define WCS_E_ONLY_PERMANENT_LEASES_SUPPORTED           (725)
#define WCS_E_REMOTE_HOST_ONLY_SUPPORTS_WILDCARD        (726)
#define WCS_E_EXTERNAL_PORT_ONLY_SUPPORTS_WILDCARD      (726)
#define WCS_E_SPECIFIED_ARRAY_INDEX_INVALID             (713)
#define WCS_E_NO_SUCH_ENTRY_IN_ARRAY                    (714)

/* WANIPConnectionService (WCS) Connection Status. */
#define WCS_CONNECTION_STATUS_UNCONFIGURED          "Unconfigured"
#define WCS_CONNECTION_STATUS_CONNECTING            "Connecting"
#define WCS_CONNECTION_STATUS_CONNECTED             "Connected"
#define WCS_CONNECTION_STATUS_PENDING_DISCONNECT    "PendingDisconnect"
#define WCS_CONNECTION_STATUS_DISCONNECTING         "Disconnecting"
#define WCS_CONNECTION_STATUS_DISCONNECTED          "Disconnected"

/* WANIPConnectionService (WCS) Last Connection Error. */
#define WCS_LAST_CONNECTION_ERROR_NONE                      "ERROR_NONE"
#define WCS_LAST_CONNECTION_ERROR_COMMAND_ABORTED           "ERROR_COMMAND_ABORTED"
#define WCS_LAST_CONNECTION_ERROR_NOT_ENABLED_FOR_INTERNET  "ERROR_NOT_ENABLED_FOR_INTERNET"
#define WCS_LAST_CONNECTION_ERROR_USER_DISCONNECT           "ERROR_USER_DISCONNECT "
#define WCS_LAST_CONNECTION_ERROR_ISP_DISCONNECT            "ERROR_ISP_DISCONNECT "
#define WCS_LAST_CONNECTION_ERROR_IDLE_DISCONNECT           "ERROR_IDLE_DISCONNECT "
#define WCS_LAST_CONNECTION_ERROR_FORCED_DISCONNECT         "ERROR_FORCED_DISCONNECT"
#define WCS_LAST_CONNECTION_ERROR_NO_CARRIER                "ERROR_NO_CARRIER"
#define WCS_LAST_CONNECTION_ERROR_IP_CONFIGURATION          "ERROR_IP_CONFIGURATION"
#define WCS_LAST_CONNECTION_ERROR_UNKNOWN                   "ERROR_UNKNOWN"

#define LOOKUP_TEXT_LEN    (37U)

#define NCM_SERVER_IGD_WANIP_SERVICE_EVENT_HANDLING_DELAY_MS    (0U)



/***************************************************************************
 *          Extern
 ***************************************************************************/
 
extern ncm_igd_ctx_t g_igd_ctx;


/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct ncm_ssm_action_usertag
{
    SSM_UPNP_ServiceHdl service_handle; /**< SSM UPnP service handle */
    void *priv;                         /**< Private data */
    int32_t error_code;                 /**< UPNP SOAP error code */
    char error_text[LOOKUP_TEXT_LEN];   /**< Text description of error code */
    SYSTEMUTIL_XML_Document_t response; /**< XML response */
    sem_t sem;                          /**< semaphore */
}NCM_SSMAction_UserTag_t;

typedef struct err_code_txt
{
    int32_t err_code;
    const char *err_txt;
}NCM_ErrorCodeText_t;

typedef struct wanip_connection_status
{
    const char *connection_status;
    NCM_WANIP_ConnectionStatus_t  ncm_connection_status;
}NCM_WANIPConnectionStatusMap_t;

typedef struct wanip_last_connection_error
{
    const char *last_connection_error;
    NCM_WANIP_ConnectionError_t  ncm_last_connection_error;
}NCM_WANIPLastConnectionErrorMap_t;

typedef struct
{
    SSM_UPNP_ClientHdl client_handle;
    SSM_UPNP_ServiceHdl service_handle;
    ncm_server_interface_status    * interface;
    SYSTEMUTIL_XML_Document_t    xml_doc;
    size_t    num_var;
    ncm_server_scheduler_alarm_id    alarm_id;
} ncm_igd_service_event_struct_t;


/***************************************************************************
 *          Static variables
 ***************************************************************************/

/* Lookup table for WANIPConnectionService (WCS) error codes mapping. */
static const NCM_ErrorCodeText_t f_wcs_error_lookup[] =
{
    {WCS_E_INVALID_ARGS, "Invalid Args"},
    {WCS_E_ACTION_FAILED, "Action Failed"},
    {WCS_E_WILDCARD_NOT_PERMITTED_IN_SRC_IP, "WildCardNotPermittedInSrcIP"},
    {WCS_E_WILDCARD_NOT_PERMITTED_IN_EXT_PORT, "WildCardNotPermittedInExtPort"},
    {WCS_E_CONFLICT_IN_MAPPING_ENTRY, "ConflictInMappingEntry"},
    {WCS_E_SAME_PORT_VALUES_REQUIRED, "SamePortValuesRequired"},
    {WCS_E_ONLY_PERMANENT_LEASES_SUPPORTED, "OnlyPermanentLeasesSupported"},
    {WCS_E_REMOTE_HOST_ONLY_SUPPORTS_WILDCARD, "RemoteHostOnlySupportsWildcard"},
    {WCS_E_EXTERNAL_PORT_ONLY_SUPPORTS_WILDCARD, "ExternalPortOnlySupportsWildcard"},
    {WCS_E_SPECIFIED_ARRAY_INDEX_INVALID, "SpecifiedArrayIndexInvalid"},
    {WCS_E_NO_SUCH_ENTRY_IN_ARRAY, "NoSuchEntryInArray"},
};

/* Lookup table for WANIPConnectionService (WCS) connection status mapping. */
static const NCM_WANIPConnectionStatusMap_t f_wcs_connection_status_lookup[] =
{
    {WCS_CONNECTION_STATUS_UNCONFIGURED, NCM_WANIP_STATUS_UNCONFIGURED},
    {WCS_CONNECTION_STATUS_CONNECTING, NCM_WANIP_STATUS_CONNECTING},
    {WCS_CONNECTION_STATUS_CONNECTED, NCM_WANIP_STATUS_CONNECTED},
    {WCS_CONNECTION_STATUS_PENDING_DISCONNECT, NCM_WANIP_STATUS_CONNECTED},
    {WCS_CONNECTION_STATUS_DISCONNECTING, NCM_WANIP_STATUS_DISCONNECTING},
    {WCS_CONNECTION_STATUS_DISCONNECTED, NCM_WANIP_STATUS_DISCONNECTED},
};

/* Lookup table for WANIPConnectionService (WCS) connection status mapping. */
static const NCM_WANIPLastConnectionErrorMap_t f_wcs_last_connection_error_lookup[] =
{
    {WCS_LAST_CONNECTION_ERROR_NONE, NCM_WANIP_ERROR_NONE},
    {WCS_LAST_CONNECTION_ERROR_COMMAND_ABORTED, NCM_WANIP_ERROR_COMMAND_ABORTED},
    {WCS_LAST_CONNECTION_ERROR_NOT_ENABLED_FOR_INTERNET, NCM_WANIP_ERROR_NOT_ENABLED_FOR_INTERNET},
    {WCS_LAST_CONNECTION_ERROR_USER_DISCONNECT, NCM_WANIP_ERROR_USER_DISCONNECT},
    {WCS_LAST_CONNECTION_ERROR_ISP_DISCONNECT, NCM_WANIP_ERROR_ISP_DISCONNECT},
    {WCS_LAST_CONNECTION_ERROR_IDLE_DISCONNECT, NCM_WANIP_ERROR_IDLE_DISCONNECT},
    {WCS_LAST_CONNECTION_ERROR_FORCED_DISCONNECT, NCM_WANIP_ERROR_FORCED_DISCONNECT},
    {WCS_LAST_CONNECTION_ERROR_NO_CARRIER, NCM_WANIP_ERROR_NO_CARRIER},
    {WCS_LAST_CONNECTION_ERROR_IP_CONFIGURATION, NCM_WANIP_ERROR_IP_CONFIGURATION},
    {WCS_LAST_CONNECTION_ERROR_UNKNOWN, NCM_WANIP_ERROR_UNKNOWN},
};

/***************************************************************************
 *          Typedefs
 ***************************************************************************/

typedef char NCM_IPAddress_t[NCM_IP_ADDRESS_STR_LEN];
typedef char NCM_PortMappingProtocol_t[NCM_PORT_MAPPING_PROTOCOL_STR_LEN];
typedef char NCM_PortMappingDescription_t[NCM_PORT_MAPPING_DESCR_SIZE];


/***************************************************************************
 *          Private functions declarations
 ***************************************************************************/


/***************************************************************************
 *          Private functions - Tools
 ***************************************************************************/


/***************************************************************************
 *          Private functions
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_igd_client_wanip_free_doc(SYSTEMUTIL_XML_Document_t * doc);

/** Performs a reverse lookup for received error code and gets a complete SRS
 * error code. An unsupported error code is silently returned as it is.
 *
 * @param[in] error - Received UPNP error code.
 *
 * @param[in] error_text - UPNP error text description.
 *
 * @return int32_t - Complete SRS error code or supplied UPNP error code in case
 *  of unsupported error code.
 */
static int32_t ncm_server_igd_client_wanip_reverse_lookup_error_code(int32_t error, const char *error_text)
{
    uint32_t count;
    int32_t err = error;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_reverse_lookup_error_code");

    for (count = 0u; count < ARRAY_SIZE(f_wcs_error_lookup); count++)
    {
        if (((uint32_t)f_wcs_error_lookup[count].err_code & 0xFFFu) == (uint32_t)error)
        {
            if (strncmp(f_wcs_error_lookup[count].err_txt,
                        error_text,
                        LOOKUP_TEXT_LEN) == 0)
            {
                err = f_wcs_error_lookup[count].err_code;
                break;
            }
        }
    }
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return err;
}

static SYSTEM_STATUS ncm_server_igd_client_wanip_lookup_ncm_connection_status(const char * connection_status,
                                                                           NCM_WANIP_ConnectionStatus_t *ncm_connection_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    uint32_t count;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_lookup_ncm_connection_status");

    for (count = 0u; count < ARRAY_SIZE(f_wcs_connection_status_lookup); count++)
    {
        if ( strncmp(connection_status, f_wcs_connection_status_lookup[count].connection_status, LOOKUP_TEXT_LEN) == 0)
        {
            *ncm_connection_status = f_wcs_connection_status_lookup[count].ncm_connection_status;
            l_status = NCM_STATUS_OK;
            break;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_igd_client_wanip_lookup_ncm_last_connection_error(const char * last_connection_error,
                                                                           NCM_WANIP_ConnectionError_t *ncm_last_connection_error)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    uint32_t count;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_lookup_ncm_last_connection_error");

    for (count = 0u; count < ARRAY_SIZE(f_wcs_last_connection_error_lookup); count++)
    {
        if ( strncmp(last_connection_error, f_wcs_last_connection_error_lookup[count].last_connection_error, LOOKUP_TEXT_LEN) == 0)
        {
            *ncm_last_connection_error = f_wcs_last_connection_error_lookup[count].ncm_last_connection_error;
            l_status = NCM_STATUS_OK;
            break;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static void ncm_server_igd_client_wanip_service_event_alarm_cb(ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_igd_service_event_struct_t * l_service_event_struct = NULL;
    SSM_UPNP_ServiceHdl l_service_handle;
    ncm_server_interface_status *l_interface = NULL;
    SYSTEMUTIL_XML_Document_t l_xml_values = NULL;
    size_t l_num_var;                                  
    SYSTEMUTIL_XML_Element_t l_top = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t l_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    const DOMString l_node_name = NULL;
    const DOMString l_value = NULL;
    NCM_WANIP_ConnectionStatus_t l_connection_status;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_service_event_alarm_cb");

    NCM_COMMON_ASSERT(user_ctx != NULL);

    l_service_event_struct = (ncm_igd_service_event_struct_t *)user_ctx;

    /* Initialize. */
    l_service_handle = l_service_event_struct->service_handle;
    l_interface = l_service_event_struct->interface;
    l_xml_values = l_service_event_struct->xml_doc;
    l_num_var = l_service_event_struct->num_var;

    NCM_LOG_INFO(("NCM IGD - Received events for interface \"%s\".",
            l_interface->Name));

    l_top = NCM_XML_doc_getFirstElement(l_xml_values);
    if (l_top == NULL)
    {
        NCM_LOG_ERROR(("No XML element in action response"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Check the changed state variables and take actions */

    l_element = NCM_XML_doc_getFirstElement((SYSTEMUTIL_XML_Document_t)l_top);
    while (l_num_var > 0)
    {
        if (l_element == SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE)
        {
            NCM_LOG_ERROR(("No element found"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        l_node = NCM_XML_node_getFirstChildNode((SYSTEMUTIL_XML_Node_t)l_element);
        if (l_node == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_ERROR(("No child node found"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        l_node_name = NCM_XML_node_getNodeName(l_node);
        if (l_node_name == NULL)
        {
            NCM_LOG_ERROR(("No node name found"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        NCM_LOG_INFO(("Node name: %s.", (const char *)l_node_name));

        if (NULL != ncm_dstrstr(l_node_name, NCM_CONST_DOMSTRING(STATE_VARIABLE_EXTERNAL_IP_ADDRESS)))
        {
            /* NewExternalIPAddress */

            /* A new IP configuration is available in this interface. */
            (void)ncm_server_portmapping_mng_handle_wanip_up_event(l_interface->Name);
        }
        else if (NULL != ncm_dstrstr(l_node_name, NCM_CONST_DOMSTRING(STATE_VARIABLE_CONNECTION_STATUS)))
        {
            /* NewConnectionStatus */
            l_value = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_element, 
                                                        l_node_name);
            if (l_value != NULL)
            {
                l_status = ncm_server_igd_client_wanip_lookup_ncm_connection_status((const char *)l_value, &l_connection_status);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Unknown ConnectionStatus: %#x", l_status));
                    goto Error;
                }
        
                /* Generate a NCM event corresponding to this IGD event (Connection status changed) value. */
                switch(l_connection_status)
                {
                    case NCM_WANIP_STATUS_CONNECTED:
                    {
                        /* A new IP configuration is available in this interface. */
                        ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP);
                        break;
                    }
                    case NCM_WANIP_STATUS_DISCONNECTING:
                    {
                        /* The IP config is no more available. NCM event must be sent only once! */
                        ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN);
                        break;
                    }
                    case NCM_WANIP_STATUS_DISCONNECTED:
                    case NCM_WANIP_STATUS_UNCONFIGURED:
                    case NCM_WANIP_STATUS_CONNECTING:
                        /* Such event are currently not handled. */
                        break;
                    default:
                    {
                        /* Wrong event received. */
                        NCM_LOG_ERROR(("NCM IGD - Received wrong event %#x for IGD service handle (%d).",
                                l_connection_status,
                                l_service_handle));
                        break;
                    }
                }
            }
        }
        else
        {
            NCM_LOG_INFO(("Unhandled State Variable, %s.", (const char *)l_node_name));
        }

        /* Get the next element */
        l_element = NCM_XML_node_getNextElement((SYSTEMUTIL_XML_Node_t)l_element);

        l_num_var--;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_values);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_values);
    ncm_server_free( (void **)&l_service_event_struct, "ncm_igd_service_event_struct_t");
    NCM_LOG_FN_EXIT(l_status);
}

static void ncm_server_igd_client_wanip_service_event_cb(SSM_UPNP_ClientHdl handle,
                                  SSM_UPNP_ServiceHdl service_handle,
                                  SSM_UPNP_UserTag user_tag,
                                  size_t num_var,
                                  SYSTEMUTIL_XML_Document_t xml_values)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_interface = NULL;
    ncm_igd_service_event_struct_t * l_service_event_struct = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_service_event_cb");

    NCM_LOG_INFO(("Number of state variables evented, num_var: %#x", num_var));

    /* Get the corresponding interface. */
    l_interface = (ncm_server_interface_status *)user_tag;
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("NCM IGD - Could not find interface for IGD service handle (%d).",
                service_handle));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    NCM_LOG_INFO(("NCM IGD - Received events for interface \"%s\".",
            l_interface->Name));

    if (xml_values == SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("NULL XML Document"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    l_status = ncm_server_alloc( (void **)&l_service_event_struct, sizeof(*l_service_event_struct), "ncm_igd_service_event_struct_t");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to allocate ncm_igd_service_event_struct_t."));
        goto Error;
    }

    l_service_event_struct->client_handle = handle;
    l_service_event_struct->service_handle = service_handle;
    l_service_event_struct->interface = l_interface;
    l_service_event_struct->xml_doc = xml_values;
    l_service_event_struct->num_var = num_var;

    /* To avoid deadlock (SSM APIs), schedule a task for service event handling in separate thread */
    l_status = ncm_server_main_scheduler_add_alarm(
            NCM_SERVER_IGD_WANIP_SERVICE_EVENT_HANDLING_DELAY_MS,
            ncm_server_igd_client_wanip_service_event_alarm_cb,
            0U,
            (void *)l_service_event_struct,
            &l_service_event_struct->alarm_id);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR((NCM_IGD_STR " Unable to schedule the service event handling process task: %#x.", l_status));
        goto Error;
    }

    /* Make xml doc not to be freed */
    xml_values = NULL;
Error:
    (void)ncm_server_igd_client_wanip_free_doc(&xml_values);
    NCM_LOG_FN_EXIT(l_status);
}

/** Notification that a response to a UPNP action has been received.
 *
 * This callback needs to be registered with SSM.
 *
 * @param[in] handle - Handle of the registered UPNP client.
 *
 * @param[in] service_handle - SSM UPnP service handle.
 *
 * @param[in] user_tag - SSM UPnP user tag.
 *
 * @param[in] ret_status - SSM return status.
 *
 * @param[in] error_code - remote UPNP SOAP error code.
 *
 * @param[in] error_text - text associated with error.
 *
 * @param[in] action_result - XML result of the action. Once called,
 * NCM owns this document, so we have to free it in all cases.
 */
static void ncm_server_igd_client_wanip_service_action_cb(SSM_UPNP_ClientHdl handle,
                                  SSM_UPNP_ServiceHdl service_handle,
                                  SSM_UPNP_UserTag user_tag,
                                  SYSTEM_STATUS ret_status,
                                  int32_t error_code,
                                  const char *error_text,
                                  SYSTEMUTIL_XML_Document_t action_result)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t * l_user_tag = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_service_action_cb");

    l_user_tag = (NCM_SSMAction_UserTag_t *)user_tag;

    if (l_user_tag == NULL)
    {
        l_status = NCM_STATUS_FAILURE;
        NCM_LOG_ERROR(("Invalid User Tag"));
        goto Error;
    }

     l_user_tag->service_handle = service_handle;
     l_user_tag->error_code = error_code;

    if (error_text == NULL)
    {
        (void)strncpy(l_user_tag->error_text, "", sizeof(l_user_tag->error_text));
    }
    else
    {
        (void)strncpy(l_user_tag->error_text, error_text, sizeof(l_user_tag->error_text));
    }

    l_user_tag->response = action_result;

    sem_post(&(l_user_tag->sem));

Error:
    NCM_LOG_FN_EXIT(l_status);
}

static SYSTEM_STATUS ncm_server_igd_client_wanip_upnp_client_invoke_action(SSM_UPNP_ClientHdl client_handle,
                                                                           SSM_UPNP_ServiceHdl service_handle,
                                                                           NCM_SSMAction_UserTag_t * user_tag,
                                                                           const char* action_name,
                                                                           SYSTEMUTIL_XML_Document_t * doc)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_upnp_client_invoke_action");

    if (sem_init(&(user_tag->sem), 0, 0U) != 0)
    {
        NCM_LOG_ERROR(("Failed to initialise the semaphore (user_tag->sem)"));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        /* InvokeAction */
        l_status = SSM_UPNP_Client_InvokeAction(client_handle,
                                                service_handle,
                                                (SSM_UPNP_UserTag) user_tag,
                                                action_name,
                                                *doc,
                                                ncm_server_igd_client_wanip_service_action_cb);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("SSM_UPNP_Client_InvokeAction failed: %#x", l_status));
            /* Pased xml doc ownership to SSM */
            *doc = NULL;
            goto Error;
        }
        /* Pased xml doc ownership to SSM */
        *doc = NULL;

        if (sem_wait(&(user_tag->sem)) != 0)
        {
            NCM_LOG_ERROR(("Failed to wait for the semaphore (user_tag->sem)"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

Error:
        if (sem_destroy(&(user_tag->sem)) != 0)
        {
            NCM_LOG_ERROR(("Failed to destroy the semaphore (user_tag->sem)"));
            l_status = NCM_STATUS_FAILURE;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_igd_client_wanip_free_doc(SYSTEMUTIL_XML_Document_t * doc)
{
    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_free_doc");

    if (*doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(*doc);
        *doc = NULL;
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return NCM_STATUS_OK;
}


static SYSTEMUTIL_XML_Element_t ncm_server_igd_client_wanip_get_and_validate_action_response(
                                                  SYSTEMUTIL_XML_Document_t doc,
                                                  int32_t *error,
                                                  const char *error_text,
                                                  const DOMString action)
{
    SYSTEMUTIL_XML_Element_t top = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    const DOMString l_received_action;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_and_validate_action_response");

    if (error != NULL)
    {
        if (doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
        {
            top = NCM_XML_doc_getFirstElement(doc);
            if (top == SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE)
            {
                NCM_LOG_ERROR(("No XML element in action response"));
            }
            else
            {
                l_received_action = SYSTEMUTIL_XML_Node_getLocalName(
                                                        (SYSTEMUTIL_XML_Node_t)top);

                /* Compare on the action string length only, because response string
                 * is terminated with "*Response". */
                if (ncm_dstrncasecmp(action, l_received_action, strlen((const char *)action)) != 0)
                {
                    NCM_LOG_ERROR((": %s received while pending on %sResponse.",
                                   (const char *)l_received_action, (const char *)action));
                }
            }
        }
        else
        {
            if (*error == 0)
            {
                NCM_LOG_ERROR(("UPNP response without XML content or error"));
            }
        }

        *error = ncm_server_igd_client_wanip_reverse_lookup_error_code(*error, error_text);
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return top;
}


/***************************************************************************
 *          Private functions - WAN IP
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_igd_client_wanip_construct_get_status_info_action(SYSTEMUTIL_XML_Document_t * doc)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_construct_get_status_info_action");

    l_status = NCM_XML_CreateDocument(&l_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create XML document : %#x", l_status));
        goto Error;
    }

    l_status = NCM_XML_appendNewChildElement((SYSTEMUTIL_XML_Node_t)l_doc,
                                     NCM_CONST_DOMSTRING(ACTION_PREFIX ACTION_GET_STATUS_INFO),
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create child node : %#x", l_status));
        goto Error;
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        (void)ncm_server_igd_client_wanip_free_doc(&l_doc);
    }

    *doc = l_doc;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_parse_get_status_info_response(SYSTEMUTIL_XML_Document_t action_response,
                                   int32_t * error_code,
                                   const char * error_text,
                                   NCM_WANIP_ConnectionStatus_t * connection_status,
                                   NCM_WANIP_ConnectionError_t * last_connection_error,
                                   uint32_t * uptime)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Element_t l_top = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    const DOMString l_dom_string = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_parse_get_status_info_response");

    NCM_COMMON_ASSERT(error_code != NULL);
    NCM_COMMON_ASSERT(error_text != NULL);

    l_top = ncm_server_igd_client_wanip_get_and_validate_action_response(action_response,
                                                                   error_code,
                                                                   error_text,
                                                                   NCM_CONST_DOMSTRING(ACTION_GET_STATUS_INFO));
    if (*error_code != 0)
    {
        NCM_LOG_ERROR(("Action response returned error, error_code:%#x, error_text:%s", *error_code, error_text));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (l_top == NULL)
    {
        NCM_LOG_ERROR(("No XML element in action response"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (connection_status != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_CONNECTION_STATUS));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No connection status in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        NCM_LOG_INFO(("connection status: %s.", (const char *)l_dom_string));

        l_status = ncm_server_igd_client_wanip_lookup_ncm_connection_status((const char *)l_dom_string, connection_status);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unknown ConnectionStatus: %#x", l_status));
            goto Error;
        }
    }

    if (last_connection_error != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_LAST_CONNECTION_ERROR));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No last connection error in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        NCM_LOG_INFO(("last connection error: %s.", (const char *)l_dom_string));

        l_status = ncm_server_igd_client_wanip_lookup_ncm_last_connection_error((const char *)l_dom_string, last_connection_error);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unknown LastConnectionError: %#x", l_status));
            goto Error;
        }
    }

    if (uptime != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_UPTIME));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No last connection error in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        *uptime = (uint32_t)atoi((const char *)l_dom_string);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_get_connection_status(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_WANIP_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_connection_status");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(connectionStatus != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);

    /* STATUS INFO */

    /* Construct input XML doc for GetStatusInfo */
    l_status = ncm_server_igd_client_wanip_construct_get_status_info_action(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to construct input for GetStatusInfo: %#x", l_status));
        goto Error;
    }

    /* GetStatusInfo */
    l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                     l_wanip_ctx->service_handle,
                                                                     &l_user_tag,
                                                                     ACTION_GET_STATUS_INFO,
                                                                     &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address: %#x", l_status));
        goto Error;
    }

    /* parse XML : get connection status */
    l_status = ncm_server_igd_client_wanip_parse_get_status_info_response(l_user_tag.response,
                                                                              &(l_user_tag.error_code),
                                                                              l_user_tag.error_text,
                                                                              connectionStatus,
                                                                              NULL,
                                                                              NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error in parse of GetStatusInfoResponse: %#x", l_status));
        goto Error;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_get_last_connection_error(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_WANIP_ConnectionError_t * lastConnectionError)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_last_connection_error");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(lastConnectionError != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);

    /* STATUS INFO */

    /* Construct input XML doc for GetStatusInfo */
    l_status = ncm_server_igd_client_wanip_construct_get_status_info_action(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to construct input for GetStatusInfo: %#x", l_status));
        goto Error;
    }

    /* GetStatusInfo */
    l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                     l_wanip_ctx->service_handle,
                                                                     &l_user_tag,
                                                                     ACTION_GET_STATUS_INFO,
                                                                     &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address: %#x", l_status));
        goto Error;
    }

    /* parse XML : get last connection error */
    l_status = ncm_server_igd_client_wanip_parse_get_status_info_response(l_user_tag.response,
                                                                              &(l_user_tag.error_code),
                                                                              l_user_tag.error_text,
                                                                              NULL,
                                                                              lastConnectionError,
                                                                              NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error in parse of GetStatusInfoResponse: %#x", l_status));
        goto Error;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Private functions - Port Mapping
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_igd_client_wanip_parse_get_external_ip_address_response(SYSTEMUTIL_XML_Document_t action_response,
                                   int32_t * error_code,
                                   const char * error_text,
                                   char * ip_address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Element_t l_top = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    const DOMString l_ip_addr = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_parse_get_external_ip_address_response");

    NCM_COMMON_ASSERT(error_code != NULL);
    NCM_COMMON_ASSERT(error_text != NULL);
    NCM_COMMON_ASSERT(ip_address != NULL);

    l_top = ncm_server_igd_client_wanip_get_and_validate_action_response(action_response,
                                                                   error_code,
                                                                   error_text,
                                                                   NCM_CONST_DOMSTRING(ACTION_GET_EXTERNAL_IP_ADDRESS));
    if (*error_code != 0)
    {
        NCM_LOG_ERROR(("Action response returned error, error_code:%#x, error_text:%s", *error_code, error_text));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (l_top == NULL)
    {
        NCM_LOG_ERROR(("No XML element in action response"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Action response arguments do not belong to a namespace */
    l_ip_addr = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_EXTERNAL_IP_ADDRESS));
    if (l_ip_addr == NULL)
    {
        NCM_LOG_ERROR(("No IP Address in action response"));
        l_status = NCM_STATUS_FAILURE;    
        goto Error;
    }

    NCM_LOG_INFO(("External IP Address: %s.", (const char *)l_ip_addr));

    (void)strncpy(ip_address, (const char *)l_ip_addr, NCM_IP_ADDRESS_STR_LEN);
    ip_address[NCM_IP_ADDRESS_STR_LEN-1] = '\0';

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_construct_get_external_ip_address_action(SYSTEMUTIL_XML_Document_t * doc)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_construct_get_external_ip_address_action");

    l_status = NCM_XML_CreateDocument(&l_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create XML document : %#x", l_status));
        goto Error;
    }

    l_status = NCM_XML_appendNewChildElement((SYSTEMUTIL_XML_Node_t)l_doc,
                                     NCM_CONST_DOMSTRING(ACTION_PREFIX ACTION_GET_EXTERNAL_IP_ADDRESS),
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create child node : %#x", l_status));
        goto Error;
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        (void)ncm_server_igd_client_wanip_free_doc(&l_doc);
    }

    *doc = l_doc;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_parse_add_port_mapping_response(SYSTEMUTIL_XML_Document_t action_response,
                                                                             int32_t * error_code,
                                                                             const char * error_text,
                                                                             NCM_Port_t * external_port)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#ifndef NCM_WANIPCONNECTION_VERSION_1
    SYSTEMUTIL_XML_Element_t l_top = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    const DOMString l_external_port = NULL;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_parse_add_port_mapping_response");

    NCM_COMMON_ASSERT(error_code != NULL);
    NCM_COMMON_ASSERT(error_text != NULL);

#ifndef NCM_WANIPCONNECTION_VERSION_1
     l_top = ncm_server_igd_client_wanip_get_and_validate_action_response(action_response,
                                                                   error_code,
                                                                   error_text,
                                                                   NCM_CONST_DOMSTRING(ACTION_ADD_ANY_PORT_MAPPING));
    if (*error_code != 0)
    {
        NCM_LOG_ERROR(("Action response returned error, error_code:%#x, error_text:%s", *error_code, error_text));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (l_top == NULL)
    {
        NCM_LOG_ERROR(("No XML element in action response"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (external_port != NULL)
    {
        l_external_port = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_RESERVERD_PORT));
        if (l_external_port == NULL)
        {
            NCM_LOG_ERROR(("No external port in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        NCM_LOG_INFO(("external port: %s.", (const char *)l_external_port));

        *external_port = (NCM_Port_t)atoi((const char *)l_external_port);
    }
#else  /* NCM_WANIPCONNECTION_VERSION_1 */
    (void)ncm_server_igd_client_wanip_get_and_validate_action_response(action_response,
                                                                   error_code,
                                                                   error_text,
                                                                   NCM_CONST_DOMSTRING(ACTION_ADD_PORT_MAPPING));
    if (*error_code != 0)
    {
        NCM_LOG_INFO(("Action response returned error, error_code:%#x, error_text:%s", *error_code, error_text));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
#endif  /* NCM_WANIPCONNECTION_VERSION_1 */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_construct_add_port_mapping_action(const char * remote_host,
                                                                               NCM_Port_t external_port,
                                                                               const char * protocol,
                                                                               NCM_Port_t internal_port,
                                                                               const char * internal_client,
                                                                               bool isEnabled,
                                                                               const char * description,
                                                                               NCM_Time_t lease_duration,
                                                                               SYSTEMUTIL_XML_Document_t * doc)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t l_action_elem = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_construct_add_port_mapping_action");

    NCM_COMMON_ASSERT(remote_host != NULL);
    NCM_COMMON_ASSERT(protocol != NULL);
    NCM_COMMON_ASSERT(internal_client != NULL);
    NCM_COMMON_ASSERT(description != NULL);

    /* Create XML document */
    l_status = NCM_XML_CreateDocument(&l_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create XML document : %#x", l_status));
        goto Error;
    }

#ifndef NCM_WANIPCONNECTION_VERSION_1
    l_status = NCM_XML_appendNewChildElement((SYSTEMUTIL_XML_Node_t)l_doc,
                                     NCM_CONST_DOMSTRING(ACTION_PREFIX ACTION_ADD_ANY_PORT_MAPPING),
                                     &l_action_elem);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create child node : %#x", l_status));
        goto Error;
    }
#else
    l_status = NCM_XML_appendNewChildElement((SYSTEMUTIL_XML_Node_t)l_doc,
                                     NCM_CONST_DOMSTRING(ACTION_PREFIX ACTION_ADD_PORT_MAPPING),
                                     &l_action_elem);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create child node : %#x", l_status));
        goto Error;
    }
#endif

    /* Add argument nodes */
    l_status = NCM_XML_appendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_REMOTE_HOST),
                                     (const DOMString)remote_host,
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_REMOTE_HOST, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                                 NCM_CONST_DOMSTRING(ACTION_VARIABLE_EXTERNAL_PORT),
                                                 (uint32_t)external_port,
                                                 NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_EXTERNAL_PORT, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_PROTOCOL),
                                     (const DOMString)protocol,
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_PROTOCOL, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                                 NCM_CONST_DOMSTRING(ACTION_VARIABLE_INTERNAL_PORT),
                                                 (uint32_t)internal_port,
                                                 NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_INTERNAL_PORT, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_INTERNAL_CLIENT),
                                     (const DOMString)internal_client,
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_INTERNAL_CLIENT, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                                 NCM_CONST_DOMSTRING(ACTION_VARIABLE_ENABLED),
                                                 isEnabled,
                                                 NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_ENABLED, l_status));
        goto Error;
    }

     l_status = NCM_XML_appendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_PORT_MAPPING_DESCRIPTION),
                                     (const DOMString)description,
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_PORT_MAPPING_DESCRIPTION, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                                 NCM_CONST_DOMSTRING(ACTION_VARIABLE_LEASE_DURATION),
                                                 (uint32_t)lease_duration,
                                                 NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_LEASE_DURATION, l_status));
        goto Error;
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        (void)ncm_server_igd_client_wanip_free_doc(&l_doc);
    }

    *doc = l_doc;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0   /* Unused. */
static SYSTEM_STATUS ncm_server_igd_client_wanip_set_external_port_value(SYSTEMUTIL_XML_Document_t doc,
                                                                      uint32_t external_port)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_set_external_port_value");

    NCM_COMMON_ASSERT(doc != NULL);

    l_node = NCM_XML_node_getChildNode((SYSTEMUTIL_XML_Node_t)doc, 
                               NCM_CONST_DOMSTRING(ACTION_VARIABLE_EXTERNAL_PORT));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get child node : %#x", l_status));
        goto Error;
    }

    /* Set External Port Value */
    l_status = NCM_XML_elementSetAttributeUInt((SYSTEMUTIL_XML_Element_t)l_node,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_REMOTE_HOST),
                                     (uint32_t)external_port);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to set External Port Value: %#x", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


static SYSTEM_STATUS ncm_server_igd_client_wanip_construct_get_generic_port_mapping_entry_action(SYSTEMUTIL_XML_Document_t * doc,
                                                                                           uint32_t port_mapping_index)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t l_action_elem = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_construct_get_generic_port_mapping_entry_action");

    l_status = NCM_XML_CreateDocument(&l_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create XML document : %#x", l_status));
        goto Error;
    }

    l_status = NCM_XML_appendNewChildElement((SYSTEMUTIL_XML_Node_t)l_doc,
                                     NCM_CONST_DOMSTRING(ACTION_PREFIX ACTION_GET_GENERIC_PORT_MAPPING_ENTRY),
                                     &l_action_elem);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create child node : %#x", l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                                 NCM_CONST_DOMSTRING(ACTION_VARIABLE_PORT_MAPPING_INDEX),
                                                 port_mapping_index,
                                                 NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_PORT_MAPPING_INDEX, l_status));
        goto Error;
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        (void)ncm_server_igd_client_wanip_free_doc(&l_doc);
    }

    *doc = l_doc;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_parse_get_generic_port_mapping_entry_response(SYSTEMUTIL_XML_Document_t action_response,
                                                                               int32_t * error_code,
                                                                               const char * error_text,
                                                                               char * remote_host,
                                                                               NCM_Port_t * external_port,
                                                                               char * protocol,
                                                                               NCM_Port_t * internal_port,
                                                                               char * internal_client,
                                                                               bool * isEnabled,
                                                                               char * description,
                                                                               NCM_Time_t * lease_duration)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Element_t l_top = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    const DOMString l_dom_string = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_parse_get_generic_port_mapping_entry_response");

    NCM_COMMON_ASSERT(error_code != NULL);
    NCM_COMMON_ASSERT(error_text != NULL);

    l_top = ncm_server_igd_client_wanip_get_and_validate_action_response(action_response,
                                                                   error_code,
                                                                   error_text,
                                                                   NCM_CONST_DOMSTRING(ACTION_GET_GENERIC_PORT_MAPPING_ENTRY));
    if (*error_code != 0)
    {
        NCM_LOG_INFO(("Action response returned error, error_code:%#x, error_text:%s", *error_code, error_text));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (l_top == NULL)
    {
        NCM_LOG_ERROR(("No XML element in action response"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (remote_host != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_REMOTE_HOST));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No remote host in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("remote host: %s.", (const char *)l_dom_string));

        (void)strncpy(remote_host, (const char *)l_dom_string, NCM_IP_ADDRESS_STR_LEN);
        remote_host[NCM_IP_ADDRESS_STR_LEN-1] = '\0';
    }

    if (external_port != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_EXTERNAL_PORT));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No external port in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("external port: %s.", (const char *)l_dom_string));

        *external_port = (NCM_Port_t)atoi((const char *)l_dom_string);
    }

    if (protocol != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_PROTOCOL));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No protocol in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("protocol: %s.", (const char *)l_dom_string));

        (void)strncpy(protocol, (const char *)l_dom_string, NCM_PORT_MAPPING_PROTOCOL_STR_LEN);
        protocol[NCM_PORT_MAPPING_PROTOCOL_STR_LEN-1] = '\0';
    }

    if (internal_port != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_INTERNAL_PORT));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No internal port in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("internal port: %s.", (const char *)l_dom_string));

        *internal_port = (NCM_Port_t)atoi((const char *)l_dom_string);
    }

    if (internal_client != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_INTERNAL_CLIENT));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No internal client in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("internal client: %s.", (const char *)l_dom_string));

        (void)strncpy(internal_client, (const char *)l_dom_string, NCM_IP_ADDRESS_STR_LEN);
        internal_client[NCM_IP_ADDRESS_STR_LEN-1] = '\0';
    }

    if (isEnabled != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_ENABLED));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No PortMappingEnabled in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("PortMappingEnabled: %s.", (const char *)l_dom_string));

        *isEnabled = (bool)atoi((const char *)l_dom_string);
    }

    if (description!= NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_INTERNAL_CLIENT));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No PortMappingDescription in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("PortMappingDescription: %s.", (const char *)l_dom_string));

        (void)strncpy(description, (const char *)l_dom_string, NCM_PORT_MAPPING_DESCR_SIZE);
        description[NCM_PORT_MAPPING_DESCR_SIZE-1] = '\0';
    }

    if (lease_duration != NULL)
    {
        l_dom_string = NCM_XML_node_getChildElementValue((SYSTEMUTIL_XML_Node_t)l_top,
                                         NCM_CONST_DOMSTRING(ACTION_VARIABLE_LEASE_DURATION));
        if (l_dom_string == NULL)
        {
            NCM_LOG_ERROR(("No internal port in response"));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO(("internal port: %s.", (const char *)l_dom_string));

        *lease_duration = (NCM_Time_t)atoi((const char *)l_dom_string);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_construct_delete_port_mapping_action(const char * remote_host,
                                                                               NCM_Port_t external_port,
                                                                               const char * protocol,
                                                                               SYSTEMUTIL_XML_Document_t * doc)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Document_t l_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t l_action_elem = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_construct_delete_port_mapping_action");

    NCM_COMMON_ASSERT(remote_host != NULL);
    NCM_COMMON_ASSERT(protocol != NULL);

    /* Create XML document */
    l_status = NCM_XML_CreateDocument(&l_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create XML document : %#x", l_status));
        goto Error;
    }

    l_status = NCM_XML_appendNewChildElement((SYSTEMUTIL_XML_Node_t)l_doc,
                                     NCM_CONST_DOMSTRING(ACTION_PREFIX ACTION_DELETE_PORT_MAPPING),
                                     &l_action_elem);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create child node : %#x", l_status));
        goto Error;
    }

    /* Add argument nodes */
    l_status = NCM_XML_appendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_REMOTE_HOST),
                                     (const DOMString)remote_host,
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_REMOTE_HOST, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNodeUInt((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                                 NCM_CONST_DOMSTRING(ACTION_VARIABLE_EXTERNAL_PORT),
                                                 (uint32_t)external_port,
                                                 NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_EXTERNAL_PORT, l_status));
        goto Error;
    }

    l_status = NCM_XML_appendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_action_elem,
                                     NCM_CONST_DOMSTRING(ACTION_VARIABLE_PROTOCOL),
                                     (const DOMString)protocol,
                                     NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add child node for %s: %#x", ACTION_VARIABLE_PROTOCOL, l_status));
        goto Error;
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        (void)ncm_server_igd_client_wanip_free_doc(&l_doc);
    }

    *doc = l_doc;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_parse_delete_port_mapping_response(SYSTEMUTIL_XML_Document_t action_response,
                                                                             int32_t * error_code,
                                                                             const char * error_text)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_parse_delete_port_mapping_response");

    /*NCM_COMMON_ASSERT(action_response != NULL);*/
    NCM_COMMON_ASSERT(error_code != NULL);
    NCM_COMMON_ASSERT(error_text != NULL);

    (void)ncm_server_igd_client_wanip_get_and_validate_action_response(action_response,
                                                                   error_code,
                                                                   error_text,
                                                                   NCM_CONST_DOMSTRING(ACTION_DELETE_PORT_MAPPING));
    if (*error_code != 0)
    {
        NCM_LOG_INFO(("Action response returned error, error_code:%#x, error_text:%s", *error_code, error_text));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_port_mapping_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_port_mapping_get_capabilities");
    NCM_COMMON_ASSERT(interface != NULL);

    /* The Port Mapping capabilities is always present for an UPnP IGD device. */

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_igd_client_wanip_port_mapping_get_num_entries(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t             * numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;
    int32_t l_error_code = 0;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_port_mapping_get_num_entries");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numEntries != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);
    *numEntries = 0U;

    l_error_code = 0;
    while (l_error_code != WCS_E_SPECIFIED_ARRAY_INDEX_INVALID)
    {
        /* PORT MAPPING ENTRY */

        /* Construct input XML doc for GetGenericPortMappingEntry */
        l_status = ncm_server_igd_client_wanip_construct_get_generic_port_mapping_entry_action(&l_xml_doc,
                                                                                         *numEntries);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to construct input for GetGenericPortMappingEntry: %#x", l_status));
            goto Error;
        }

        /* GetGenericPortMappingEntry */
        l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                         l_wanip_ctx->service_handle,
                                                                         &l_user_tag,
                                                                         ACTION_GET_GENERIC_PORT_MAPPING_ENTRY,
                                                                         &l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get Port Mapping Entry: %#x", l_status));
            goto Error;
        }
        
        /* parse XML : get external ip address */
        l_status = ncm_server_igd_client_wanip_parse_get_generic_port_mapping_entry_response(l_user_tag.response,
                                                                                       &(l_user_tag.error_code),
                                                                                       l_user_tag.error_text,
                                                                                       NULL,
                                                                                       NULL,
                                                                                       NULL,
                                                                                       NULL,
                                                                                       NULL,
                                                                                       NULL,
                                                                                       NULL,
                                                                                       NULL);
        if ( (!SYSTEM_STATUS_IS_OK(l_status)) && (l_user_tag.error_code != WCS_E_SPECIFIED_ARRAY_INDEX_INVALID) )
        {
            NCM_LOG_ERROR(("Error in GetGenericPortMappingEntry response: %#x", l_status));
            goto Error;
        }

        l_error_code = l_user_tag.error_code;

        /* free XMLs */
        l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
            goto Error;
        }

        l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
            goto Error;
        }

        (*numEntries)++;
    }

    (*numEntries)--;

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_port_mapping_get_entries(
                        NCM_SESSION_Handle_t        sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_PortMapping_t         * portMappingEntries,
                        uint32_t                    numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;
    NCM_PortMapping_t l_port_mapping;
    NCM_PortMapping_t * l_port_mapping_addr = NULL;
    NCM_IPAddress_t l_remote_host;
    NCM_Port_t l_external_port = 0U;
    NCM_PortMappingProtocol_t l_pm_protocol;
    NCM_Port_t l_internal_port = 0U;
    NCM_IPAddress_t l_internal_client;
    bool l_pm_enabled = false;
    NCM_PortMappingDescription_t l_pm_desc;
    NCM_Time_t l_pm_lease_duration = 0U;
    uint32_t l_loop_index = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_port_mapping_get_entries");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(portMappingEntries != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);

    for  (l_loop_index = 0U; l_loop_index < numEntries; l_loop_index++)
    {
        memset(&l_port_mapping, 0, sizeof(l_port_mapping));

        /* PORT MAPPING ENTRY */

        /* Construct input XML doc for GetGenericPortMappingEntry */
        l_status = ncm_server_igd_client_wanip_construct_get_generic_port_mapping_entry_action(&l_xml_doc,
                                                                                         l_loop_index);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to construct input for GetGenericPortMappingEntry: %#x", l_status));
            goto Error;
        }
        
        /* GetGenericPortMappingEntry */
        l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                         l_wanip_ctx->service_handle,
                                                                         &l_user_tag,
                                                                         ACTION_GET_GENERIC_PORT_MAPPING_ENTRY,
                                                                         &l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get Port Mapping Entry: %#x", l_status));
            goto Error;
        }

        /* parse XML */
        l_status = ncm_server_igd_client_wanip_parse_get_generic_port_mapping_entry_response(l_user_tag.response,
                                                                                       &(l_user_tag.error_code),
                                                                                       l_user_tag.error_text,
                                                                                       l_remote_host,                                                                                           
                                                                                       &l_external_port,
                                                                                       l_pm_protocol,
                                                                                       &l_internal_port,
                                                                                       l_internal_client,
                                                                                       &l_pm_enabled,
                                                                                       l_pm_desc,
                                                                                       &l_pm_lease_duration);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Error in GetGenericPortMappingEntry response: %#x", l_status));
            goto Error;
        }

        /* Fill values for PM */
        /* RemoteHost */
        l_status = ncm_server_util_ip_address_string_to_sockaddr_storage(l_remote_host,
                                                    &(l_port_mapping.remoteHost));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get remote host address: %#x", l_status));
            goto Error;
        }

        /* ExternalPort */
        l_port_mapping.externalPort = l_external_port;

        /* PortMappingProtocol */
        if (strncmp(l_pm_protocol, NCM_PORT_MAPPING_PROTOCOL_TCP, sizeof(l_pm_protocol)) == 0)
        {
            l_port_mapping.externalPort = NCM_PROTOCOL_TCP;
        }
        else if (strncmp(l_pm_protocol, NCM_PORT_MAPPING_PROTOCOL_UDP, sizeof(l_pm_protocol)) == 0)
        {
            l_port_mapping.externalPort = NCM_PROTOCOL_TCP;
        }
        else
        {
            NCM_LOG_ERROR(("Unhandled Port Mapping Protocol: %s.", l_pm_protocol));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        /* InternalPort */
        l_port_mapping.internalPort = l_internal_port;

        /* InternalClient */
        l_status = ncm_server_util_ip_address_string_to_sockaddr_storage(l_internal_client,
                                                    &(l_port_mapping.internalClient));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get internal client address: %#x", l_status));
            goto Error;
        }

        /* PortMappingDescription */
        strncpy(l_port_mapping.description, l_pm_desc, sizeof(l_port_mapping.description));

        /* PortMappingLeaseDuration */
        l_port_mapping.leaseDuration = l_pm_lease_duration;

        /* Copy the struct */
        l_port_mapping_addr = portMappingEntries + l_loop_index;
        memcpy(l_port_mapping_addr, &l_port_mapping, sizeof(*l_port_mapping_addr));

        /* free XMLs */
        l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
            goto Error;
        }

        l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
            goto Error;
        }
    }
Error:
    (void)ncm_server_igd_client_wanip_free_doc(&(l_xml_doc));
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Add a Port Mapping and return the negotiated port. */
static SYSTEM_STATUS ncm_server_igd_client_wanip_port_mapping_add_entry(
                        NCM_SESSION_Handle_t        sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t   * portMapping,
                        NCM_Port_t                * externalPort,
                        NCM_Time_t                * leaseDuration)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    NCM_IPAddress_t l_ip_address;
    NCM_IPAddress_t l_remote_host;
    NCM_Port_t l_external_port = 0U;
    NCM_PortMappingProtocol_t l_pm_protocol;
    NCM_Port_t l_internal_port = 0U;
    NCM_IPAddress_t l_internal_client;
    bool l_pm_enabled = false;
    NCM_PortMappingDescription_t l_pm_desc;
    NCM_Time_t l_pm_lease_duration = 0U;
    uint32_t l_length = 0U;
#ifdef NCM_WANIPCONNECTION_VERSION_1
    uint32_t l_pm_nb_retrials = 0U;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_port_mapping_add_entry");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(portMapping != NULL);
    NCM_COMMON_ASSERT(externalPort != NULL);
    NCM_COMMON_ASSERT(leaseDuration != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    memset(l_ip_address, 0, sizeof(l_ip_address));
    memset(l_remote_host, 0, sizeof(l_remote_host));
    memset(l_pm_protocol, 0, sizeof(l_pm_protocol));
    memset(l_internal_client, 0, sizeof(l_internal_client));
    memset(l_pm_desc, 0, sizeof(l_pm_desc));    
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);

    /* EXTERNAL IP ADDRESS */

    /* Construct input XML doc for GetExternalIPAddress */
    l_status = ncm_server_igd_client_wanip_construct_get_external_ip_address_action(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to construct input for GetExternalIPAddressAction: %#x", l_status));
        goto Error;
    }

    /* GetExternalIPAddress */
    l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                     l_wanip_ctx->service_handle,
                                                                     &l_user_tag,
                                                                     ACTION_GET_EXTERNAL_IP_ADDRESS,
                                                                     &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address: %#x", l_status));
        goto Error;
    }

    /* parse XML : get external ip address */
    l_status = ncm_server_igd_client_wanip_parse_get_external_ip_address_response(l_user_tag.response,
                                                                              &(l_user_tag.error_code),
                                                                              l_user_tag.error_text,
                                                                              l_ip_address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address: %#x", l_status));
        goto Error;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }
    
    if (strncmp(l_ip_address, "", sizeof(l_ip_address)) == 0)
    {
        NCM_LOG_INFO(("External IP Address not available yet"));
        goto Error;
    }
    NCM_LOG_INFO(("External IP Address \"%s\".", l_ip_address));

    /* PORT MAPPING */

    /* Fill values for PM */
    /* RemoteHost
     * Wildcard value is sent as an empty string, not "0.0.0.0". */
    l_length = sizeof(l_remote_host);
    if (ncm_server_util_is_inaddr_any(&(portMapping->remoteHost)))
    {
        strncpy(l_remote_host, "", l_length);
    }
    else
    {
        l_status = ncm_common_display_sockaddr_storage(&(portMapping->remoteHost),
                                                                l_remote_host,
                                                                l_length);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get remote_host Address: %#x", l_status));
            goto Error;
        }
    }
    NCM_LOG_INFO(("remote_host Address \"%s\".", l_remote_host));

    /* ExternalPort */
    if (portMapping->externalPort == (NCM_Port_t)0U)
    {
        l_external_port = NCM_PORT_MAPPING_DEFAULT_EXTERNAL_PORT;
    }
    else
    {
        l_external_port = portMapping->externalPort;
    }

    /* PortMappingProtocol */
    switch (portMapping->protocol)
    {
        case NCM_PROTOCOL_TCP:
        {
            strncpy(l_pm_protocol, NCM_PORT_MAPPING_PROTOCOL_TCP, sizeof(l_pm_protocol));
            break;
        }
        case NCM_PROTOCOL_UDP:
        {
            strncpy(l_pm_protocol, NCM_PORT_MAPPING_PROTOCOL_UDP, sizeof(l_pm_protocol));
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Unhandled Port Mapping Protocol: %#x.", portMapping->protocol));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }

    /* InternalPort */
    l_internal_port = portMapping->internalPort;

    /* InternalClient */
    l_length = sizeof(l_internal_client);
    l_status = ncm_common_display_sockaddr_storage(&(portMapping->internalClient),
                                                            l_internal_client,
                                                            l_length);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get Internal Client IP Address: %#x", l_status));
        goto Error;
    }

    /* PortMappingEnabled */
    l_pm_enabled = true;

    /* PortMappingDescription */
    strncpy(l_pm_desc, portMapping->description, sizeof(l_pm_desc));

    /* PortMappingLeaseDuration
     * CQ1298378: If the provided lease value is unspecified or infinite, overwrite it with
     * recommended value in UPnP IGD WAN IP service specification.
     * This behavior does not apply to version 1 of the service, which allows static port mapping.
     */
    l_pm_lease_duration = portMapping->leaseDuration;
#ifndef NCM_WANIPCONNECTION_VERSION_1
    if (NCM_PORTMAPPING_LEASE_DURATION_INFINITE == l_pm_lease_duration)
    {
        l_pm_lease_duration = NCM_PORTMAPPING_LEASE_DURATION_RECOMMENDED;
    }
#endif /* !NCM_WANIPCONNECTION_VERSION_1 */


#ifndef NCM_WANIPCONNECTION_VERSION_1
    memset(&l_user_tag, 0, sizeof(l_user_tag));

    /* Construct input XML doc for AddPortMapping */
    l_status = ncm_server_igd_client_wanip_construct_add_port_mapping_action(l_remote_host,
                                                                         l_external_port,
                                                                         l_pm_protocol,
                                                                         l_internal_port,
                                                                         l_internal_client,
                                                                         l_pm_enabled,
                                                                         l_pm_desc,
                                                                         l_pm_lease_duration,
                                                                         &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to construct input for AddPortMapping: %#x", l_status));
        goto Error;
    }

    /* AddPortMapping */
    l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                     l_wanip_ctx->service_handle,
                                                                     &l_user_tag,
                                                                     ACTION_ADD_ANY_PORT_MAPPING,
                                                                     &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add Port Mapping: %#x", l_status));
        goto Error;
    }

    /*parse XML : get error_code updated */
    l_status = ncm_server_igd_client_wanip_parse_add_port_mapping_response(l_user_tag.response,
                                                                       &(l_user_tag.error_code),
                                                                       l_user_tag.error_text,
                                                                       &l_external_port);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error in AddPortMapping response: %#x", l_status));
        goto Error;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }
#else  /* NCM_WANIPCONNECTION_VERSION_1 */
    l_pm_nb_retrials = 0U;
    while (l_pm_nb_retrials <  NCM_PORT_MAPPING_MAX_NB_RETRIALS)
    {
        memset(&l_user_tag, 0, sizeof(l_user_tag));

        /* Construct input XML doc for AddPortMapping */
        l_status = ncm_server_igd_client_wanip_construct_add_port_mapping_action(l_remote_host,
                                                                             l_external_port,
                                                                             l_pm_protocol,
                                                                             l_internal_port,
                                                                             l_internal_client,
                                                                             l_pm_enabled,
                                                                             l_pm_desc,
                                                                             l_pm_lease_duration,
                                                                             &l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to construct input for AddPortMapping: %#x", l_status));
            goto Error;
        }

        /* AddPortMapping */
        l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                         l_wanip_ctx->service_handle,
                                                                         &l_user_tag,
                                                                         ACTION_ADD_PORT_MAPPING,
                                                                         &l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add Port Mapping: %#x", l_status));
            goto Error;
        }

        /*parse XML : get error_code updated */
        l_status = ncm_server_igd_client_wanip_parse_add_port_mapping_response(l_user_tag.response,
                                                                           &(l_user_tag.error_code),
                                                                           l_user_tag.error_text,
                                                                           NULL);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Error in AddPortMapping response: %#x", l_status));
            if (l_user_tag.error_code != WCS_E_CONFLICT_IN_MAPPING_ENTRY)
            {
                goto Error;
            }
        }
        else
        {
            /* PM applied, exit loop */
            break;
        }

        /* free XMLs */
        l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
            goto Error;
        }
    
        l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
            goto Error;
        }

        l_external_port++;
        l_pm_nb_retrials++;
    }
#endif  /* NCM_WANIPCONNECTION_VERSION_1 */

    *externalPort = l_external_port;
    NCM_LOG_INFO(("External Port Mapped: %#x", *externalPort));

    *leaseDuration = l_pm_lease_duration;

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Delete a Port Mapping */
static SYSTEM_STATUS ncm_server_igd_client_wanip_port_mapping_delete_entry(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMapping)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;
    NCM_IPAddress_t l_remote_host;
    NCM_Port_t l_external_port = 0U;
    NCM_PortMappingProtocol_t l_pm_protocol;
    uint32_t l_length = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_port_mapping_delete_entry");

    NCM_COMMON_ASSERT(interface != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    memset(l_remote_host, 0, sizeof(l_remote_host));
    memset(l_pm_protocol, 0, sizeof(l_pm_protocol));
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);

    /* Fill values for PM */
    l_length = sizeof(l_remote_host);
    l_status = ncm_common_display_sockaddr_storage(&(portMapping->remoteHost),
                                                            l_remote_host,
                                                            l_length);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address String: %#x", l_status));
        goto Error;
    }

    /* ExternalPort */
    l_external_port = portMapping->externalPort;

    /* PortMappingProtocol */
    switch (portMapping->protocol)
    {
        case NCM_PROTOCOL_TCP:
        {
            strncpy(l_pm_protocol, NCM_PORT_MAPPING_PROTOCOL_TCP, sizeof(l_pm_protocol));
            break;
        }
        case NCM_PROTOCOL_UDP:
        {
            strncpy(l_pm_protocol, NCM_PORT_MAPPING_PROTOCOL_UDP, sizeof(l_pm_protocol));
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Unhandled Port Mapping Protocol: %#x.", portMapping->protocol));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }

    /* DELETE PORT MAPPING */

    /* Construct input XML doc for DeletePortMapping */
    l_status = ncm_server_igd_client_wanip_construct_delete_port_mapping_action(l_remote_host,
                                                                            l_external_port,
                                                                            l_pm_protocol,
                                                                            &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to construct input for DeletePortMapping: %#x", l_status));
        goto Error;
    }

    /* DeletePortMapping */
    l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                     l_wanip_ctx->service_handle,
                                                                     &l_user_tag,
                                                                     ACTION_DELETE_PORT_MAPPING,
                                                                     &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to Delete Port Mapping: %#x", l_status));
        goto Error;
    }

    /* parse Action response XML */
    l_status = ncm_server_igd_client_wanip_parse_delete_port_mapping_response(l_user_tag.response,
                                                                              &(l_user_tag.error_code),
                                                                              l_user_tag.error_text);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error in DeletePortMapping response: %#x", l_status));
        goto Error;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - IP
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_igd_client_wanip_get_address(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t                addrIndex,
                        NCM_IF_Address_t      * ifAddress,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SSMAction_UserTag_t l_user_tag;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;
    SYSTEMUTIL_XML_Document_t l_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    NCM_WANIP_ConnectionStatus_t l_connection_status;
    NCM_IPAddress_t l_ip_address;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_address");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifAddress != NULL);

    /* Initialise structures and variables */
    memset(&l_user_tag, 0, sizeof(l_user_tag));
    memset(l_ip_address, 0, sizeof(l_ip_address));  
    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);

    /* Get Connection Status */
    l_status = ncm_server_igd_client_wanip_get_connection_status(sessionHandle,
                                                                 interface,
                                                                 &l_connection_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to Get the Connection Status Info: %#x", l_status));
        goto Error;
    }

    if (l_connection_status != NCM_WANIP_STATUS_CONNECTED)
    {
        NCM_LOG_ERROR(("Connection Status is not equal to Connected: %#x", l_connection_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* EXTERNAL IP ADDRESS */

    /* Construct input XML doc for GetExternalIPAddress */
    l_status = ncm_server_igd_client_wanip_construct_get_external_ip_address_action(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to construct input for GetExternalIPAddressAction: %#x", l_status));
        goto Error;
    }

    /* GetExternalIPAddress */
    l_status = ncm_server_igd_client_wanip_upnp_client_invoke_action(g_igd_ctx.client_handle,
                                                                     l_wanip_ctx->service_handle,
                                                                     &l_user_tag,
                                                                     ACTION_GET_EXTERNAL_IP_ADDRESS,
                                                                     &l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address: %#x", l_status));
        goto Error;
    }

    /* parse XML : get external ip address */
    l_status = ncm_server_igd_client_wanip_parse_get_external_ip_address_response(l_user_tag.response,
                                                                              &(l_user_tag.error_code),
                                                                              l_user_tag.error_text,
                                                                              l_ip_address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get External IP Address: %#x", l_status));
        goto Error;
    }

    /* free XMLs */
    l_status = ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free XML doc: %#x", l_status));
        goto Error;
    }
    
    if (strncmp(l_ip_address, "", sizeof(l_ip_address)) == 0)
    {
        NCM_LOG_INFO(("External IP Address not available yet"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    memset(ifAddress, 0, sizeof(NCM_IF_Address_t));

    l_status = ncm_server_util_ip_address_string_to_sockaddr_storage(l_ip_address,
                                                &(ifAddress->address));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to convert the address: %#x", l_status));
        goto Error;
    }

Error:
    (void)ncm_server_igd_client_wanip_free_doc(&l_xml_doc);
    (void)ncm_server_igd_client_wanip_free_doc(&(l_user_tag.response));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_get_nb_addresses(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t              * ifNumAddresses,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Address_t l_address;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_nb_addresses");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifNumAddresses != NULL);

    *ifNumAddresses = 0U;

    l_status = ncm_server_igd_client_wanip_get_address(sessionHandle,
                                                       interface,
                                                       0U,
                                                       &l_address,
                                                       ifFilter);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the address: %#x", l_status));
        goto Error;
    }

    *ifNumAddresses = 1U;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_add_adress(
                        NCM_SESSION_Handle_t      sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t  * ifAddress)
{
    return NCM_STATUS_NOT_SUPPORTED;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_del_address(
                        NCM_SESSION_Handle_t     sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t * ifAddress)
{
    return NCM_STATUS_NOT_SUPPORTED;
}


    /* Flags */
    /* Stats */
    /* MTU */
    /* DHCP ? */

static SYSTEM_STATUS ncm_server_igd_client_wanip_get_gateway(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t     * ifGwAddresse,
                        uint32_t               ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_gateway");

    /* By default, 0 (no address) */
    memset(ifGwAddresse, 0, sizeof(NCM_IF_Address_t));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_get_dns_addresses(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t      * ifPrimaryDNSAddress,
                        NCM_IF_Address_t      * ifSecondaryDNSAddress,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_anip_get_dns_addresses");

    /* By default, 0 (no address) */
    memset(ifPrimaryDNSAddress, 0, sizeof(NCM_IF_Address_t));
    memset(ifSecondaryDNSAddress, 0, sizeof(NCM_IF_Address_t));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_igd_client_wanip_get_addressing_type(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_AddressingType_t * addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_addressing_type");

    /* By default, NCM_ADDRESSING_TYPE_DHCP */
    *addressingType = NCM_ADDRESSING_TYPE_DHCP;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_wanip_get_hw_address(
                        ncm_server_interface_status * interface,
                        NCM_IF_HWAddress_t * HWAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_get_hw_address");

    l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global virtual table
 ***************************************************************************/


static const struct ncm_wanip_vt s_ncm_igd_client_wanip_vt = {
#if 0
    ncm_server_igd_client_wanip_get_capabilities,
#endif
    ncm_server_igd_client_wanip_get_connection_status,
    ncm_server_igd_client_wanip_get_last_connection_error
};


static const struct ncm_ip_vt s_ncm_igd_client_wanip_ip_vt = {
#if 0
    ncm_server_igd_client_wanip_ip_get_capabilities,
    ncm_server_igd_client_wanip_get_addresses,
#endif
    ncm_server_igd_client_wanip_get_nb_addresses,
    ncm_server_igd_client_wanip_get_address,
    ncm_server_igd_client_wanip_add_adress,
    ncm_server_igd_client_wanip_del_address,

    ncm_server_igd_client_wanip_get_gateway,
    ncm_server_igd_client_wanip_get_dns_addresses,
    ncm_server_igd_client_wanip_get_addressing_type
};


static const struct ncm_portmapping_vt s_ncm_igd_client_wanip_portmapping_vt = {
    ncm_server_igd_client_wanip_port_mapping_get_capabilities,
    ncm_server_igd_client_wanip_port_mapping_get_num_entries,
    ncm_server_igd_client_wanip_port_mapping_get_entries,
    ncm_server_igd_client_wanip_port_mapping_add_entry,
    ncm_server_igd_client_wanip_port_mapping_delete_entry
};


/***************************************************************************
 *          Public functions
 ***************************************************************************/


SYSTEM_STATUS ncm_server_igd_client_wanip_interface_init(
        ncm_server_interface_status           * interface,
        const SSM_UPNP_ClientServiceStruct    * service_struct)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_igd_client_interface_wanip_ctx_t * l_wanip_ctx = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_wanip_interface_init");

    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(NULL != service_struct);

    interface->wanip        = &s_ncm_igd_client_wanip_vt;
    interface->ip           = &s_ncm_igd_client_wanip_ip_vt;
    interface->portmapping  = &s_ncm_igd_client_wanip_portmapping_vt;

    l_wanip_ctx = NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface);
    l_wanip_ctx->service_handle = service_struct->service_handle;

    (void)ncm_server_igd_client_wanip_get_hw_address(interface, &(interface->HWAddress));

    /* Subscribe to events on the UPnP service */
    l_status = SSM_UPNP_Client_SubscribeServiceEvents(g_igd_ctx.client_handle,
            l_wanip_ctx->service_handle,
            (SSM_UPNP_UserTag) interface,
            ncm_server_igd_client_wanip_service_event_cb);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to subscribe service events for UPnP service type \"%s\" : %#x.",
                service_struct->service_type,
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


