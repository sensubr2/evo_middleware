/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     		: Evolution
*  Task/Module Name 		: Rmote UI Manager
*  File Name        		: rum_private.h
*  Author           		: Sujit P
*  Originated       		:
*
*  Description      		:  Header file with data structures and calls internal to Remote Ui Manager
*
******************************************************************************/

#ifndef __INC_PRIV_RUM__
#define __INC_PRIV_RUM__

#include <stdint.h>
#include <stdbool.h>
#include "diag_log.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "ssm_upnp_device.h"

/*! \brief MAX length of uuid, desc, name, appid*/
#define MAX_LABEL_CONFIG_FIELD_LEN 128U
#define MAX_LABEL_URI_FIELD_LEN 160U  /*Taking care for IPv6 also*/

/******************************************************************************
                                 Defines of RUM.
******************************************************************************/
#if !defined (RUM_COMP_ID)

/*! \brief Remte UI Manager Component ID. (Ideally should have been defined in system_common.h */
#define RUM_COMP_ID  ((uint32_t)0x64)

#endif

#define RUM_COMP_NAME             	"RUMM"   /*APIDebug expects name to have 4 letters at registration. So giving name RUMM*/
#define RUM_CONFIG_FILE 		"rum.cfg"

#define RUM_MAX_ALLOWED_CLIENTS 5  /*Forcing this limit , else we may become too slow. SO config file cannot specify greater than 5*/

typedef uint32_t RUM_STATUS;     /*!< \brief System wide return status. */



/*! \brief  Various interface ID's of RUM. */
#define RUM_API_ID       		(1) /*!< Init Interface ID. */
#define RUM_SERVICE_API_ID    		(2) /*!< General Interface ID. */
#define RUM_HELPER_API_ID		    (3) /*!< Helper Interface ID. */
#define RUM_PROTOCOL_API_ID		    (4) /*!< protocol Interface ID. */
#define RUM_TASK_API_ID				(5)	/*!< task interface id>*/
#define RUM_IP_API_ID				(6)	/*!< ip interface id>*/
#define RUM_FIFO_API_ID				(7)	/*!< fifo interface id>*/
#define RUM_CONFIG_API_ID				(8)	/*!< fifo interface id>*/


/******************************************************************************
     RUM Status codes either return as interface call or posted to client
******************************************************************************/

#define RUM_SERVICE_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_SERVICE_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_SERVICE_API */
#define RUM_SERVICE_STATUS_PENDING (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_SERVICE_API_ID,SEVERITY_NONE,1))
		/*!< @brief An asynchronous RUM_SERVICE_API action has been started */
#define RUM_SERVICE_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_SERVICE_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for RUM_SERVICE_API - Generic */
#define RUM_SERVICE_STATUS_NOT_INITIALISED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_SERVICE_API_ID, SEVERITY_SEVERE,3))
		/*!< @brief Failure status for RUM_SERVICE_API - Component not initialised */
#define RUM_SERVICE_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_SERVICE_API_ID, SEVERITY_SEVERE,4))
		/*!< @brief Failure status for RUM_API - not implemented*/

#define RUM_HELPER_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_HELPER_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_HELPER_API */
#define RUM_HELPER_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_HELPER_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Failure status for RUM_HELPER_API - Generic */
#define RUM_HELPER_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_HELPER_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for RUM_API - not implemented*/

#define RUM_PROTOCOL_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_HELPER_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_HELPER_API */
#define RUM_PROTOCOL_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_HELPER_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Failure status for RUM_HELPER_API - Generic */
#define RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_HELPER_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for RUM_API - not implemented*/

#define RUM_TASK_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_TASK_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_TASK_API */
#define RUM_TASK_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_TASK_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Failure status for RUM_TASK_API - Generic */
#define RUM_TASK_STATUS_NOT_INITIALISED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_TASK_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for RUM_TASK_API - Component not initialised */
#define RUM_TASK_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_TASK_API_ID, SEVERITY_SEVERE,3))
		/*!< @brief Failure status for RUM_API - not implemented*/


#define RUM_IP_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_IP_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_IP_API */
#define RUM_IP_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_IP_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Fail status for RUM_IP_API */

#define RUM_FIFO_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_TASK_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_FIFO_API */
#define RUM_FIFO_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_TASK_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Fail status for RUM_FIFO_API */

#define RUM_CONFIG_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_CONFIG_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_FIFO_API */
#define RUM_CONFIG_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_CONFIG_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Fail status for RUM_FIFO_API */


