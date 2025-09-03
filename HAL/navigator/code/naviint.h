/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : NAVIGATOR
*  Task/Module Name    :
*  File Name           : naviint.h
*  Author              : Raghavendra Vemappa
*  Originated          :
*
*  Description         : Navigator Internal File
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef NAV_INTERNAL_H_INCLUDED
#define NAV_INTERNAL_H_INCLUDED

#define NAV_MAX_DISCOVERY_SESSIONS                                          (8) /*!< @brief Maximum Discovery Sessions  */

#define NAV_MAX_BROWSE_SESSIONS                                              (8) /*!< @brief Maximum Browse Sessions */

#define NAV_DEFAULT_MAX_DISCOVERY_RESULTS_PER_SESSION       (50) /*!< @brief maximum results in a discovery
                                                                                                                                                         session. */
#define NAV_DEFAULT_MAX_BROWSE_RESULTS_PER_SESSION           (100) /*!< @brief maximum results in an browse session. */

#define NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS                (3)

/*****************************************************************************\
  \Default values for parameters
\*****************************************************************************/
#define NAV_DEFUALT_USER_AGENT  "NDS-Fusion-OS/1.0 UPnP/1.1 YES HD PVR BCM7401-123456"

#define NAV_DEFUALT_ACCEPT_LANGUAGE  "English"

#define NAV_DEFUALT_DISCOVERY_CRITERIA                               (1) /*DMS */

#define NAV_DEFUALT_NUMBER_OF_DEVICE_FILTERS                   (1)

#define NAV_DEFUALT_DISCOVERY_TIMEOUT                                (5)  /* in seconds */

#define NAV_DISCOVERY_TIMEOUT_MARGIN                                 (1)     /* in seconds */

#define NAV_DEFUALT_ADVERTISEMENT_TIMEOUT                        (1800)  /* in seconds */

#define NAV_DEFUALT_BLOCK_ADVERTISEMENT_FLAG                    (0)  /* if set blocks advertisement if navigator client is server */

#define NAV_DEFAULT_BLOCK_DEVICE_UPDATE_NOTIFICATIONS     (0)  /* if set stops device update notifications */

typedef enum _nav_int_worker_thread_payload_type_
{
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_INVALID,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_START_DISCOVERY,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_DISCOVERY,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_RESULTS,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_BROWSE_CREATE_SESSION,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_BROWSE,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_BROWSE_DESTROY_SESSION,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_STOP,
    NAV_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX
}NAV_INT_WORKER_THREAD_PAYLOAD_TYPE;

NAV_API_STATUS NAV_SESSMGR_SemLock();

NAV_API_STATUS NAV_SESSMGR_SemUnlock();


#endif
