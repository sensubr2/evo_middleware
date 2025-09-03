/*****************************************************************************
  
		  Copyright (c) Synamedia Limited 
   
	  P R O P R I E T A R Y & C O N F I D E N T I A L
   
	  The copyright of this code and related documentation together with
	  any other associated intellectual property rights are vested in
	  Synamedia Limited and may not be used except in accordance with the terms
	  of the licence that you have entered into with Synamedia Limited.
	  Use of this material without an express license from Synamedia Limited
	  shall be an infringement of copyright and any other intellectual
	  property rights that may be incorporated with this material.
 
*******************************************************************************
*                                                                             *
*  Project Name        :  Btmanager                                           *
*  Task/Module Name    :  Bluetooth hid service                               *
*  File Name           :  btmhidservice.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of bluetooth hid service handlings    *
*                                                                             *
*                                                                             *
******************************************************************************/


#include <stdio.h>
#include <fcntl.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <time.h>
#include "xbt.h"
#include "ucos.h"
#include "ucos_ii.h"
#include "type.h"

#include "apitype.h"
#include "apidev.h"
#include "apirtc.h"

#include "btmdebug.h"
#include "btmanager.h"
#include "btminit.h"
#include "btmhidservice.h"
#include "btmevent.h"
#include "btmrdevice.h"
#include "btmheadset.h"

#define BTM_AUDIO_STREAMING_TIMEOUT 300
#define BTM_A2DP_SOURCE_CONNECTION_TIMEOUT 2000
#define INVALID_HANDLE                             -1

typedef struct _A2DP_timer_struct
{
    UBYTE dev_address[BTM_DEVICE_ADDRESS_LENGTH];
    UBYTE if_name[BTM_DEVICE_ADDRESS_LENGTH];
    uint32_t req_id;
}A2DP_timer_struct;

static UBYTE streaming_dev_address[BTM_DEVICE_ADDRESS_LENGTH];
static ULONG streaming_timer_handle = INVALID_HANDLE;
static ULONG a2dp_status_timer_handle = INVALID_HANDLE;


static void BTMStopAudioStreamingTimer(void);
static void BTMStopA2DPSourceConnectionTimer(void);
static void BTMAudioStreamingTimerCB(ULONG timer_id, TAG user_data);
static void BTMCheckA2DPSourceConnectedTimerCB(ULONG timer_id, TAG user_data);

/******************************************************************************
 * Function:      BTMStopAudioStreamingTimer()
 * Inputs:        None
 * Returns:       STATUS
 * Description:   Stop the audio streaming timer.
 ******************************************************************************/
static void BTMStopAudioStreamingTimer()
{
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Stop streaming timer{timer_id = %d}", streaming_timer_handle));
    if(streaming_timer_handle != API_TIMER_ID_INVALID)
    {
        APIClearTimerCallback(streaming_timer_handle);
        streaming_timer_handle = API_TIMER_ID_INVALID;
    }
}
/******************************************************************************
 * Function:      BTMStopA2DPSourceConnectionTimer()
 * Inputs:        None
 * Returns:       STATUS
 * Description:   Stop the A2DPSourceConnection timer.
 ******************************************************************************/

static void BTMStopA2DPSourceConnectionTimer(void)
{
    if(a2dp_status_timer_handle != API_TIMER_ID_INVALID)
    {
        APIClearTimerCallback(a2dp_status_timer_handle);
        a2dp_status_timer_handle = API_TIMER_ID_INVALID;
    }
}

/******************************************************************************
 * Function:      BTMStartAudioStreamingForTimerReq()
 * Inputs:        None
 * Returns:       STATUS
 * Description:   Stop the audio streaming timer.
 ******************************************************************************/
STATUS BTMStartAudioStreamingForTimerReq(const char* address)
{
    STATUS status = OK;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Start streaming req from timer{address = %s Streaming_adddr = %s}", address,streaming_dev_address));
    // Before processing the timer request, if stop encountered means, address will be empty.
    if(!strcmp((const char*)streaming_dev_address, (const char*)address))
    {
        BTMStartAudioStreaming(address);
    }	
    return status;
}

/******************************************************************************
 * Function:      BTMStartAudioStreaming()
 * Inputs:        ifname, device address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start the audio streaming for connected device.
 ******************************************************************************/
STATUS BTMStartAudioStreaming(const char* address)
{
    uint8_t state;
    STATUS ret_val = OK;
    uint8_t status;
    char addr[BTM_DEVICE_ADDRESS_LENGTH];

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Start streaming {addr = %s}", address));

#ifdef ENABLE_BTM_AUDIOCAPTURE_SUPPORTED
    do
    {
        BTMStopAudioStreamingTimer();
        BTMStopA2DPSourceConnectionTimer();
        ret_val = SHIMGetStreamingStatus(&status, addr);
        if(status)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "{ERROR} Already streaming is going %s", addr));
            break;
        }
        // no streaming, check pulse state is closed/closing
        state = SHIMGetPulseAudioState();
        if(state)
        {
            strcpy((char*)streaming_dev_address, address);
            //start the timer.
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "{ERROR} Audiocapture state is not closed{%d} {Starting timer}", state));
            if (APISetTimerCallback(
                                            (BTM_AUDIO_STREAMING_TIMEOUT),
                                            (TAG)streaming_dev_address,
                                            BTMAudioStreamingTimerCB,
                                            &streaming_timer_handle) != OK)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "timer set address = %s timer_id = %d delay = %d", address, streaming_timer_handle, BTM_AUDIO_STREAMING_TIMEOUT));
            }
            break;
        }
        ret_val = SHIMStartBluetoothAudioStreaming(address);
        if(ret_val == NOT_OK)
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Streaming start failed{address = %s}", address));
            break;
        }
        strcpy((char*)streaming_dev_address,address);

    }while(0);
