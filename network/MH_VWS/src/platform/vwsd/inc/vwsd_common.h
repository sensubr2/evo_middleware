/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     		: Evolution
*  Task/Module Name 		: VSOAPI device
*  File Name        		: vwsd_private.h
*  Author           		: Senthil Nathan D
*  Originated       		:
*
*  Description      		:  Header file with data structures and calls internal to Remote Ui Manager
*
******************************************************************************/

#ifndef __VWSD_COMMON_H__
#define __VWSD_COMMON_H__

#include <stdint.h>
#include <stdbool.h>
#include "diag_log.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"


/*! \brief MAX length of uuid, desc, name, appid*/
#define MAX_LABEL_CONFIG_FIELD_LEN 128U
#define MAX_LABEL_URI_FIELD_LEN 160U  /*Taking care for IPv6 also*/

/******************************************************************************
                                 Defines of VWSD.
******************************************************************************/
#if !defined (VWSD_COMP_ID)

/*! VWS Component ID. */
#define VWSD_COMP_ID  103

#endif

#define VWSD_COMP_NAME          "VWSD"   /*APIDebug expects name to have 4 letters at registration. So giving name VWSDM*/
#define VWSD_CONFIG_FILE        "vwss.cfg"

/* service XML file for VWS device*/
#define VWS_DEVICE_SERVICE_DESC_FILE "vwsdevice.xml"
/* service name for VWS Service*/
#define VWS_SERVICE_NAME "VSOAPIDevice"
/* domain name for VWS device*/
#define VWS_SERVICE_DOMAIN "cisco-com"
/* VWS device versionfor VWS device*/
#define VWS_DEVICE_VERSION  1U


typedef uint32_t VWSD_STATUS;     /*!< \brief System wide return status. */



/*! \brief  Various interface ID's of VWSD. */
#define VWSD_API_ID       		(14) /*!< Init Interface ID. */
#define VWSD_SERVICE_API_ID    		(15) /*!< General Interface ID. */
#define VWSD_TASK_API_ID				(16)	/*!< task interface id>*/
#define VWSD_CONFIG_API_ID				(17)	/*!< fifo interface id>*/


/******************************************************************************
     VWSD Status codes either return as interface call or posted to client
******************************************************************************/

#define VWSD_SERVICE_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_SERVICE_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for VWSD_SERVICE_API */
#define VWSD_SERVICE_STATUS_PENDING (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_SERVICE_API_ID,SEVERITY_NONE,1))
		/*!< @brief An asynchronous VWSD_SERVICE_API action has been started */
#define VWSD_SERVICE_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_SERVICE_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for VWSD_SERVICE_API - Generic */
#define VWSD_SERVICE_STATUS_NOT_INITIALISED (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_SERVICE_API_ID, SEVERITY_SEVERE,3))
		/*!< @brief Failure status for VWSD_SERVICE_API - Component not initialised */
#define VWSD_SERVICE_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_SERVICE_API_ID, SEVERITY_SEVERE,4))
		/*!< @brief Failure status for VWSD_API - not implemented*/

#define VWSD_TASK_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_TASK_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for VWSD_TASK_API */
#define VWSD_TASK_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_TASK_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Failure status for VWSD_TASK_API - Generic */
#define VWSD_TASK_STATUS_NOT_INITIALISED (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_TASK_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for VWSD_TASK_API - Component not initialised */
#define VWSD_TASK_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_TASK_API_ID, SEVERITY_SEVERE,3))
		/*!< @brief Failure status for VWSD_API - not implemented*/

#define VWSD_CONFIG_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_CONFIG_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for VWSD_FIFO_API */
#define VWSD_CONFIG_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_CONFIG_API_ID, SEVERITY_SEVERE,1))
		/*!< @brief Fail status for VWSD_FIFO_API */


extern DIAG_LOG_uiSegmentId_t g_vwsd_api_diag_segment_id;



#define VWSD_DIAG_LOG_ERROR(msg)      DIAG_LOG_ERROR((uint8_t)g_vwsd_api_diag_segment_id, msg)

#define VWSD_DIAG_LOG_EVENT(msg)      DIAG_LOG_EVENT((uint8_t)g_vwsd_api_diag_segment_id, msg)
#define VWSD_DIAG_LOG_FATAL(msg)      DIAG_LOG_FATAL((uint8_t)g_vwsd_api_diag_segment_id, msg)
#define VWSD_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); DIAG_LOG_FN_ENTRY((uint8_t)g_vwsd_api_diag_segment_id)
#define VWSD_DIAG_LOG_FN_EXIT(value)  DIAG_LOG_FN_EXIT((uint8_t)g_vwsd_api_diag_segment_id, value)
#define VWSD_DIAG_LOG_INFO(msg)       DIAG_LOG_INFO((uint8_t)g_vwsd_api_diag_segment_id, msg)
#define VWSD_DIAG_LOG_DECLARE(msg)    DIAG_DECLARE_FUNCTION(msg)
#define VWSD_DIAG_LOG_PARAMS(msg)     DIAG_LOG_PARAMS((uint8_t)g_vwsd_api_diag_segment_id, msg)
#define VWSD_DIAG_LOG_RETURN(msg)     DIAG_LOG_RETURN((uint8_t)g_vwsd_api_diag_segment_id, msg)
#define VWSD_DIAG_LOG_WARN(msg)       DIAG_LOG_WARN((uint8_t)g_vwsd_api_diag_segment_id, msg)
#define VWSD_DIAG_LOG_MIL(msg)        DIAG_LOG_MIL((uint8_t)g_vwsd_api_diag_segment_id, msg)

/*! \brief VWSD will pend waiting for events in queue. Events possible are*/
typedef enum  VWSD_tag{
    VWSD_EV_UNDEF,
    VWSD_EV_SSM_UPNP_STATUS,
    VWSD_EV_CREATE_SERVICE,
    VWSD_EV_DESTROY_SERVICE,
    VWSD_EV_SHUTDOWN_TASK,
    VWSD_EV_START_SERVICE,
    VWSD_EV_STOP_SERVICE
} VWSD_Events;

/*! \brief VWSD will pend waiting for events in queue. Events possible are*/
typedef enum  VCSOMState_tag{
	VWSD_STATE_UNDEF,
	VWSD_STATE_STOPPED,
	VWSD_STATE_RUNNING
} VWSDState;



/******************************************************************************
###############################################################################
#                                 Data Structures.                            #
###############################################################################
******************************************************************************/
/*! \ingroup vwsd_structs
  * @{
  */

/*!
 *  \brief  This contains basic UPnP service handles for th service and main details
 *		to be sent out for any response to action request.
 *
 */

typedef struct VWSD_DATA_TAG
{
    SSM_UPNP_DeviceHdl        server_device_handle;   /** Device handle for VWSD  .*/
    SSM_UPNP_ServiceHdl       server_service_handle;  /** Service handle for VWSD .*/
    bool                      device_enabled;         /** Flag to say whether the device is enabled or not */
} VWSD_DATA;


#endif /* __VWSD_COMMON_H__ */


