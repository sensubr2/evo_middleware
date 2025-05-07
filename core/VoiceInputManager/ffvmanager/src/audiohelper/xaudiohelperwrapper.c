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
    *
    * Project Name             : FFV
    * Task/Module Name         : FFV Process
    * File Name                : xaudiohelperwrapper.c
    * Author                   : Atul
    * Description              : Wrapper on top of OEM libs.
    ***********************************************************************/

#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>


/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"

/* POSIX headers. */
#include <sys/mman.h>
#include <poll.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"


#include "ffvdebug.h"
#include "xaudioipc.h"
#include "xaudiohelperwrapper.h"
#include "xaudioio.h"
#include "ucos_ii.h"
#include "ucos.h"
#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_lib.h"
#endif

#define MAX_DEV_LENGTH (64U) // NDS_MAX_DEV_LENGTH
#define MAX_FILE_LENGTH   128

#define XAUDIO_READ_TASK_STACK_SIZE        (512*1024U)
#define XAUDIO_READ_BUFFER_SIZE            (52*1024U)
#define XAUDIO_READ_TASK_PRIORITY     19

#define XAUDIO_OUTPUT_FILE_STR     "/tmp/xaudio_capture%i.bin"

static XAudioIOInterfaceV0 Interface = {0};
static XAudioIODeviceInfo *xaudDeviceInfo = NULL;
static int32_t *fd = NULL;
uint32_t  numDevices = 0;


static int32_t write_fd = -1;
static OS_EVENT *start_data;
volatile int32_t stop_read = 0;
static uint8_t buffer[XAUDIO_READ_BUFFER_SIZE];
int file_fd = -1;


static void xaudio_read_data_task(void* arg)
{
    int32_t bytes_read = 0;
    ssize_t bytes_written = 0;
    uint32_t idx = *(uint32_t*)arg;
    UBYTE os_err = 0;
    uint32_t events;
    int ret = 0;
    struct pollfd fd_s;

STOP:

    OSSemPend(start_data,OS_NO_TIMEOUT,& os_err);
    if(os_err!=OS_NO_ERR)
    {
        FFV_D_ERROR(("xaudio_read_data_task:: Failed to acquire semaphore"));
        return NOT_OK;
    }
    FFV_D_INFO(("xaudio_read_data_task:: Starting Data Read. write_fd=%d [idx]=%d",write_fd, idx));
    while(1)
    {
        fd_s.fd = fd[idx];
        fd_s.events = POLLPRI;
        fd_s.revents = 0;
        if (stop_read == 1)
        {
            FFV_D_INFO(("xaudio_read_data_task:: Stop Read!!!!Wait for start"));
            stop_read = 0;
            (Interface.flushFunc)(fd[idx]);
            goto STOP;
        }
        FFV_D_INFO(("xaudio_read_data_task::Set the Poll..."));
        ret = poll(&fd_s,1,500);
        if(ret < 0)
        {
            FFV_D_ERROR(("xaudio_read_data_task:: Poll failed!!!!"));
        }
        if((ret == 0)||(write_fd < 0))
        {
            FFV_D_INFO(("xaudio_read_data_task :: Poll timeout!!!!"));
            continue;
        }

        /* Poll() has been removed as When we were integrating FFV, KAON asked Broadcom about the poll()
           method vs. read() method, and Broadcom told KAON that it was agreed with Synamedia *not* to use the poll method */
        (Interface.getEventsFunc)(fd[idx],&events);
        bytes_read = (Interface.readFunc)(fd[idx], buffer, (size_t)XAUDIO_READ_BUFFER_SIZE);
        if (bytes_read < 0)
        {
            switch(bytes_read)
            {
                case XAUDIOIO_ERROR_NO_MEMORY:
                    FFV_D_ERROR(("xaudio_read_data_task:: Error: XAUDIOIO_ERROR_NO_MEMORY"));
                    break;
                case XAUDIOIO_ERROR_NO_DEVICE:
                    FFV_D_ERROR(("xaudio_read_data_task:: Error: XAUDIOIO_ERROR_NO_DEVICE"));
                    break;
                case XAUDIOIO_ERROR_UNSPECIFIED:
                    FFV_D_ERROR(("xaudio_read_data_task:: Error: XAUDIOIO_ERROR_UNSPECIFIED"));
                    break;
            }
        }
        else if(bytes_read > 0)
        {
            /*TODO : This we need to remove once we get a fix from xadio lib.
              Now this is a workaround to fix the bug of Xaudio lib, we had
              to create a file and write the data using writeFunc().
            */
            ////////////////////////////////////////////////////////////////
            (Interface.writeFunc)(fd[idx],buffer,bytes_read);
            ///////////////////////////////////////////////////////////////
            bytes_written = write(write_fd, &buffer, (size_t)bytes_read);
            if (bytes_written == -1)
            {
                FFV_D_ERROR(("xaudio_read_data_task:: pipe write error: [%d]", bytes_written));
                perror("write into /fifo/audiohelper::");
            }
            else if (bytes_written < bytes_read)
            {
                FFV_D_ERROR(("xaudio_read_data_task:: Less bytes written on pipe: Requested Bytes [%d] Bytes Written [%d]",bytes_read, bytes_written));
            }
            FFV_D_INFO(("xaudio_read_data_task::[%d] pushed into fifo", bytes_read));
            memset_s(buffer, sizeof(XAUDIO_READ_BUFFER_SIZE), 0x00, sizeof(XAUDIO_READ_BUFFER_SIZE));
            }
        else
        {
            FFV_D_INFO(("xaudio_read_data_task::No Audio on MIC!!!!"));
        }
        sleep(0.020);
    }
    return;
}


