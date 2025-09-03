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
*  File Name           :  fddbg.c
*  Author              :  Babu Shanmugam
*  Originated          :  16/02/2009
*
*  Description         :  Debug module for open, close & ioctls
*
******************************************************************************/
/*CQ=>ULive00676471-Enabling JAVA profiling and FDDBG profiling independently v1.28 */
/*CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59 */
/*CQ=>ULive00687632 - Need independent enabling/disabling control for FDDBG and Java Profiler in SHIM2.0 - v1.66 */

#include <stdio.h>				/* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */

#ifndef STBS
#include <signal.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <asm/ioctl.h>
#include <sys/types.h> 
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/poll.h>
#include <stdbool.h>
#include <pthread.h>
#ifdef FDDBG_ENABLED
#ifndef PROFILER_ENABLED
#error "You have to define PROFILER_ENABLED also"
#endif

#include "shim_fddbg.h"
#include "shim_mor_taskprio.h"

static bool start_profiling = 0;
static int  socket_fd = 1;
static struct sockaddr_in  sa; 

int priv_open(__const char *path, int flags,...){
    int retval;

    if(flags && O_CREAT)
        retval =  __libc_open(path, flags, 0755);
    else
        retval =  __libc_open(path, flags);
    if(retval > 0){
        NEW_FD(retval, path);
    }
    
    return retval;
}

__typeof(priv_open) open __attribute__((alias("priv_open")));

int priv_close(int filed){
    int retval;

    retval =  __libc_close(filed);
    if(retval == 0)
        DEL_FD(filed);
    return retval;
}

__typeof(priv_close) close __attribute__((alias("priv_close")));


/* This remaining code is taken from uclibc/../ioctl.c which holds a GPL */
static long int getTimeStamp(void)
{
    struct timeval time;
    int rval = 0;
    unsigned long timeStamp = 0;

    rval = gettimeofday(&time, 0);
    if((!time.tv_sec) && (!time.tv_usec))
    {
        printf("SCHED: timeval is ZERO\n");
        return -1;
    }
    if(rval)
    {
        printf("SCHED: gettimeofday FAILED!!, errno = %d\n", errno);
        return -1;
    }
    timeStamp = (time.tv_sec * 1000 + time.tv_usec/1000);

    return timeStamp;
}

/* SYSCALLS.h*/

#define _GNU_SOURCE
#define _LARGEFILE64_SOURCE
#include <features.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <endian.h>

#undef __OPTIMIZE__
/* We absolutely do _NOT_ want interfaces silently
 * renamed under us or very bad things will happen... 
 */
#ifdef __USE_FILE_OFFSET64
# undef __USE_FILE_OFFSET64
#endif

/* SYSCALLS.h */
#include <asm/unistd.h>
#include <stdarg.h>
#include <sys/ioctl.h>

#define __NR___syscall_ioctl __NR_ioctl
_syscall3(int, __syscall_ioctl, int, fd, unsigned long int, request, void *, arg);

int priv_ioctl(int fd, unsigned long int request, ...)
{
    void *arg;
    va_list list;
    FD_INFO *fdinfo = NULL;
    int tsk_pri = OSGetTaskID();
    int retval = 0;

    FIND_FD_MEM(fd, fdinfo);
    va_start(list, request);
    arg = va_arg(list, void *);

    va_end(list);
    retval =  __syscall_ioctl(fd, request, arg);
    if(fdinfo && start_profiling && socket_fd != -1){
        if(!(strstr(fdinfo->path, "section"))){
            char buf[128];
            sprintf(buf, "ioctl : %s : %s : %s (%d/%d) : %ld : 0\n", 
                fdinfo->path, 
                destringify_ioctl(request),
                gtinfo[tsk_pri].name,
                getpid(), gtinfo[tsk_pri].rt_prio, getTimeStamp());
            sendto(socket_fd, buf, strlen(buf), 0, (struct sockaddr *)&sa, sizeof(sa));
        }
    }
	else if (fdinfo)
	{
        if(!(strstr(fdinfo->path, "section"))){
            printf("ioctl : %s : %s : %s (%d/%d) : %ld : 0\n", 
                fdinfo->path, 
                destringify_ioctl(request),
                gtinfo[tsk_pri].name,
                getpid(), gtinfo[tsk_pri].rt_prio, getTimeStamp());
        }	
	}
	else
	{
        printf("ioctl : fd not found in our list\n");
	}

    return retval;
}

__typeof(priv_ioctl) ioctl __attribute__((alias("priv_ioctl")));

#endif

#ifdef PROFILER_ENABLED
#define FDDBG_FIFO "/fifo/fddbg"
static bool fddbg_initialised = 0; 
#ifndef FDDBG_ENABLED
static bool start_profiling = 0;
#endif
static int  fddbg_read_fd, fddbg_write_fd;
static pthread_t fddbg_pthread_t;
static pthread_attr_t thr_attr;
extern int mchai_start_profiling(char *ip);
extern int mchai_stop_profiling(void);