#endif
    return ret_val;
}

/******************************************************************************
 * Function:      BTMStopAudioStreaming()
 * Inputs:        device address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Stop the audio streaming for connected device.
 ******************************************************************************/
STATUS BTMStopAudioStreaming(const char* address)
{
    STATUS ret_val = OK;
    uint8_t status=0;
    char addr[BTM_DEVICE_ADDRESS_LENGTH] = {0};

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Stop streaming {addr = %s}", address));

#ifdef ENABLE_BTM_AUDIOCAPTURE_SUPPORTED
    do
    {
        ret_val = SHIMGetStreamingStatus(&status, addr);
        if(status && !strcmp(addr, address))
        {
            memset(streaming_dev_address, 0x0, BTM_DEVICE_ADDRESS_LENGTH);
            // Stop the timer if running.
            BTMStopAudioStreamingTimer();
            ret_val = SHIMStopBluetoothAudioStreaming(address);
            if(ret_val == NOT_OK)
            {
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "Streaming stop failed{address = %s}", address ));
                break;
            }
        }
        else
        {
            BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "either streaming is not going/Invalid address{status = %d, Streaming_addr = %s req_address = %s}", status, addr, address ));
        }
    }while(0);
#endif
    return ret_val;
}
/******************************************************************************
 * Function:      BTMStartTimerForA2DPSourceConnection()
 * Inputs:        device address
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start the timer to check A2DP source is connected.
 ******************************************************************************/
STATUS BTMStartTimerForA2DPSourceConnection(const char* address,const char* if_name,uint32_t req_id)
{
    STATUS ret_val = OK;
    do
    {
        A2DP_timer_struct *a2dp_st = NULL;
        a2dp_st = (A2DP_timer_struct*)malloc(sizeof(A2DP_timer_struct));
        strcpy((char*)a2dp_st->dev_address, address);
        strcpy((char*)a2dp_st->if_name,if_name);
        a2dp_st->req_id = req_id;
        if (APISetTimerCallback(
                                            (BTM_A2DP_SOURCE_CONNECTION_TIMEOUT),
                                            (TAG)a2dp_st,
                                            BTMCheckA2DPSourceConnectedTimerCB,
                                            &a2dp_status_timer_handle) != OK)
            {
                ret_val = NOT_OK;
                BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_CRITICAL, "timer set address = %s timer_id = %d delay = %d", address,a2dp_status_timer_handle, BTM_A2DP_SOURCE_CONNECTION_TIMEOUT));
            }
            break;
    }while(0);
    return ret_val;
}

/******************************************************************************
 * Function:      BTMAudioStreamingTimerCB()
 * Inputs:        timer_id, user_data
 * Ouputs:        None
 * Returns:       None
 * Description:   BTMAudioStreamingTimerCB.
 ******************************************************************************/
static void BTMAudioStreamingTimerCB(ULONG timer_id, TAG user_data)
{
    BTM_PL_AUDIO_STREAMING_TIMER_EXPIRED expiry;
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));
    expiry.timer_id = timer_id;
    strcpy((char*)expiry.addr, (const char*)user_data);
    if (OSQEasyPost(
            &expiry,
            sizeof (BTM_PL_AUDIO_STREAMING_TIMER_EXPIRED),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_AUDIO_STREAMING_TIMER_EXPIRED) != OK)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION,
                "Posting BTM_EV_AUDIO_STREAMING_TIMER_EXPIRED failed"));
    }
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Exit"));
}

/******************************************************************************
 * Function:      BTMCheckA2DPSourceConnectedTimerCB()
 * Inputs:        timer_id, user_data
 * Ouputs:        None
 * Returns:       None
 * Description:   On Expiry of timer check A2DP source is connected.
 ******************************************************************************/
static void BTMCheckA2DPSourceConnectedTimerCB(ULONG timer_id, TAG user_data)
{
    BTM_PL_AUDIO_A2DP_CONN_TIMER_EXPIRED expiry;
    A2DP_timer_struct *a2dp_st = (A2DP_timer_struct*)user_data;;

    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Entry"));

    expiry.timer_id = timer_id;
    strcpy((char*)expiry.addr, (const char*)a2dp_st->dev_address);
    strcpy((char*)expiry.ifName,(const char*)a2dp_st->if_name);
    expiry.req_id = a2dp_st->req_id;
    if (OSQEasyPost(
            &expiry,
            sizeof (BTM_PL_AUDIO_A2DP_CONN_TIMER_EXPIRED),
            BTM_EV_QUEUE,
            DUMMY_TASK,
            DUMMY_TASK,
            BTM_EV_A2DP_CONNECTION_TIMER_EXPIRED) != OK)
    {
        BTM_DEBUG((BTM_DEBUG_HEADER,CORE_SEVERITY_CAUTION,
                "Posting BTM_EV_A2DP_CONNECTION_TIMER_EXPIRED failed"));
    }
    if(a2dp_st != NULL)
    {
        free(a2dp_st);
    }
    BTM_DEBUG((BTM_DEBUG_HEADER, CORE_SEVERITY_NONE, "Exit"));
}

