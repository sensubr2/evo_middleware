/*****************************************************************************
*  Copyright (c) 2014  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Data Provider
*  Task/Module Name     : PVR DB
*  File Name            : cdvr_cache.h
*  Author               : Dilip Kumar
*  Originated           : 10/11/2014
*
*  Description          : Implementation of Cloud DVR cache related interfaces.
*
******************************************************************************/
#ifndef _CDVR_CACHE_H_
#define _CDVR_CACHE_H_

/*!
 *  @brief Trigger masks for CDVR Caching
 */
typedef enum _CDVR_CACHE_TRIGGER_MASK_
{
    CDVR_CACHE_TRIGGER_MASK_START                 = 0x00U,          /*!< @brief Start of CDVR Cache trigger masks. */
    CDVR_CACHE_TRIGGER_MASK_NETWORK_CONNECTIVITY  = 0x01U,          /*!< @brief CDVR Cache Trigger mask for network Connectivity status. */
    CDVR_CACHE_TRIGGER_MASK_RETRY                 = 0x02U,          /*!< @brief CDVR Cache Trigger mask for Retrying caching. */
    CDVR_CACHE_TRIGGER_MASK_LAST_VALUE            = 0xFFFFFFFF      /*!< @brief Last value of CDVR Cache trigger masks. */
} CDVR_CACHE_TRIGGER_MASK;

/*!
 *  @brief Reason for stopping CDVR Caching
 */
typedef enum _CDVR_CACHE_STOP_REASON_
{
    CDVR_CACHE_STOP_REASON_UNDEF,                           /*!< @brief Undefined CDVR Cache Stop reason. */
    CDVR_CACHE_STOP_REASON_NETWORK_CONNECTIVITY_ERROR,      /*!< @brief Stop reason of CDVR cache due to Network Connectivity error. */
    CDVR_CACHE_STOP_REASON_LAST_VALUE                       /*!< @brief Last value of CDVR Cache Stop reason. */
} CDVR_CACHE_STOP_REASON;

/*!
 *  @brief Status of CDVR Caching
 */
typedef enum _CDVR_CACHE_STATUS_
{
    CDVR_CACHE_STATUS_UNDEF,                                /*!< @brief Undefined CDVR Cache status. */
    CDVR_CACHE_STATUS_INPROGRESS,                           /*!< @brief Status for ongoing CDVR caching. */
    CDVR_CACHE_STATUS_REQUEST_TIMEDOUT,                     /*!< @brief Status of CDVR cache for Request timeout. */
    CDVR_CACHE_STATUS_FAILED,                               /*!< @brief Failure status of CDVR cache. */
    CDVR_CACHE_STATUS_INTERRUPTED,                          /*!< @brief Status of CDVR caching interruption. */
    CDVR_CACHE_STATUS_COMPLETED,                            /*!< @brief Status of CDVR caching complete. */
    CDVR_CACHE_STATUS_LAST_VALUE                            /*!< @brief Last value of CDVR cache status. */
} CDVR_CACHE_STATUS;

/*!
 *  @brief Types of CDVR Cache timer
 */
typedef enum _CDVR_CACHE_TIMER_TYPE_
{
    CDVR_CACHE_TIMER_TYPE_UNDEF,                            /*!< @brief Undefined CDVR Cache timer type. */
    CDVR_CACHE_TIMER_TYPE_RETRY_PAGE,                       /*!< @brief CDVR Cache timer type for page retry. */
    CDVR_CACHE_TIMER_TYPE_START_CACHE,                      /*!< @brief CDVR Cache timer type for page retry. */
    CDVR_CACHE_TIMER_TYPE_LAST_VALUE                        /*!< @brief Last value of CDVR Cache timer type. */
} CDVR_CACHE_TIMER_TYPE;


/*!
 *  @brief Structure payload for timer timeout event
 */

typedef struct _cdvr_cache_timer_timeout_payload_
{
    ULONG   timer_id;
    TAG     user_data;
}CDVR_CACHE_TIMER_TIMEOUT_PAYLOAD;


/*! \brief Initializes Cloud DVR Cache
 *  CDVR Cache module initializes resources required for caching.
 *  \param None
 *  \retval DP_API_STATUS_OK if success else DP_API_STATUS_NOT_OK
 */
SYSTEM_STATUS CDVRCache_InitCloudDVRCache(void);

/*! \brief Processes PPS response and populate catalog items into DB.
 *  CDVR Cache module will process PPS response which has either complete
 *  JSON response or error information depending on PPS response status.
 *  \param pps_response : Reference to PPS response information.
 *  \retval DP_API_STATUS_OK if success else DP_API_STATUS_NOT_OK
 */
SYSTEM_STATUS CDVRCache_ProcessPPSResponse(PPSC_API_RESPONSE *pps_response);

/*! \brief Handles timer timeout of CDVR Caching.
 *  CDVR Cache module will handle timer timeout event of CDVR Caching.
 *  \param timeout_payload : Payload of timer timeout.
 *  \retval DP_API_STATUS_OK if success else DP_API_STATUS_NOT_OK
 */
SYSTEM_STATUS CDVRCache_TimerTimeout(CDVR_CACHE_TIMER_TIMEOUT_PAYLOAD *timeout_payload);

/*! \brief Handles Network Connectivity Update for CDVR Caching.
 *  CDVR Cache module will handle Network Connectivity Update for CDVR Caching.
 *  \param config_status : Network Connectivity status.
 *  \retval DP_API_STATUS_OK if success else DP_API_STATUS_NOT_OK
 */
SYSTEM_STATUS CDVRCache_ConnectivityStatusUpdate(SYSTEM_STATUS connectivity_status);

#endif /* _CDVR_CACHE_H_ */

