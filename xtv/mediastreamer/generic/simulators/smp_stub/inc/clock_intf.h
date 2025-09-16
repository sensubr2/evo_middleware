/***************************************************************************
 *  Copyright (c) 2004,2005, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: clock_intf.h $
 *  $brcm_Revision: 97038_NDS_CDI7_Integration/7 $
 *  $brcm_Date: 12/27/04 3:55p $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: $
 * 
 ***************************************************************************/

#ifndef CLOCK_INTF_H__
#define CLOCK_INTF_H__

typedef enum
{
    CLOCK_NO_DEVICE,
    CLOCK_TRANSPORT,
    CLOCK_AUDIO_DECODER,
    CLOCK_VIDEO_DECODER
} ClockSyncDevsEnum;

typedef enum
{
    CLOCK_FIRST_PTS,
    CLOCK_PTS_ERROR
} ClockSyncUpdateEnum;

/*
 * Parameters: int   - deviceId
 *             void* - a pointer to the ClockValue structure
 * 
 * NOTE: the void pointer is used so the clocksync.h file does not 
 *       have to be included in all files that use this file.
 */
typedef void (*CLOCKSYNC_GET_DATA_CB)(int, void*);

/*
 * Parameters: int   - deviceId
 *             bool  - is the device now the source or not?
 * 
 */
typedef void (*CLOCKSYNC_SET_SOURCE_CB)(int, bool);

/*
 * Parameters: int   - deviceId
 *             int   - update type: ClockSyncUpdateEnum
 *             void* - a pointer to the ClockValue structure of the new value
 * 
 * NOTE: the void pointer is used so the clocksync.h file does not 
 *       have to be included in all files that use this file.
 */
typedef void (*CLOCKSYNC_UPDATE_CB)( int, void *);

/*
 * Parameters: int   - deviceId
 *             int   - update type: ClockSyncUpdateEnum
 *             void* - a pointer to the ClockValue structure of the new value
 * 
 * NOTE: the void pointer is used so the clocksync.h file does not 
 *       have to be included in all files that use this file.
 */
typedef void (*CLOCKSYNC_NOTIFY_CB)( int, void *);

/*
 * Parameters: int   - deviceId
 *             int   - connecting device ID
 *             int   - ClockSyncDevsEnum- device type
 * 
 * NOTE: the void pointer is used so the clocksync.h file does not 
 *       have to be included in all files that use this file.
 */
typedef int (*CLOCKSYNC_DETACH_CB)( int, int, int );


/*
 * Parameters: int - clocksync device ID
 *             int - connecting device ID
 *             int - ClockSyncDevsEnum - which device
 *             CLOCKSYNC_GET_DATA_CB - callback to acquire the clock data
 *             CLOCKSYNC_UPDATE_CB - callback to update device local clock
 *             CLOCKSYNC_SET_SOURCE_CB - callback to notify source it is master
 * 
 * The connecting client will call this function to attach to the Clock sync
 * device. The client must pass in a function of type CLOCKSYNC_GET_DATA_CB which
 * will be called by the Clock Synce device to acquire the clock data.
 */
typedef int (*CLOCKSYNC_ATTACH_CB)(int, int, int, CLOCKSYNC_GET_DATA_CB, 
    CLOCKSYNC_UPDATE_CB, CLOCKSYNC_SET_SOURCE_CB);

typedef struct
{
    uint8_t max_instance;
    CLOCKSYNC_ATTACH_CB     cbAttach;
    CLOCKSYNC_DETACH_CB     cbDetach;
    CLOCKSYNC_NOTIFY_CB     cbFirstPts;
    CLOCKSYNC_GET_DATA_CB   cbGetData;
    int     *id;
} ClockSyncAttachTable;

#endif /* CLOCK_INTF_H__ */
