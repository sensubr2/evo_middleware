/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Disk destination filter header file
 
  ===========================================================================
  VSS file:    $Workfile: monitor.h $    $Revision:
  VSS last change:    $Author: Ymirsky $     $Date:     $Modtime:
 
\*****************************************************************************/

#ifndef MONITOR_H
#define MONITOR_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "item.hpp"
#include "timer.hpp"
extern "C"
{
#include "ms_types.h"
}
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_MONITOR_CLIENTS    (10)  /* Billy TBD move to (max_monitors_per_item * max_item).
					add max_monitors_per_item to MS.CFG. */



namespace MSCPP
{


enum MONITOR_UPDATE_TYPE
{
    E_MONITOR_UPDATE_TYPE_INVALID,
    E_MONITOR_I_WILL_UPDATE_YOU,
    E_MONITOR_POLL_CHAIN_EVERY_X_MSEC,   /* using ITEM_QueryUserPosition */
    E_MONITOR_UPDATE_TYPE_LAST
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
class MONITOR
{

public:
/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: initializes monitors manager.
  \Parameters: None
  \Returns: MS_STATUS_OK
\*===========================================================================*/
				       

/*===========================================================================*/
static MS_STATUS StartMonitor(
    _in_ ITEM                           *p_item,
    _in_ XULONG                          monitor_id,
    _in_ const ITEM_MONITOR_REQUEST     *p_monitor_request,
    _in_ MONITOR_UPDATE_TYPE             update_type,
    _in_ XULONG                          chain_poll_msec);
/*!<
  \Description: start an already created monitor.
  \Parameters: 
    \- p_item : the current item
    \- monitor_id : unique identifier of monitor request
    \- p_monitor_request : struct describing what/when the monitor shall report
    \- update_type : update initiated by filter or by monitor polling the chain
    \- chain_poll_msec : recommended poll frequency for optimally generating 
                         this monitor's notifications
  \Returns: MS_STATUS_OK on success
            MS_STATUS_ERROR otherwise, e.g. not enough mem for new monitor
	    or invalid parameters
\*===========================================================================*/


/*===========================================================================*/
static void UpdateStatus(
    _in_ ITEM                           *p_item,
    _in_ XBOOL  is_in_packets,
    _in_ XI64   *p_position_packet_number64,
    _in_ XI64   *p_position_bytes64);
/*!<
  \Description: updates monitor engine of an item's progress status.
                this may cause a notification(s) to be generated.
  \Parameters: 
    \- p_item : the item whose progress is being reported
    \- is_in_packets: whether the position update is done on a packet size basis
       or bytes. invalidates one of p_position_packet_number64/p_position_bytes64.
    \- p_position_bytes64: progress in chain in bytes. If this parameter is 
       specified, it will not be converted to packets, as it is possible that 
       in this chain (i.e. PDL) there is no packet size
    \- position_packet_number64 : progress in chain, in packets.
       the monitor will translate it to bytes, if bytes report was requested,
       or use MDI to translatre it to position, if required.

       design considerations:
       **********************
   
       The monitor does the packet-to-time cnversion. We can't use the transition 
       controller, as we may disturb the get position state machine (the get/set 
       position are one-at-a-time, while many monitors can run in background).

  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
static MS_STATUS StopMonitor(
    _in_ XULONG                    monitor_id);
/*!<
  \Description: stops an already started monitor.
  \Parameters: 
    \- monitor_id : unique identifier of monitor request
  \Returns: MS_STATUS_OK on success
            MS_STATUS_ERROR otherwise, e.g. id not found
\*===========================================================================*/

private:

#define MS_MONITOR_DELTA_IN_MILLI   (100)

struct MONITOR_CLIENT_DATA
{
    /* item info - common  to all this item's monitors */
    ITEM                    *p_item;

    /* monitor-specific info */
    XULONG                   monitor_id;
    ITEM_MONITOR_REQUEST     monitor_request;
    MONITOR_UPDATE_TYPE      update_type;
    XULONG                   chain_poll_msec;
    XI64                     latest_progress_in_packets64;
    XI64                     latest_progress_in_bytes64;
    XULONG                   last_poll_time_msec;
    XULONG                   last_notification_time_msec;
    XI64                     last_notification_bytes64;
    XI64                     last_notification_position_milli64;

};

static MONITOR_CLIENT_DATA Clients[MAX_MONITOR_CLIENTS];
static TIMER               MonitorsTimer;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void HandleMonitorEvents(void);

static void ProcessMonitorEvents(
    _out_ XULONG *next_event_time);

static XBOOL IsBytesProgressedEnough(
    _in_  MONITOR_CLIENT_DATA *p_client);

static void ConvertBytesProgressToTimeProgress(
    _in_ MONITOR_CLIENT_DATA *p_client);

static XBOOL CheckPollTimeArrived(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time);

static void CheckMaxTimeArrived(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time,
    _out_ XBOOL               *p_is_generate_notification);

static void CheckProgress(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _out_ XBOOL               *p_is_generate_notification);

static void CheckMinTimeArrived(
    _in_  MONITOR_CLIENT_DATA *p_client,
    _in_  XULONG              current_time,
    _out_ XBOOL               *p_is_generate_notification);

static void GenerateNotificationForClient(
    _in_ MONITOR_CLIENT_DATA *p_client,
    _in_ XULONG              current_time,
    _in_ XI64                *p_latest_position64);

static void PollClient(
    _in_ MONITOR_CLIENT_DATA *p_client,
    _in_ XULONG              current_time);

static XULONG GetClientNextTimer(
    _in_ MONITOR_CLIENT_DATA *p_client,
    _in_ XULONG               current_time);

static void MonitorsTimerCallback(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner);

#ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
static void ConvertPacketToTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info);
#endif

/* Validation function for assert (not compiled in non_debug version) */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static XBOOL IsMaxTimeWithDeltaPassed(
    _in_ XULONG max_time,
    _in_ XULONG time_passed);

static const char *ItemMonitorNfyTypeToStr(
    _in_ ITEM_MONITOR_TYPE type);
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
				       
};
};
#endif  /* MONITOR_H */