SYSTEM_STATUS xaudio_helper_warpper_set_write_fd(int32_t fd)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    if (fd < 0)
    {
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        FFV_D_ERROR(("xaudio_helper_warpper_set_write_fd::Write fd invalid!!!fd {%d} \n",fd));
    }
    else
    {
        write_fd = fd;
        FFV_D_INFO(("xaudio_helper_warpper_set_write_fd:: write_fd=%d",fd));
    }
    return(status);

}

SYSTEM_STATUS xaudio_helper_warpper_init_and_configure(const int priority)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret = 0;
    uint32_t versions = 0;
    uint32_t idx = 0;
    pthread_t thread_id;
    char filename[MAX_FILE_LENGTH] = {0, };

    start_data = OSSemCreate(0);
    ret = xaudio_io_initialise(priority);
    if (ret != 0)
    {
        FFV_D_ERROR(("xaudio init Failed !!!ret {%d} \n",ret));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        return (status);
    }
    xaudio_io_get_interface_versions(&versions);
    FFV_D_INFO(("xaudio version {0x%x} \n",versions));
    if(versions == XAUDIOIO_INTERFACE_V0)
    {
        xaudio_io_get_interface(XAUDIOIO_INTERFACE_V0, &Interface);
    }
    else
    {
        FFV_D_ERROR(("xaudio interface version is Wrong"));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        return (status);
    }
    ret = (Interface.numDevicesFunc)(&numDevices);
    FFV_D_INFO(("xaudio number of supported devices {%d} \n",numDevices));
    if((ret != 0) || numDevices == 0)
    {
        FFV_D_ERROR(("Not able to get devices!!!ret {%d} \n",ret));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        return (status);
    }

    xaudDeviceInfo = (XAudioIODeviceInfo *)malloc(sizeof(XAudioIODeviceInfo) * numDevices);
    fd = (int *)malloc(sizeof(int) * numDevices);
    memset_s(fd,sizeof(int) * numDevices, 0x00, sizeof(int) * numDevices);

    for(idx = 0; idx < numDevices; idx++)
    {
        xaudDeviceInfo[idx].device.name = (char*) malloc(MAX_DEV_LENGTH);
        memset_s(xaudDeviceInfo[idx].device.name, MAX_DEV_LENGTH, 0x00, MAX_DEV_LENGTH);
        xaudDeviceInfo[idx].device.length = MAX_DEV_LENGTH;

        ret = Interface.byNumFunc(idx, xaudDeviceInfo + idx);
        if (ret != 0)
        {
            FFV_D_ERROR(("Not able to get Device Info !!!ret {%d} \n",ret));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            return (status);
        }
        FFV_D_INFO(("by byNumFunc : xaudDeviceInfo[%d].device %s len : %d\n ", idx, xaudDeviceInfo[idx].device.name, xaudDeviceInfo[idx].device.length));
        FFV_D_INFO(("deviceMode %d, sampleFormats %d, sampleRates %d, sampleSizes %d, bufferSize %ld\n",
                    xaudDeviceInfo[idx].deviceMode, xaudDeviceInfo[idx].sampleFormats,
                    xaudDeviceInfo[idx].sampleRates, xaudDeviceInfo[idx].sampleSizes,
                    xaudDeviceInfo[idx].bufferSize));

        if(xaudDeviceInfo[idx].device.length)
        {
            Interface.byNameFunc(xaudDeviceInfo[idx].device, xaudDeviceInfo + idx);
            FFV_D_INFO(("by byNameFunc : xaudDeviceInfo[%d].device %s len : %d\n ", idx, xaudDeviceInfo[idx].device.name, xaudDeviceInfo[idx].device.length));
            FFV_D_INFO(("deviceMode %d, sampleFormats %d, sampleRates %d, sampleSizes %d, bufferSize %ld\n",
                        xaudDeviceInfo[idx].deviceMode, xaudDeviceInfo[idx].sampleFormats,
                        xaudDeviceInfo[idx].sampleRates, xaudDeviceInfo[idx].sampleSizes,
                        xaudDeviceInfo[idx].bufferSize));
        }
    }

    for(idx = 0; idx < numDevices; idx++)
    {
        /*Need to check the received values from driver and set here. how to decide which one to use SYSTEMCONFIG_STATUS_NOT_OK;
          XAudioIODeviceConfig config = {0};
          config.sampleFormat = PCM_FORMAT_CHANNELS_2|PCM_FORMAT_SIGNED;
          config.sampleRate = PCM_SAMPLE_RATE_32;
          config.sampleSize = PCM_SAMPLE_SIZE_24_32; */

        XAudioIODeviceConfig config = {
                xaudDeviceInfo->sampleFormats,
                xaudDeviceInfo->sampleRates,
                xaudDeviceInfo->sampleSizes
        };

        FFV_D_INFO(("idx %d device %s, len %d\n", idx, xaudDeviceInfo[idx].device.name, xaudDeviceInfo[idx].device.length));

        fd[idx] = Interface.openFunc(&(xaudDeviceInfo[idx].device));
        FFV_D_INFO(("by openFunc fd[%d] %d\n", idx, fd[idx]));

        if (fd < 0)
        {
            FFV_D_ERROR(("Not able to open xaudio io devices!!!fd {%d} \n",fd));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            return (status);
        }

        ret = Interface.configureFunc(fd[idx], &config);
        if (ret != 0)
        {
            FFV_D_ERROR(("Not able to get devices!!!ret {%d} \n",ret));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
            return (status);
        }
        FFV_D_INFO(("by configureFunc fd[%d] %d, sampleFormat %d, sampleRate %d, sampleSize %d\n",
                        idx, fd[idx],
                        config.sampleFormat, config.sampleRate, config.sampleSize));


        Interface.subscribeEventsFunc(fd[idx], XAUDIOIO_ERROR_EVENT_OVERFLOW);
        FFV_D_INFO(("by subscribeEventsFunc : XAUDIOIO_ERROR_EVENT_OVERFLOW \n"));

        /*TODO : This we need to remove once we get a fix from xadio lib.
        * Now this is a workaround to fix the bug of Xaudio lib, we had
        * to create a file and write the data using writeFunc().
        */
        ////////////////////////////////////////////////////////////////
        /*snprintf(filename, MAX_FILE_LENGTH, XAUDIO_OUTPUT_FILE_STR, 0);
        file_fd = open (filename, O_RDWR | O_TRUNC | O_CREAT, 0644);
        if (file_fd < 0)
        {
            FFV_D_ERROR(("can't open filename %s\n", filename));
        }
        xaudio_io_set_target(file_fd);*/
        ///////////////////////////////////////////////////////////////

        /*Create AudioHelper read data Task. Multiple tasks to be created if more than one device is there */
        if (OSTaskCreate(
                xaudio_read_data_task,
                &thread_id,
                XAUDIO_READ_TASK_PRIORITY,
                &idx,
                NULL,
                (ULONG)XAUDIO_READ_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            FFV_D_ERROR(("xaudio_read_data_task Creation Failed!!!"));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }

    return (status);
}

SYSTEM_STATUS xaudio_helper_warpper_terminate(void)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    xaudio_io_terminate();
    return (status);
}

