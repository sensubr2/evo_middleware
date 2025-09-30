/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module has the ssm upnp device implementation prototypes.

*************************************************************************/

#ifndef SSM_UPNP_DEVICE_PRIVATE_H
#define SSM_UPNP_DEVICE_PRIVATE_H

#include "ssm_upnp_private.h"
#include "ssm_upnp_device.h"
#include "ssm_upnp_dm.h"

typedef struct SSM_UPNP_DeviceAction_Tag
{
    SSM_UPNP_DM_HANDLE dm_handle;
    sem_t * p_completion_sem;
    void * cookie;
    int ErrCode;  /*!< @brief The result of the operation. */
    char ErrStr[SSM_UPNP_DEVICE_ERR_STRING_SIZE]; /*!< @brief The error string in case of error. */
    char * ActionName; /*!< @brief The Action Name. */
    char * ServiceID; /*!< @brief The service ID. */
    char * DevUDN; /*!< @brief The device UDN. */
    SYSTEMUTIL_XML_Document_t ActionRequest; /*!< @brief The DOM document describing the action. */
    SYSTEMUTIL_XML_Document_t ActionResult; /*!< @brief The DOM document describing the result of the action. */
} SSM_UPNP_DeviceAction;

typedef struct SSM_UPNP_DMMessage_Tag
{
    SSM_UPNP_DM_HANDLE dm_handle;
    SSM_UPNP_Device * p_device;
} SSM_UPNP_DMMessage;

typedef struct SSM_UPNP_Device_UpnpStringProperty_Tag
{
    SSM_UPNP_DevicePropertyType property;
    uint16_t num_params;
    SYSTEMSTRING_Handle *param;
} SSM_UPNP_Device_UpnpStringProperty;

typedef struct SSM_UPNP_DeviceEvent_Payload_Tag
{
    bool post_on_completion;
    SYSTEM_STATUS * result;
    sem_t * p_completion_sem;
    union {
        SSM_UPNP_Device_UpnpStringProperty upnp_string_property;
        SSM_UPNP_DMMessage dm_msg;
        SSM_UPNP_DeviceAction * action;
        struct Upnp_Subscription_Request * upnp_subs;
    } payload_data;
} SSM_UPNP_DeviceEvent_Payload;

#define SSM_UPNP_DEVICE_EVENT_SUBSCRIPTION_REQUEST  (1U)
#define SSM_UPNP_DEVICE_EVENT_ACTION_REQUEST        (2U)
#define SSM_UPNP_DEVICE_EVENT_STATE_VAR_REQUEST     (3U)
#define SSM_UPNP_DEVICE_EVENT_STOP                  (4U)
#define SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE         (5U)
#define SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE   (6U)
#define SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_REMOVAL (7U)
#define SSM_UPNP_DEVICE_EVENT_INTERFACE_START       (8U)
#define SSM_UPNP_DEVICE_EVENT_INTERFACE_ENABLE      (9U)
#define SSM_UPNP_DEVICE_EVENT_INTERFACE_DISABLE    (10U)
#define SSM_UPNP_DEVICE_EVENT_INTERFACE_STOP       (11U)
#define SSM_UPNP_DEVICE_EVENT_DM_ACTION_REQUEST    (12U)
#define SSM_UPNP_DEVICE_EVENT_SET_DEVICE_STRING_PROPERTY    (13U)
#define SSM_UPNP_DEVICE_EVENT_INTERFACE_ADVERTISE      (14U)


extern uint32_t g_SSM_UPNP_max_rootdevice_count;
extern SSM_UPNP_Device *g_SSM_UPNP_device_list;
extern SSM_UPNP_SemControlledMem g_SSM_UPNP_DeviceMessages;
extern char g_UPnP_Device_Schema[SSM_UPNP_DEVICE_SCHEMA_LEN];
extern char g_Videoscape_Device_Schema[SSM_UPNP_DEVICE_SCHEMA_LEN];
/**@brief Register UPnP root device
   @param[in] device_desc_xml UPnP root device description XML doc
   @param[out] upnp_device_handle UPnP root device handle
*/
SYSTEM_STATUS SSM_UPNP_Device_Register(SYSTEMUTIL_XML_Document_t device_desc_xml, SSM_UPNP_Device * p_device);


/**@brief UnRegister UPnP root device
   @param[in upnp_device_handle UPnP root device handle
*/
SYSTEM_STATUS SSM_UPNP_Device_UnRegister(SSM_UPNP_Device * p_device);

/**@brief Broadcast UPnP root device advertisement
   @param[in] p_device UPnP root device
   @param[in] expiry_time Root device advertisement expiry time
*/
SYSTEM_STATUS SSM_UPNP_Device_Advertise(SSM_UPNP_Device *p_device, int16_t expiry_time, bool repeat);


/**@brief Internal function to enable upnp root device.
   @param[in] all_available_devices Flag indicates if all available virtual devices on an specific root devices are to be enabled.
   @param[in] virtual_device_index Virtual device index to be enabled.
   @param[in] root_device UPnP root device the virtual device applied on
   @param[in] expiry_time Device expiry time
*/
SYSTEM_STATUS SSM_UPNP_RootDevice_Enable(bool all_available_device,
                                         uint32_t virtual_device_index,
                                         SSM_UPNP_Device *root_device,
                                         int16_t expiry_time);

