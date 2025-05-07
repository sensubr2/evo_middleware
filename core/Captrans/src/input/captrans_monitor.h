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

#ifndef _CAPTRANS_MONITOR_H_
#define _CAPTRANS_MONITOR_H_

#include "poll.h"
#include "systemitc_api.h"

/* Device monitor queue */
extern SYSTEMITC_API_QUEUE* CAPTRANS_INPUT_DEVMON_QUEUE;

/* Device Monitor Events and Payloads */
#define CAPTRANS_DEVMON_EV_BASE              0x40U
#define CAPTRANS_DEVMON_EV_ADD_MONITOR       (CAPTRANS_DEVMON_EV_BASE + 0x01U)
#define CAPTRANS_DEVMON_EV_REMOVE_MONITOR    (CAPTRANS_DEVMON_EV_BASE + 0x02U)
#define CAPTRANS_DEVMON_EV_SHUTDOWN_THREAD   (CAPTRANS_DEVMON_EV_BASE + 0x03U)
#define CAPTRANS_DEVMON_EV_TEST_POLL         (CAPTRANS_DEVMON_EV_BASE + 0x04U)

typedef struct captrans_devmon_pl_add_monitor
{
    uint32_t stream_handle;
    int      device_fd;
}CAPTRANS_DEVMON_PL_ADD_MONITOR;

typedef struct captrans_devmon_pl_remove_monitor
{
    uint32_t stream_handle;
    sem_t    *p_poll_sem;
}CAPTRANS_DEVMON_PL_REMOVE_MONITOR;


SYSTEM_STATUS CAPTRANS_INPUT_DevMon_Init(void);
SYSTEM_STATUS CAPTRANS_INPUT_DevMon_Term(void);

/*===========================================================================*/
/**  @brief Updates the device monitor list and the poll list with the details
  *  of a device that is to be added. The poll list must contain only a single
  *  reference to a device fd, and so a check is made to ensure that duplicates
  *  aren't added.
  *
  *  @param[in] payload - contains the device type, its fd and the handle of
  *             the stream on which it is used.
  *
  *  @post The supplied device is added to the device monitor and poll lists
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DoAddDeviceMonitor(const void *payload);

/*===========================================================================*/
/**  @brief Removes any entries from the device monitor list and the poll list
  *  that are associated with the supplied stream handle. At the current time,
  *  only a single elementary filter may be associated with a stream but this
  *  may change in future
  *
  *  @param[in] payload - contains the stream handle
  *
  *  @post The identified device(s) are removed from the device monitor and
  *        poll lists
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DoRemoveDeviceMonitor(const void *payload);

/*===========================================================================*/
/**  @brief Handles the arrival of an event from the drivers pertaining to a
  *  particular device. The device monitor list is scanned to find each stream
  *  associated with the given device fd and for each one the appropriate
  *  action is taken depnding upon the event received.
  *
  *  At this time, there should only be one device per stream (and vice versa)
  *  so more work may be needed to ensure that we don't try to get the same
  *  events multiple times because of duplicate entries in the monitor list.
  *
  *  @param[in] device_fd - the device for which an event has been received
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DevMonHandleDeviceEvent(int device_fd);

#endif