SYSTEM_STATUS xaudio_helper_warpper_start_audio(void)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret=0;
    uint32_t idx = 0;

    for(idx = 0; idx < numDevices; idx++)
    {
        FFV_D_INFO(("by startFunc idx [%d]\n", idx));
        ret = (Interface.startFunc)(fd[idx]);
        if (ret != 0)
        {
            FFV_D_ERROR(("xaudio start Failed !!!ret {%d} \n",ret));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    if(write_fd < 0)
    {
        FFV_D_ERROR(("Write fifo not ready, pipe descriptor invalid !!!ret {%d} \n",write_fd));
        status = SYSTEMCONFIG_STATUS_NOT_OK;
    }
    /*unblock the read thread*/
    if(status == SYSTEMCONFIG_STATUS_OK)
    {
        OSSemPost(start_data);
    }
    return (status);
}

SYSTEM_STATUS xaudio_helper_warpper_stop_audio(void)
{

    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    int32_t ret=0;
    uint32_t idx = 0;

    for(idx = 0; idx < numDevices; idx++)
    {
        FFV_D_INFO(("by stopFunc idx [%d]\n", idx));
        ret = (Interface.stopFunc)(fd[idx] );
        if (ret != 0)
        {
            FFV_D_ERROR(("xaudio stop Failed !!!ret {%d} \n",ret));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }

    /* stop the thread*/
    stop_read = 1;
    return (status);
}