static void *fddbg_listener_thread(void *data){
    struct pollfd fds[1];

    fds[0].fd = fddbg_read_fd;
    fds[0].events = POLLIN | POLLPRI;
    fds[0].revents = 0;
    printf("FDDBG LISTENER STARTED\n");
    while(1){
        if(poll(fds, 1, -1) == -1){
            printf("Error Polling, fddbg fifo fd, errno = %d\n", errno);
        }else if(fds[0].revents & POLLIN){
            int rc = 0;
            unsigned char buf[16];

            rc = read(fds[0].fd, buf, 16);
            if(rc < 0){
                printf("Error reading the fddbg fifo, errnp = %d\n", errno);
            }
            if(buf[0] == '1'){
                char *tmp = buf;
                printf(" STARTED FDDBG PROFILING\n");
                
                tmp += 2; /*1-*/
                {
                    char *t = tmp;
                    t = strstr(tmp, "-");
                    if(t)
                        *t = '\0';
                }
                printf("FDDBG LOGS WILL BE SENT TO %s\n", tmp);
#ifdef FDDBG_ENABLED
                memset(&sa, 0, sizeof(sa));

                sa.sin_family = AF_INET;
                sa.sin_port = htons(5070);
                inet_aton(tmp, &(sa.sin_addr));

                socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
                if (socket_fd == -1) 
                {
                  printf("socket: allocation failed, errno = %d, (%s)\n", errno, strerror(errno));
                }
                else 
                {
                  printf("Socked opened SUCCESSFULLY\n");
                }

                rc = connect(socket_fd, (struct sockaddr *)&sa, sizeof(sa));
                if (rc != 0) 
                {
                   printf("connect failed");
                   close(socket_fd);
                   socket_fd = -1;
                }
                else 
                {
                   printf("GOT Connected !!\n");
                }
#endif
                mchai_start_profiling(tmp);
                start_profiling = 1;
            }else if(buf[0] == '0'){
                printf(" STOPPED FDDBG PROFILING\n");
#ifdef FDDBG_ENABLED
                if(socket_fd != -1)
                    close(socket_fd);
#endif
                mchai_stop_profiling();
                start_profiling = 0;
            }
        }else
            printf("Unknown poll event\n");
    }
}

int fddbg_init(void){
    char event_queue_name[] = FDDBG_FIFO;
    int flags, temp = 0x0;
    struct sched_param s_param = {98};

    printf("fddb_init called\n");
    fddbg_initialised = 1;
    do{
        if(mkdir("/fifo", 0755) == -1){
            if(errno != EEXIST){
                printf("fddbg_init failed, failed to make dir /fifo, errno = %d\n", errno);
                fddbg_initialised = 0;
                break;
            }
        }
        if (mkfifo(event_queue_name, (mode_t)S_IRWXU) != -1 || errno == EEXIST)
        {
            fddbg_read_fd = open( event_queue_name, (int)((unsigned int)O_RDONLY | (unsigned int)O_NONBLOCK) );

            /* We need the read handle to be blocking to allow for multiple reads per message (one for id and
               one for payload.  We opened the file in non-blocking mode because otherwise that call to open the
               read handle would block until the write handle was opened.  Now we can safely
               clear the O_NONBLOCK flag. */
            flags = fcntl(fddbg_read_fd, F_GETFL);

            if (flags < 0)
            {
                printf("Unable to get file flags on qhandle->read_fd:%i\n", fddbg_read_fd);
            }
            else
            {

                /*Replaced flags &= ~O_NONBLOCK with following 2 lines to comply with MISRA. */
                temp = (((unsigned int)flags) & ~(unsigned int)O_NONBLOCK);
                flags = (int)temp;

                if (fcntl(fddbg_read_fd, F_SETFL, flags) == -1)
                {
                    printf("Unable to set file flags.\n");
                }
                else
                {

                    fddbg_write_fd = open( event_queue_name, (int)((unsigned int)O_WRONLY | (unsigned int)O_NONBLOCK) );

                    if((fddbg_read_fd != -1) && (fddbg_write_fd != -1))
                    {
                        
                    }
                    else
                    {
                        printf("failed to open %s\n", event_queue_name);
                    }
                }
            }
        }
        else
        {
            printf("failed to mkfifo %s, errno = %d\n", event_queue_name, errno);
            break;
        }
        pthread_attr_init(&thr_attr);
        pthread_attr_setschedpolicy( &thr_attr, SCHED_RR);
        pthread_attr_setschedparam(&thr_attr, &s_param);

        if(pthread_create(&fddbg_pthread_t, NULL, fddbg_listener_thread, NULL) == -1){
            printf("fddbg_init: failed to create a thread, errno = %d\n", errno);
            fddbg_initialised = 0;
            break;
        }
    }while(0);

}
#endif /*PROFILER_ENABLED*/
#endif /* STBS */
