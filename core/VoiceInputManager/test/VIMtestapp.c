/*
    Copyright (c) Synamedia Limited

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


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
#include "apitype.h"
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
#include "voiceinputmanager.h"
#include "ucos.h"
#include "ucos_ii.h"



#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_lib.h"
#endif

#define VIM_TEST_DBG(params)   printf("{%s}{%d}::",__FILE__,__LINE__); printf params; printf("\n");fflush(stdout);


#define MAX_DEV_LENGTH (64U) // NDS_MAX_DEV_LENGTH
#define MAX_STRING_LENGTH   128
#define MAX_READ_BUF_SIZE   (52*1024)
#define TASK_STACK_SIZE (16*1024)
#define THREAD_PRIORITY 19

#define OUTPUT_FILE_STR     "/tmp/VIM_capture%i.bin"

static int fifo_read_fd = -1;
struct pollfd pollfds[1];
static OS_EVENT *start_read;

int    file_fd = -1;
int    stop_read = 0;
USHORT client_id = 0xFFFF;/*Invalid handle*/
char   filename[MAX_STRING_LENGTH] = {0, };
uint8_t buf[MAX_READ_BUF_SIZE] = {0, };

STATUS event_handler(void* payload);

static void read_data_task(void* arg);
void receive_voice_command();

void resume_voice_command();

STATUS event_handler(void* payload)
{
    VIM_VoiceData_t *voice_event_pld = (VIM_VoiceData_t *)payload;
    char fifo_path[VIM_AUDIO_PIPE_NAME_LENGTH] = {0};
    STATUS retval = OK;

    switch(voice_event_pld->pipe_state)
    {
        case VIM_AUDIO_PIPE_STATE_AVAILABLE:
            VIM_TEST_DBG(("event_handler:: VIM_AUDIO_PIPE_STATE_AVAILABLE"));
            strcpy_s(fifo_path,VIM_AUDIO_PIPE_NAME_LENGTH,voice_event_pld->audio_pipe_name);
            fifo_read_fd = open(fifo_path, O_NONBLOCK|O_RDONLY);
            /*fifo_read_fd = open("/fifo/audiohelper", O_RDONLY);*/
            perror("open read_fd for /fifo/audiohelper::");
            VIM_TEST_DBG(("event_handler :: read_fd=%d",fifo_read_fd));

            retval = VIM_StartAudio(client_id, VIM_SRC_TYPE_MIC, VIM_AUDIO_FORMAT_TYPE_PCM_32KHz);
            if (retval != OK)
            {
                VIM_TEST_DBG(("event_handler:: VIM Start Audio Failed"));
            }
            break;
        case VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE:
            VIM_TEST_DBG(("event_handler:: VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE"));
            break;
        case VIM_AUDIO_PIPE_STATE_PUMPING:
            VIM_TEST_DBG(("event_handler:: VIM_AUDIO_PIPE_STATE_PUMPING"));
            OSSemPost(start_read);
            break;
        case VIM_AUDIO_PIPE_STATE_PAUSED:
            VIM_TEST_DBG(("event_handler:: VIM_AUDIO_PIPE_STATE_PAUSED"));
            break;
        default:
            VIM_TEST_DBG(("event_handler:: UNKNOWN Message"));
            break;
    }
    return OK;
}

