/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_stubs.c
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*******************************************************************************/
#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"

#include <fcntl.h>
#include <semaphore.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "ucos.h"
#include "hdicore.h" /* driver sync sem */
#include "common.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxelementaryfilter.h"
#include "demuxsectionfilter.h"
#include "demuxclockfilter.h"
#include "demuxtpidfilter.h"
#include "demuxtschannel.h"
#include "demuxremux.h"
#include "clocksync.h"

#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"

HDI_STATUS CORESetDemuxesXt(DEVICE_NO demuxes){
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "demuxes = %d", demuxes);
     DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
    return OK;
}

HDI_STATUS CORESetDemuxCapabilitiesXt(DEVICE_NO device_no, DEMUX_CAPABILITY * pcap){
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "\ndevice no            = %d"
                      "capability           = %x\n"
                      "num_data_filters     = %d\n"
                      "num_section_filters  = %d\n",
                        device_no, pcap->capability, pcap->num_data_filters, pcap->num_section_filters);
	DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
	return OK;
}

HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder){
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "decoder = %d", decoder);
    stop_decoders();
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
    return OK;
}

HDI_STATUS HDIStopVideoXt(DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode){
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "decoder = %d, stop mode = %d", decoder, video_stop_mode);
    stop_decoders();
    DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
    return OK;
}

HDI_STATUS H2CAV_ConfigureDecoder(DEVICE_NO decoder, UBYTE pidType, int tsMode){
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "decoder = %d, pidType = %d, tsMode = %d", decoder, 
                                                                   pidType,
                                                                   tsMode);
    configure_video_decoder();
	DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
    return OK;
}

/* OS abstraction calls */
OS_STATUS OSAddTask(void(* task)(void * pd),
                    UBYTE priority, 
                    ULONG * stack_start, 
                    USHORT stack_size)
{
    int        Status = 0;
    pthread_t  thread_id;
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "func = %p", task);
    if((Status = pthread_create(&thread_id, NULL, task, NULL)) != 0)
    {   
        DMX_DBG(FEATURE_DMX_REST_ALL,DMX_MSG, "task creation FAILED!! os_err = %d", Status);
		DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
        return;
    }
	DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
    return 0;
}

/*sem array*/
#define OS_MAX_SEM 20

sem_t sem_array[OS_MAX_SEM];
int   sem_count;

OS_EVENT * OSSemCreate(USHORT cnt)
{
    OS_EVENT *retval = NULL;
    sem_t ret_sem;
  DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "cnt = %d", cnt);
    retval = (OS_EVENT *)malloc(sizeof(OS_EVENT));
    sem_init(&sem_array[sem_count], 0, cnt);
    retval->OSEventPtr = &sem_array[sem_count];
    sem_count++;
	DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
    return retval;
}

static void GetAbstimeFromTimeout(USHORT ticks, struct timespec *abstime)
{
    clock_gettime(CLOCK_REALTIME, abstime);
  DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "ticks = %d",ticks);
    abstime->tv_sec  += ticks / 100UL;
    abstime->tv_nsec += (ticks % 100UL) * (1000000000UL / 100UL);
    if(abstime->tv_nsec > (1000000000))
    {
        abstime->tv_sec += 1;
        abstime->tv_nsec -= (1000000000);
    }
	DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "");
	return;
}

void OSSemPend(OS_EVENT * pevent, USHORT timeout, UBYTE * err)
{
    sem_t *pend_sem = (sem_t *)pevent->OSEventPtr;
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "pevent = %p", pevent);
    
    if(timeout == 0)
        sem_wait(pend_sem);
    else{
        struct timespec *abs;
        GetAbstimeFromTimeout(timeout, &abs);
        sem_timedwait(pend_sem, abs);
    }

    DMX_DBG(DMX_XIT, "returning OK");
    *err = 0;
    return;
}

OS_STATUS OSSemPost(OS_EVENT * pevent)
{
    sem_t *post_sem = (sem_t *)pevent->OSEventPtr;
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_NTRY, "pevent = %p", pevent);

    sem_post(post_sem);
    DMX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning OK");
    return 0;
}

