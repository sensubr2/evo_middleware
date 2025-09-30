/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CLOUD sync
*  Task/Module Name    : Clpoud Sync
*  File Name           : linear_booking.h
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file provides the interfaces required to listen to changes
*                       in planner database which need to be updated ot cloud.
******************************************************************************/

#ifndef LINEAR_BOOKING_SYNC_H_
#define LINEAR_BOOKING_SYNC_H_


typedef struct _LINEAR_BOOKING_DB_UPDATE_PAYLOAD_
{
    ULONG prog_id;
    ULONG reason;
    ULONG num_of_properties;
    ULONG updated_props[DP_DB_PLANNER_MAX_UPDATED_PROPERTIES];
}LINEAR_BOOKING_DB_UPDATE_PAYLOAD;

typedef struct _LINEAR_BOOKING_DB_DELETED_PAYLOAD_
{
    ULONG prog_id;
    DP_PVR_PLANNER_PROPS_VALUES planner_prop;
}LINEAR_BOOKING_DB_DELETED_PAYLOAD;

/*! @brief Linear Booking Events */
typedef enum _LINEAR_BOOKING_EVENT_
{
    LINEAR_BOOKING_EVENT_UNDEF                 = 0, /*!< @brief  Undefined value */
    LINEAR_BOOKING_EVENT_HTTP_RESPONSE_RECEIVED = 1, /*HTTP response event for the sync request*/
    LINEAR_BOOKING_EVENT_PERFORM_SYNC = 2, /*event to perform sync with the input content identifier*/
    LINEAR_BOOKING_EVENT_EVENT_SYNCED = 3, /*event has been synced successfully with LPS*/
    LINEAR_BOOKING_EVENT_EVENT_DELETED = 4, /*event should delete episode with cloud */

    /* This LINEAR_BOOKING_EVENT_START_SYNC_TO_MOVE_TO_CONNECTED_MODE will be posted from NWM To CLOUD_SYNC component
     * to sync all the DELETED table content and PENDING events which are present in planner & Signup with cloud
     * In this time, Box is reachable to Cloud because NWM is already verified with /ctap/about/ and informed cloud sync to sync.
     * Until Cloud Sync informs NWM, box will not go to connected Mode */
    LINEAR_BOOKING_EVENT_START_SYNC_TO_MOVE_TO_CONNECTED_MODE = 5,

    /* During TLC to Connected Mode, Cloud Sync component sync all the DELETED table content and PENDING events which are present in
     * planner & signup db with cloud in async way. In this time, LPS gives backs to STB that, how much time will take to complete
     * to all the action ( DELETE, BOOKINGS) in seconds. Those much time, STB will wait and then this event will be posted */
    LINEAR_BOOKING_EVENT_START_AUDIT = 6,
    LINEAR_BOOKING_EVENT_LAST_VALUE                 /*!< @brief  Not used */
}LINEAR_BOOKING_EVENT;





/**  @brief Initializes the Linear booking module
  *  @param[in] : None
  *  @retval status.
  *  Registers itself with dbmanger to recieve updates on the interested properties
  */

SYSTEM_STATUS LINEAR_BOOKING_Init(void);


/**  @brief Notification Listener for data provider updates
  *  @param[in] : client_handle - registered client handle
  *               event -  received event
  *               payload - event payload
  *  @retval None.
  *  Acts on the notification received from the data provider
  */
void LINEAR_BOOKING_DBListenerCB(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload);


/**  @brief Termination of Liear booking plugin module
  *  @param[in] : None
  *  @retval None.
  *  De-intializes the componenets initialized in Linear booking plugin init call.
  */
void LINEAR_BOOKING_Term(void);



#endif /* !LINEAR_BOOKING_SYNC_H_ */