void resume_voice_command()
{
    STATUS retval = OK;
    static int file_count=1;
    snprintf(filename, MAX_STRING_LENGTH, OUTPUT_FILE_STR, file_count);
    file_count++;

    if(client_id != 0xFFFF)
    {
        retval = VIM_StartAudio(client_id, VIM_SRC_TYPE_MIC, VIM_AUDIO_FORMAT_TYPE_PCM_32KHz);
        if (retval != OK)
        {
            VIM_TEST_DBG(("resume_voice_command:: VIM Start Audio Failed"));
        }
        sleep(10); //10Sec for capturing voice command
        stop_voice_command();
        stop_read =1;
    }
}
void receive_voice_command()
{

    STATUS retval = OK;
    int cont = 1;
    pthread_t thread_id;
    int file_count=0;
    int option;

    stop_read = 0;
    snprintf(filename, MAX_STRING_LENGTH, OUTPUT_FILE_STR, file_count);
    file_count++;

    start_read = OSSemCreate(0);
    if (OSTaskCreate(
    read_data_task,
    &thread_id,
    (UBYTE)THREAD_PRIORITY,
    NULL,
    NULL,
    (USHORT)TASK_STACK_SIZE) != OS_NO_ERR)
    {
        VIM_TEST_DBG(("read_data_task Creation Failed!!!"));
    }
    retval = VIM_RegisterClient(&client_id, event_handler);
    if (retval != OK)
    {
        VIM_TEST_DBG(("receive_voice_command:: VIM_RegisterClient Failed"));
        return;
    }
    sleep(10); //10Sec for capturing voice command
    stop_voice_command();
    stop_read =1;
    return;
}

void stop_voice_command()
{

    STATUS retval = OK;
    retval = VIM_StopAudio( client_id, VIM_SRC_TYPE_MIC );
    if (retval != OK)
    {
        VIM_TEST_DBG(("receive_voice_command:: VIM_RegisterClient Failed"));
        return;
    }
}

static void read_data_task(void* arg)
{

    int32_t bytes_written = 0;
    UBYTE os_err = 0;
    int iReturnedEvents;
    ssize_t bytes_read = 0;

    STOP:
    OSSemPend(start_read,OS_NO_TIMEOUT,&os_err);
    pollfds[0].fd = fifo_read_fd;
    pollfds[0].events = POLLIN;
    pollfds[0].revents = 0;

    VIM_TEST_DBG(("opening %s for writing\n", filename));
    file_fd = open (filename, O_RDWR | O_TRUNC | O_CREAT, 0644);
    if (file_fd < 0)
    {
        VIM_TEST_DBG(("can't open filename %s\n", filename));
    }

    while(1)
    {
        if (stop_read == 1)
        {
            stop_read = 0;
            close(file_fd);
            VIM_TEST_DBG(("Completed %s ...\n", filename));
            goto STOP;
        }
        VIM_TEST_DBG(("read_data_task::Waiting on poll for readfd...."));
        iReturnedEvents = poll(pollfds,1,-1);
        VIM_TEST_DBG(("read_data_task :: poll got hit and returned=%d ret_event=0x%x",iReturnedEvents,pollfds[0].revents));
        if (iReturnedEvents < 0)
        {
            VIM_TEST_DBG(("read_data_task:: poll failed "));
            break;
        }
        else if (iReturnedEvents == 0)
        {
            VIM_TEST_DBG(("read_data_task poll timout"));
            continue;
        }
        if((pollfds[0].revents & POLLIN) && (pollfds[0].fd == fifo_read_fd))
        {
            VIM_TEST_DBG(("read_data_task::POLLIN event occured."));
            bytes_read = read(fifo_read_fd, buf, sizeof(buf));
            perror("read from /fifo/audiohelper::");
            VIM_TEST_DBG(("read_data_task:: [%d] received from fifo",bytes_read));

            if(bytes_read > 0)
            {
                bytes_written = write(file_fd, buf, bytes_read );
                if (bytes_written == -1)
                {
                    VIM_TEST_DBG(("read_data_task:: pipe write error: [%d]", bytes_written));
                    perror("write into /fifo/audiohelper::");
                }
                else if (bytes_written < bytes_read)
                {
                    VIM_TEST_DBG(("read_data_task:: Less bytes written on file: Requested Bytes [%d] Bytes Written [%d]",bytes_read, bytes_written));
                }
                VIM_TEST_DBG(("xaudio_read_data_task::[%d] pushed into fifo", bytes_read));
                memset_s(buf, sizeof(buf), 0x00, sizeof(buf));
            }
        }
        if(((pollfds[0].revents & POLLERR) ||
        (pollfds[0].revents & POLLHUP) ||
        (pollfds[0].revents & POLLNVAL))&&
        (pollfds[0].fd == fifo_read_fd))
        {
            VIM_TEST_DBG(("read_data_task:: poll Error!!!"));
            break;
        }
    }
    return;
}

