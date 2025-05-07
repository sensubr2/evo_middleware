/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _CAPTRANS_ITC_H_
#define _CAPTRANS_ITC_H_

#include <semaphore.h>
#include "clocksync.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "captrans_private_common.h"
#include "captrans_http.h"
#include "captrans_control.h"
#include "captrans_connection.h"

/* Main ITC queue */
extern SYSTEMITC_API_QUEUE captrans_itc_queue;
extern SYSTEMITC_API_QUEUE* CAPTRANS_ITC_QUEUE;

/* ITC Events and Payloads */
#define CAPTRANS_ITC_EV_BASE                0x00U
#define CAPTRANS_ITC_EV_CONNECTION_REQUEST  (CAPTRANS_ITC_EV_BASE + 0x01U)
#define CAPTRANS_ITC_EV_CONNECTION_CLOSED   (CAPTRANS_ITC_EV_BASE + 0x02U)
#define CAPTRANS_ITC_EV_ALARM_EXPIRED       (CAPTRANS_ITC_EV_BASE + 0x03U)
#define CAPTRANS_ITC_EV_TRANSCODE_TIMING    (CAPTRANS_ITC_EV_BASE + 0x04U)
#define CAPTRANS_ITC_EV_DECODE_DATA         (CAPTRANS_ITC_EV_BASE + 0x05U)
#define CAPTRANS_ITC_EV_SHUTDOWN_THREAD     (CAPTRANS_ITC_EV_BASE + 0x06U)
#define CAPTRANS_ITC_EV_CHECK_TTL           (CAPTRANS_ITC_EV_BASE + 0x07U)
#define CAPTRANS_ITC_EV_FLUSH_JOB_CUES      (CAPTRANS_ITC_EV_BASE + 0x08U)


typedef struct CAPTRANS_ITC_CONNECTION_REQUEST_PL_tag
{
    CAPTRANS_HTTP_Handle connection_handle;
    CAPTRANS_CONNECTION_TYPE connection_type;
    SYSTEMLOCATOR_Handle content_loc;
    char destination_address[64];
    CAPTRANS_CONTROL_MIME_TYPE mime_type;
}CAPTRANS_ITC_CONNECTION_REQUEST_PL;

typedef struct CAPTRANS_ITC_CONNECTION_CLOSED_PL_tag
{
    CAPTRANS_Handle connection_handle;
}CAPTRANS_ITC_CONNECTION_CLOSED_PL;

typedef struct CAPTRANS_ITC_STC_PL_ALARM_EXPIRED_tag
{
    MPM_STC_TAG stc_tag;
    uint32_t stc_context;
}CAPTRANS_ITC_STC_PL_ALARM_EXPIRED;

typedef struct CAPTRANS_ITC_TRANSCODE_TIMING_PL_tag
{
    MCM_MEDIACONN_HANDLE hMC;
    xint64_t orig_PTS;
    xint64_t tx_PTS;
    xint64_t tx_ms;
}CAPTRANS_ITC_TRANSCODE_TIMING_PL;


typedef struct
{
    CAPTRANS_CONTROL_Handle control_handle;
    ClockValue pts;
    const uint8_t* data;
    uint32_t data_length;
    CAPTRANS_INPUT_FLAGS aux_data;
}CAPTRANS_CONTROL_JOB_DECODE_DATA_PL;

/*===========================================================================*/
/**  @brief Creates and starts the various threads that are used by the
  *  CAPTRANS server component. Currently, these are the CAPTRANS_ITC_Thread.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  *  @post The threads used by the CAPTRANS server component will have been
  *        started
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ITC_Init(void);


/*===========================================================================*/
/**  @brief Destroys the various threads that are used by the CAPTRANS server
  *  component. Currently, these are the CAPTRANS_ITC_Thread. This is done by posting
  *  events to the threads' event queues which, when handled, allow the thread
  *  loops to expire
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  *  @post The threads used by the CAPTRANS server component will have been
  *        shut down
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ITC_Term(void);

/*===========================================================================*/
/**  @brief Event handler function, for CAPTRANS_ITC_EV_CONNECTION_REQUEST
  *  triggered from CAPTRANS_CONTROL_ConnectionRequest
  *
  *  @param[in] params       - CAPTRANS_ITC_CONNECTION_REQUEST_PL message payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoConnectionRequest(const void* params);

/*===========================================================================*/
/**  @brief Event handler function, for CAPTRANS_ITC_EV_CONNECTION_CLOSED
  *  triggered from CAPTRANS_CONTROL_ConnectionClosed
  *
  *  @param[in] params       - CAPTRANS_ITC_CONNECTION_CLOSED_PL message payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoConnectionClosed(const void* params);


/*===========================================================================*/
/**  @brief A callback function to inform CAPTRANS_CONTROL when the supplied PTS value is reached.
  *
  *  @param[in] params  Callback parameters
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoStcAlarmCallback(const void* params);

/*===========================================================================*/
/**  @brief A callback function to inform CAPTRANS_CONTROL when transcode timing is received.
  *
  *  @param[in] params  Callback parameters
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoTranscodeTimingCallback(const void* params);

/*===========================================================================*/
/**  @brief A callback function to inform CAPTRANS_CONTROL when transcode seek happens.
  *
  *  @param[in] params  Callback parameters
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoFlushJobCuesCallback(const void* params);

/*===========================================================================*/
/**  @brief Forward data to job thread
  *
  *  @param[in] params      - event payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoDecodeDataForward(const void* params);

/*===========================================================================*/
/**  @brief Perform TTL check on pending connection table
  *
  *  @param[in] params      - event payload
  */
/*===========================================================================*/
void CAPTRANS_CONTROL_DoCheckPendingTTL(const void* params);
#endif /* _CAPTRANS_ITC_H_ */