/**@brief Internal function to destroy virtual device.
   @param[in] device_handle Virtual device handle to be removed. Ignore this argument if all_virtual_devices set to true.
   @param[in] all_virtual_devices Flag indicates if all virtual devices will be removed.
*/
SYSTEM_STATUS SSM_UPNP_Device_Remove( SSM_UPNP_DeviceHdl device_handle,
                                      bool all_virtual_devices);

/**@brief Append new service element to root device description xml doc
   @param[in] root_device UPnP root device data
   @param[in] device_desc UPnP root device description XML document
   @param[in] service_handle Service handle
*/
SYSTEM_STATUS SSM_UPNP_DeviceDescription_Service_Create(SSM_UPNP_Device *root_device,
                                                        SYSTEMUTIL_XML_Document_t device_desc,
                                                        SSM_UPNP_ServiceHdl service_handle);

/** @brief UPNP device callback event handler
*/
int SSM_UPNP_DeviceCallbackEventHandler(Upnp_EventType EventType, void *Event, void *Cookie);

/** @brief UPNP device interface initialisation
*/
SYSTEM_STATUS SSM_UPNP_Device_Init(void);

/** @brief UPNP device interface termination
*/
SYSTEM_STATUS SSM_UPNP_Device_Term(void);

#ifdef ENABLE_LP64_SUPPORT
size_t SSM_UPNP_Device_GetMemoryRequirements(void);
#else
uint32_t SSM_UPNP_Device_GetMemoryRequirements(void);
#endif

SYSTEM_STATUS SSM_UPNP_XML_AppendChildElementAndText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                       const char* child_element_name,
                                       const uint8_t* text);

SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                         SYSTEMUTIL_XML_Element_t *child_element,
                                         uint8_t* child_element_name);


SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value);


/** @brief Post a message to SSM's client message queue so that this activity gets actioned in the
 *  context of the SSM client thread.
 *  If the API is synchronous we will pend on a semaphore post to let us know that the activity
 *  has completed.
 *
 *  @param[in] p_payload Pointer to the message payload that will be sent.
 *
 *  @retval MPM_STATUS_OK in case of success.
 *  @retval MPM_STATUS_NOT_OK in case of error.
 */
SYSTEM_STATUS SSM_UPNP_PostMsgToDeviceQueue(SSM_UPNP_DeviceEvent_Payload * p_payload, uint32_t event);

SYSTEM_STATUS SSM_UPNP_DMNotifyDevice(SSM_UPNP_Device *root_device, SSM_UPNP_DM_HANDLE dm_handle);

SYSTEM_STATUS SSM_UPNP_DMNotifyActions(const SSM_UPNP_Device *root_device, uint32_t dm_idx);

SYSTEM_STATUS SSM_UPNP_DMNotifyDeviceState(const SSM_UPNP_Device *root_device, SSM_UPNP_DM_HANDLE dm_handle);

SYSTEM_STATUS SSM_UPNP_DMNotifyDeviceRemoval(const SSM_UPNP_Device *root_device, SSM_UPNP_DM_HANDLE dm_handle);

SYSTEM_STATUS SSM_UPNP_DMNotifyStateVariables(const SSM_UPNP_Device *root_device,
                                              const char *service_id,
                                              const char **variable_name,
                                              uint32_t num_variables);



/**@brief Function to convey the action results to DM functionallity (PPS).
   @param[in] p_action Pointer to the action structure.
*/
SYSTEM_STATUS SSM_UPNP_DMNotifyActionResults(SSM_UPNP_DeviceAction * p_action);

/**@brief Function to create an upnp error document according the error status in p_action.
   @param[in] doc xml document that will contain the created error xml document.
   @param[in] p_action Pointer to the action structure.
*/
SYSTEM_STATUS SSM_UPNP_DMNotifyErrorResult(SYSTEMUTIL_XML_Document_t * doc , const SSM_UPNP_DeviceAction * p_action);


/** Store the state of the Device & Client thread */
#define SSM_UPNP_STATE_INIT                    (0x00000001U)
#define SSM_UPNP_STATE_STARTED                 (0x00000002U)
#define SSM_UPNP_STATE_ENABLED                 (0x00000004U)

SYSTEM_STATUS SSM_UPNP_Device_Interface_Start(void);
SYSTEM_STATUS SSM_UPNP_Device_Interface_Enable(void);
SYSTEM_STATUS SSM_UPNP_Device_Interface_Disable(void);
SYSTEM_STATUS SSM_UPNP_Device_Interface_Stop(void);
SYSTEM_STATUS SSM_UPNP_Device_Interface_Advertise(void);


/**@brief returns the profile char to determine if this device is running on the GW or the IPClient side
   @param[out] the profile char as read by the configuration
*/
char SSM_UPNP_PRIV_GetNDSProfile( void );


/**@brief Function to reset the webdirectory.
   By calling this function the next time that UPnP starts the root web directory will be set again.
*/
void SSM_UPNP_PRIV_ResetWebDirectory( void );

#endif /* SSM_UPNP_DEVICE_PRIVATE_H */
