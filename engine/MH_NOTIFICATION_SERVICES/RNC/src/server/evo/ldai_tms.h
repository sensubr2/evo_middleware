/*
    Copyright (c) SYNAMEDIA

    P R O P R I E T A R Y  &  C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    SYNAMEDIA Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with SYNAMEDIA Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/** @cond PUBLIC_API */


#ifndef LDAI_TMS_H_
#define LDAI_TMS_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
typedef void* LDAI_TMS_REQUEST_HANDLE; /**< Handle for a TMS request. */

#define LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE   (8)  /**< Array size to hold 54 profile flags */
#define LDAI_TMS_REQUEST_HANDLE_INVALID   (NULL)
#define LDAI_TMS_MAX_REQUESTS (4u)  /**< Maximum supported number of simultaneous TMS requests. */
#define LDAI_INVALID_TMS_PID 0xFFFF

/** Addressing types which can be used to acquire TMS messages. */
typedef enum ldai_tms_addressing_type
{
    LDAI_TMS_ADDRESSING_TYPE_UNDEF,                  /**< Undefined value. */
    LDAI_TMS_ADDRESSING_TYPE_PROFILE,                /**< Acquire messages relevant to set-top boxes that are members of a profile. */
    LDAI_TMS_ADDRESSING_TYPE_GLOBAL,                 /**< Acquire messages relevant to the entire set-top box population. */
    LDAI_TMS_ADDRESSING_TYPE_UNIQUE_ID,              /**< Acquire messages using the unique ID. */
    LDAI_TMS_ADDRESSING_TYPE_LAST_VALUE              /**< Last value. */
} LDAI_TMS_ADDRESSING_TYPE;

/** Addressing types which can be used to acquire TMS messages. */
typedef enum tms_status
{
    TMS_STATUS_START,
    TMS_STATUS_STOP
} TMS_STATUS;

/** Structure containing details of the TMS addressing. */
typedef struct ldai_tms_addressing
{
    LDAI_TMS_ADDRESSING_TYPE type;
    union
    {
        struct
        {
            uint8_t     profile_flags[LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE];  /**< Profile bitmask for the #LDAI_TMS_ADDRESSING_TYPE_PROFILE type.
                                                                              Note: The top bit ten (1 byte + 2 MSBs) bits are not used. */
        }profile;
        struct
        {
            uint32_t    unique_id;                /**< Unique ID for the #LDAI_TMS_ADDRESSING_TYPE_UNIQUE_ID */
        }uniqueId;
    }addressing;
} LDAI_TMS_ADDRESSING;

/**
 * @brief This listener is called when a requested targeted message is acquired or when there is
 *        an error with the request. If a message has been acquired then the message data will be
 *        passed to this listener.
 *
 * @param[in] request_handle  Handle for the request provided by RNC_TMS_RequestMessage().
 * @param[in] message_length  Length of message data in bytes.
 * @param[in] p_message_data  Pointer to message data. The client must take a copy of this data
 *                            within the context of this listener. When the listener returns, this
 *                            data will no longer be available.
 * @param[in] user_tag        User tag as passed to RNC_TMS_RequestMessage().
 * @param[in] status          #RNC_MSG_STATUS_OK if a message was successfully acquired.
 *                            #RNC_MSG_STATUS_FAILURE if there was an error acquiring a message.
 *
 * @note A #RNC_MSG_STATUS_FAILURE status does not result in the request being cancelled.
 */
typedef void (*LDAI_TMS_DATA_LISTENER)(LDAI_TMS_REQUEST_HANDLE  request_handle,
                                      uint32_t                message_length,
                                      uint8_t                *p_message_data,
                                      uint32_t                user_tag,
                                      SYSTEM_STATUS           status);

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/**
 * @brief Initialise this interface.
 *
 * @retval #RNC_MSG_STATUS_OK on success
 * @retval #RNC_MSG_STATUS_FAILURE if the interface could not be initialised.
 *
 */
SYSTEM_STATUS LDAI_TMS_Init(void);

/**
 * @brief Terminate this interface.
 *
 * @retval #RNC_MSG_STATUS_OK on success
 * @retval #RNC_MSG_STATUS_FAILURE if the interface could not be terminated.
 *
 */
void LDAI_TMS_Term(void);

/**
 * @brief Request the acquisition of a targeted message.
 *
 * Initiates the asynchronous retrieval of a targeted message. When a matching message arrives the
 * caller will be notified with the supplied listener. This listener will be passed the message
 * data.
 *
 * @param[in]  p_addressing      The details of the TMS addressing.
 * @param[in]  listener          The listener that will be called when a matching message arrives.
 * @param[in]  user_tag          Opaque user tag returned unchanged to the listener.
 * @param[out] p_request_handle  Handle for the asynchronous request.
 *
 * @retval #RNC_MSG_STATUS_OK     if the request is made successfully.
 * @retval #RNC_MSG_STATUS_INVALID_HANDLE if the request cannot be made.
 *
 */
SYSTEM_STATUS LDAI_TMS_RequestMessage(const LDAI_TMS_ADDRESSING *p_addressing,
                                     LDAI_TMS_DATA_LISTENER     listener,
                                     uint32_t                  user_tag,
                                     uint32_t                  *p_handle);
/**
 * @brief Cancel a TMS request and release any stored data.
 *
 * @param[in] request_handle  The handle of the TMS request to be released.
 *
 * @retval #RNC_MSG_STATUS_OK if successful,
 * @retval #RNC_MSG_STATUS_FAILURE if the handle is invalid.
 *
 */
SYSTEM_STATUS LDAI_TMS_Cancel(uint32_t request_handle);


/**
 * @brief Start/Stop/Retrigger TMS data collection based on the request
 *
 * @param[in] Xconnection - to which request has to be made
 * @param[in] LDAI_TMS_NOTIFICATION - Notification type to handle
 * @param[in] tms_pid - tms pid to enable section request
 *
 */

void Data_NotifyTMSSection(unsigned long xconn_received,
                           TMS_STATUS status,
                           uint16_t tms_pid);

#ifdef __cplusplus
}
#endif


#endif  /* LDAI_TMS_H_ */


