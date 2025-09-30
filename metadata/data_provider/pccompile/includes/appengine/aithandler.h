/*****************************************************************************
 *  Copyright (c) 2000  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Engine AIT handling module for SARFT
 *  Task/Module Name    :  Engine AIT handling module
 *  File Name           :  AITHandler.h
 *  Author              :  Jharana Vasavada
 *
 *  Description         :  Interface for Engine AIT handling module, interacts with CORE MW
 *                         to obtain and process application information. Sends Notification
 *                         about Application Presence and Information to Application Manager.
 *
 *
 ******************************************************************************/

#ifndef _AITHANDLER_H
#define _AITHANDLER_H

#define _in_
#define _out_
#define _in_out_

#define MAX_ALLOWED_REQUESTS                            (5)

#define AIT_MAX_STRING_LENGTH                           (255)

/* Max value for the strings used in App Manager */
#define AIT_MAX_URL_LENGTH                              (255)

#define AIT_MAX_APPLICATION_TYPES                       (5)

/* Application control code enumeration */
typedef enum _AIT_CONTROL_CODE
{
    AIT_CONTROL_CODE_UNDEFINED      = 0x00,
    AIT_CONTROL_CODE_AUTOSTART      = 0x01,
    AIT_CONTROL_CODE_PRESENT        = 0x02,
    AIT_CONTROL_CODE_DESTROY        = 0x03,
    AIT_CONTROL_CODE_KILL           = 0x04,
    AIT_CONTROL_CODE_REMOTE         = 0x06,
    AIT_CONTROL_CODE_DISABLED       = 0x07
} AIT_CONTROL_CODE;

/* Application Transport Protocol Id  */
typedef enum _AIT_PROTOCOL_ID
{
    AIT_PROTOCOL_ID_OBJECT_CAROUSEL = 0x0001,
    AIT_PROTOCOL_ID_MULTI_PROTOCOL_ENCAPSULATION = 0x0002,
    AIT_PROTOCOL_ID_DATA_CAROUSEL   = 0x0004,
    AIT_PROTOCOL_ID_HTTP            = 0x0003
} AIT_PROTOCOL_ID;

/* Structure which holds the File Open Mode Parameters. */
typedef enum _AIT_FILE_OPEN_MODE
{
   AIT_FILE_OPEN_MODE_RDONLY = 0,
   AIT_FILE_OPEN_MODE_WRONLY ,
   AIT_FILE_OPEN_MODE_RDWR,
   AIT_FILE_OPEN_MODE_NONE
}AIT_FILE_OPEN_MODE;

/* Structure which holds the Application Storage Location Parameters. */
typedef enum _AIT_STORAGE_LOCATION
{
    AIT_STORAGE_LOCATION_FFS =0,
    AIT_STORAGE_LOCATION_HDD,
    AIT_STORAGE_LOCATION_RAM,
    AIT_STORAGE_LOCATION_LAST
} AIT_STORAGE_LOCATION;

/* state enumerations for download status */
typedef enum _AIT_APPLICATION_DOWNLOAD_STATUS
{
    AIT_APPLICATION_DOWNLOAD_STATUS_INVALID_REQUEST =0,
    AIT_APPLICATION_DOWNLOAD_STARTED                =1,
    AIT_APPLICATION_DOWNLOAD_COMPLETED_OK           =2,
    AIT_APPLICATION_DOWNLOAD_ERROR                  =3
}AIT_APPLICATION_DOWNLOAD_STATUS;

/*
  *  Application identifier structure. This structure contains provider_id and application_id.
  *  Those two parameters are only being set when engine launches an application.
  */
typedef struct _APPLICATION_IDENTIFIER
{
    ULONG   organisation_id;                           /* Provider_id reported by application engine when launch (running) event is sent back to AEM*/
    ULONG   application_id;                            /* Application_id reported by application engine when launch (running) event is sent back to AEM*/
}APPLICATION_IDENTIFIER;

/* Structure which holds the NGB-J Application Descriptor Parameters. */
typedef struct _AIT_NGB_J_APPLICATION_DESCRIPTOR
{
    UBYTE   param_length;
    UBYTE   param_byte[AIT_MAX_STRING_LENGTH];
}AIT_NGB_J_APPLICATION_DESCRIPTOR;

/* Structure which holds the NGB-J Application Location Descriptor Parameters. */
typedef struct _AIT_NGB_J_APP_LOCATION_DESCRIPTOR
{
    UBYTE   base_dir_length;
    UBYTE   base_dir_byte[AIT_MAX_URL_LENGTH];
    UBYTE   classpath_extn_length;
    UBYTE   classpath_extn_byte[AIT_MAX_STRING_LENGTH];
    UBYTE   initial_class_byte[AIT_MAX_STRING_LENGTH];
}AIT_NGB_J_APP_LOCATION_DESCRIPTOR;

/* Structure which holds the NGB-J Application Parameters. */
typedef struct _AIT_NGB_J_APPLICATION_INFO
{
    AIT_NGB_J_APPLICATION_DESCRIPTOR    ngb_j_application;
    AIT_NGB_J_APP_LOCATION_DESCRIPTOR   ngb_j_app_location;
} AIT_NGB_J_APPLICATION_INFO;