extern DIAG_LOG_uiSegmentId_t g_rum_api_diag_segment_id;



#define RUM_DIAG_LOG_ERROR(msg)      DIAG_LOG_ERROR((uint8_t)g_rum_api_diag_segment_id, msg)

#define RUM_DIAG_LOG_EVENT(msg)      DIAG_LOG_EVENT((uint8_t)g_rum_api_diag_segment_id, msg)
#define RUM_DIAG_LOG_FATAL(msg)      DIAG_LOG_FATAL((uint8_t)g_rum_api_diag_segment_id, msg)
#define RUM_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); DIAG_LOG_FN_ENTRY((uint8_t)g_rum_api_diag_segment_id)
#define RUM_DIAG_LOG_FN_EXIT(value)  DIAG_LOG_FN_EXIT((uint8_t)g_rum_api_diag_segment_id, value)
#define RUM_DIAG_LOG_INFO(msg)       DIAG_LOG_INFO((uint8_t)g_rum_api_diag_segment_id, msg)
#define RUM_DIAG_LOG_DECLARE(msg)    DIAG_DECLARE_FUNCTION(msg)
#define RUM_DIAG_LOG_PARAMS(msg)             DIAG_LOG_PARAMS((uint8_t)g_rum_api_diag_segment_id, msg)
#define RUM_DIAG_LOG_RETURN(msg)             DIAG_LOG_RETURN((uint8_t)g_rum_api_diag_segment_id, msg)
#define RUM_DIAG_LOG_WARN(msg)               DIAG_LOG_WARN((uint8_t)g_rum_api_diag_segment_id, msg)
#define RUM_DIAG_LOG_MIL(msg)                DIAG_LOG_MIL((uint8_t)g_rum_api_diag_segment_id, msg)


/*! \brief RUM will pend waiting for events in queue. Events possible are*/
typedef enum  RemoteUIEvents_tag{
    RUM_EV_UNDEF,
    RUM_EV_SSM_UPNP_STATUS,
    RUM_EV_GET_COMPATIBLE_UIS,
    RUM_EV_HANDLE_KEY_EVENT,
    RUM_EV_SEND_FRAME_UPDATE,
    RUM_EV_FRAME_BUFFER_PARAM_CHANGE,
    RUM_EV_UPDATE_DIRTY_RECT,
    RUM_EV_CREATE_SERVICE,
    RUM_EV_DESTROY_SERVICE,
    RUM_EV_SHUTDOWN_TASK,
    RUM_EV_START_SERVICE, /* CQ 1296894 */
    RUM_EV_STOP_SERVICE
} RemoteUIEvents;

/*! \brief RUM will pend waiting for events in queue. Events possible are*/
typedef enum  RemoteUIState_tag{
	RUM_STATE_UNDEF,
	RUM_STATE_STOPPED,
	RUM_STATE_RUNNING
} RemoteUIState;



/******************************************************************************
###############################################################################
#                                 Data Structures.                            #
###############################################################################
******************************************************************************/
/*! \ingroup rum_structs
  * @{
  */

/*!
 *  \brief  This contains basic UPnP service handles for th service and main details
 *		to be sent out for any response to action request.
 *
 */

typedef struct RUM_DATA_TAG
{
    SSM_UPNP_DeviceHdl        server_device_handle;   /** Device handle for remote UI server  SSM).*/
    SSM_UPNP_ServiceHdl       server_service_handle;  /** Service handle for remote UI server (SSM).*/
    SSM_UPNP_ListenerHdl      upnp_listener_handle;   /** Listener handle for UPNP event*/
    int32_t                   write_fd;
    bool                      device_enabled;         /** Flag to say whether the device is enabled or not */
    bool                      upnp_ready;             /** CQ 1296894 - Flag to say whether the UPNP is ready or not */
} RUM_DATA;

/*! \brief payload received as part of callback from SSM for action handler*/
typedef struct RUM_PL_DATA_TAG
{
    SYSTEMUTIL_XML_Node_t action_request; /** iXML action request parameters. */
    SYSTEMUTIL_XML_Node_t action_result; /** iXML action result node. */
    void* ssm_cookie; /** Unique reference required when sending action response. */
    char action_name[64];
} RUM_PL_DATA;


/*! \brief UPnP status which wil be sent a payload on receiving from SSM listener*/
typedef struct RUM_UPNP_STATUS_TAG
{
    bool upnp_flag;
} RUM_UPNP_STATUS;


#endif /* __INC_API_RUM__ */