/* Structure which holds the NGB-J Application Descriptor Parameters. */
typedef struct _AIT_NGB_H_APPLICATION_DESCRIPTOR
{
   UBYTE    appid_set_length;
   UBYTE    parameter_bytes[AIT_MAX_URL_LENGTH];
} AIT_NGB_H_APPLICATION_DESCRIPTOR;

/* Structure which holds the NGB-H Application Location Descriptor Parameters. */
typedef struct _AIT_NGB_H_APP_LOCATION_DESCRIPTOR
{
    UBYTE   physical_root_length;
    UBYTE   physical_root_bytes[AIT_MAX_STRING_LENGTH];
    UBYTE   initial_path_bytes[AIT_MAX_URL_LENGTH];
} AIT_NGB_H_APP_LOCATION_DESCRIPTOR;

/* Structure which holds the NGB-H Application Parameters. */
typedef struct _AIT_NGB_H_APPLICATION_INFO
{
    AIT_NGB_H_APPLICATION_DESCRIPTOR    ngb_h_application;
    AIT_NGB_H_APP_LOCATION_DESCRIPTOR   ngb_h_app_location;
} AIT_NGB_H_APPLICATION_INFO;

/* Structure which holds the Application Type Info Parameters. */
typedef struct _AIT_APPLICATION_TYPE_INFO
{
    AIT_APPLICATION_TYPE    application_type;
    union
    {
      AIT_NGB_J_APPLICATION_INFO        ngb_j_application_info;
      AIT_NGB_H_APPLICATION_INFO        ngb_h_application_info;
    } app_ype_info;
} AIT_APPLICATION_TYPE_INFO;


/* Structure which holds the Application Transport Info Parameters. */
typedef struct _AIT_APPLICATION_TRANSPORT_INFO
{
      UBYTE                             no_of_transports;
      AIT_PROTOCOL_ID                   protocol_id[AIT_MAX_TRANSPORT_PROTOCOLS];
      UBYTE                             transport_protocol_label[AIT_MAX_TRANSPORT_PROTOCOLS]; /* This indicates the transmit priority */
} AIT_APPLICATION_TRANSPORT_INFO;

/* Structure which holds the Application Descriptor Parameters. */
typedef struct _AIT_APPLICATION_DESCRIPTOR
{
    USHORT       platform_profile ;           /* Store only the first set of values*/
    UBYTE        version_major;               /* Store only the first set of values*/
    UBYTE        version_minor;               /* Store only the first set of values*/
    UBYTE        version_micro;               /* Store only the first set of values*/
    UBYTE        service_bound_flag;
    UBYTE        visibility;
    UBYTE        application_priority;
} APPLICATION_DESCRIPTOR;

/* Structure which holds the Application Name Descriptor Parameters. */
typedef struct _AIT_APPLICATION_NAME_DESCRIPTOR
{
    UBYTE   iso_lang_code [MAX_ISO_639_LANGUAGE_CODE];
    UBYTE   app_name [AIT_MAX_STRING_LENGTH];
    UBYTE   app_name_text_len;
}AIT_APPLICATION_NAME_DESCRIPTOR;

/* Structure which holds the AIT Application Information along with Linked List reference */
typedef struct _AIT_APPLICATION_INFO_LIST
{
    APPLICATION_IDENTIFIER                  identifier;
    AIT_CONTROL_CODE                        control_code;
    APPLICATION_DESCRIPTOR                  application_descriptor;
    AIT_APPLICATION_TRANSPORT_INFO          transport_info;
    AIT_APPLICATION_NAME_DESCRIPTOR         name_descriptor;
    AIT_APPLICATION_TYPE_INFO               application_type_info;
    struct _AIT_APPLICATION_INFO_LIST       *next_reference;
} AIT_APPLICATION_INFO_LIST;

/* Structure which holds the AIT Application List Information. */
typedef struct _APPLICATION_LIST
{
    USHORT                                  num_applications;
    AIT_APPLICATION_TYPE                    application_type;
    SERVICE_REF                             srv_ref;
    AIT_APPLICATION_INFO_LIST               *application_info_list;
}APPLICATION_LIST;

/* Structure which holds the Application Install Request Parameters. */
typedef struct _AIT_APPLICATION_INSTALL_REQUEST
{
    SERVICE_REF                             srv_ref;
    AIT_APPLICATION_TYPE                    application_type;
    APPLICATION_IDENTIFIER                  identifier;
    AIT_PROTOCOL_ID                         protocol_id;
    AIT_STORAGE_LOCATION                    location;
    UBYTE                                   path[AIT_MAX_URL_LENGTH];
    AIT_FILE_OPEN_MODE                      file_mode;
}AIT_APPLICATION_INSTALL_REQUEST;

/* Structure which holds the Application Install Response Parameters. */
typedef struct _AIT_PPLICATION_INSTALL_RESPONSE
{
    SERVICE_REF                             srv_ref;
    APPLICATION_IDENTIFIER                  identifier;
    AIT_APPLICATION_DOWNLOAD_STATUS         download_status;
    UBYTE                                   final_path[AIT_MAX_URL_LENGTH];
} AIT_APPLICATION_INSTALL_RESPONSE;

/* Default configuration parameters internal to the module*/
typedef struct _AIT_HANDLING_CONFIG_PARAMS
{
    USHORT                                  num_application_types;
    AIT_APPLICATION_TYPE                    supported_app_types[AIT_MAX_APPLICATION_TYPES];
} AIT_HANDLING_CONFIG_PARAMS;

typedef struct _APPLICATION_INSTALL_INFO
{
    AIT_APPLICATION_INSTALL_REQUEST         app_install_request;
    AIT_APPLICATION_DOWNLOAD_STATUS         status;
    UBYTE                                   component_tag;
    UBYTE                                   ofs_url[AIT_MAX_STRING_LENGTH];
} APPLICATION_INSTALL_INFO;

/* Internal structure to maintain Queue of application downloads*/
//JV: Rename to APPLICATION_INSTALL_QUEUE
typedef struct _APPLICATION_INSTALL_QUEUE
{
    USHORT                                  first_free_slot;
    APPLICATION_INSTALL_INFO                app_install_info[MAX_ALLOWED_REQUESTS];
}APPLICATION_INSTALL_QUEUE;


/** @brief Callback function to provide notification of a particular event on an application.
 *
 *  Callback function that is used by clients of AIT Handler (e.g. APPMGR) in order that
 *  they can receive notifications relating to the presence of an application.
 *
 *  @param[in] application_handle  The handle of the application whose state has changed.
 *  @param[in] application_info
 *  @retval None.
 */
typedef void (*AIT_APPLICATION_SIGNALLING_INFO_LISTENER)(APPLICATION_LIST *application_list, ULONG list_size);

/** @brief Callback function to provide response notification for application download.
 *
 *  @param[out] application_handle  The handle of the application whose state has changed.
 *  @param[in] application_info
 *  @retval None.
 */
typedef void (*AIT_APPLICATION_INSTALL_LISTENER)(AIT_APPLICATION_INSTALL_RESPONSE *app_install_response);

/******************************************************************************
Function    :  ENGAPIAITHandlerRegisterApplicationSignallingInfoListener

Description :   Registers the application for notification of AIT table information

Parameters  :   _in_ notification function pointer

Returns     :   STATUS
 ******************************************************************************/
STATUS ENGAPIAITHandlerRegisterApplicationSignallingInfoListener(_in_ AIT_APPLICATION_SIGNALLING_INFO_LISTENER application_signalling_info_listener);

/******************************************************************************
Function    :   ENGAPIAITHandlerRequestInstallApplication

Description :   Process the request for installing the application

Parameters  :   _in_  AIT_APPLICATION_INSTALL_REQUEST

Returns     :   STATUS
 ******************************************************************************/

STATUS ENGAPIAITHandlerRequestInstallApplication(_in_ AIT_APPLICATION_INSTALL_REQUEST *app_install_request);

/******************************************************************************
Function    :   ENGAPIAITHandlerRegisterApplicationResponseListener

Description :   Registers the application for notifaction of specific application download

Parameters  :   _in_ notification function pointer

Returns     :   STATUS
 ******************************************************************************/

STATUS ENGAPIAITHandlerRegisterApplicationResponseListener(AIT_APPLICATION_INSTALL_LISTENER app_install_listener);

/******************************************************************************
Function    :   AITHANDLERInit

Description :   Initialises the AIT handling module.

Parameters  :   none

Returns     :   STATUS
 ******************************************************************************/

void AITHANDLER_Init (void);

/******************************************************************************
Function    :   AITHANDLERTerminate

Description :   Terminates the AIT handling module.

Parameters  :   none

Returns     :   STATUS
 ******************************************************************************/

STATUS AITHANDLER_Terminate (void);


/******************************************************************************

Function    :   AITHANDLER_NotificationHandler

Description :   Function is notified from appstate.c for the presence of new AIT table

Parameters  :   _in_   event
_in_    payload

Returns     :  none
 ******************************************************************************/
void AITHANDLER_NotificationHandler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
Function    :   AITHANDLER_StreamStateChanged

Description :   Function is notified from appstate.c for the change of stream state

Parameters  :   _in_   event
_in_    payload

Returns     :  none
 ******************************************************************************/

void AITHANDLER_StreamStateChanged( _in_ ULONG streamType, _in_ ULONG newState);


/******************************************************************************
Function    :   AITHANDLER_ObjectAcquired

Description :   Function is notified from appstate.c for OFS object acquisition

Parameters  :   _in_   event
_in_    payload

Returns     :  STATUS
 ******************************************************************************/

STATUS AITHANDLER_ObjectAcquired(_in_ ULONG event, _in_ void * payload);

/******************************************************************************
Function    :   AITHANDLER_SRGAcquired

Description :   Function is notified from appstate.c for SRG acquisition

Parameters  :   _in_   event
_in_    payload

Returns     :  STATUS
 ******************************************************************************/

STATUS AITHANDLER_SRGAcquired(_in_ ULONG event, _in_ void * payload);
#endif /* _AITHANDLER_H */

