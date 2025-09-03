
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_common.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : function definition for common usage of RFB Server
******************************************************************************/


#include <stdio.h>
#include <fcntl.h>

#include "ucos.h"


#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "rfb_if.h"
#include "rfb_common.h"
#include "rfb_debug.h"

static int32_t big_endian = -1;

/* Identify the endianess of the system */
bool rfb_identify_endian(void)
{
    uint16_t val_16 = 0xFF00;
    uint8_t  *val_8;
    int32_t big_endian_temp = -1;

    val_8 = (uint8_t  *)&val_16;
    
    if (*val_8 == 0xFF)
    {
        RFB_DBG_HIGH_MSG("System is BIG Endian\n");
        big_endian_temp = TRUE;
    }
    else
    {
        RFB_DBG_HIGH_MSG("System is Little Endian\n");
        big_endian_temp = FALSE;
    }
    big_endian = big_endian_temp;
    return big_endian_temp;
}

/* returns the endianess of the system */
bool rfb_is_big_endian(void)
{
    return big_endian;
}

/* Creates a fifo with the requested name and outputs the read and write pointers */
int32_t rfb_create_fifo(const char *fifo_name,int32_t *read_fd, int32_t *write_fd)
{
    int32_t rv = -1; /* Load it with invalid value */

    do
    {
        /* Create the fifo */
        rv = mkfifo(fifo_name, S_IRWXU);
        if (rv < 0)
        {
            RFB_FATAL_MSG("Fifo creation failed. Fifo name : %s, reason : %s\n",fifo_name,strerror(errno));
            break;
        }
        else
        {
            RFB_DBG_LOW_MSG("Fifo %s is created\n",fifo_name);
        }
        /* Open the read fd */
        *read_fd = open(fifo_name, O_NONBLOCK | O_RDONLY);
        if (*read_fd < 0)
        {
            RFB_FATAL_MSG("Cannot open fifo. Read fd : %d, Fifo name : %s\n",
                        *read_fd,fifo_name);
            rv = -1;
            break;
        }
        
        /* Open the write fd */
        *write_fd = open(fifo_name, O_WRONLY);
        
        if (*write_fd < 0)
        {

            close (*read_fd);
            
            RFB_FATAL_MSG("Cannot open fifo.  Write fd : %d Fifo name : %s\n",
                        *write_fd,fifo_name);
            rv = -1;            
            break;
        }
        else
        {
            RFB_DBG_LOW_MSG("Opened Read fd : %d, Write fd : %d Fifo name : %s\n",
                        *read_fd,*write_fd,fifo_name);
        }
        
    }while (0);


    /* unlink it - Delete the fifo once all its fd's are closed, so that the next mkfifo will be succesful */
    unlink(fifo_name);
    
    return (rv);
}

/* Convert the 16 bit integer from host byte order to network byte order and vice versa */
inline uint16_t rfb_host_nwbyteorder_conv16(unsigned short x) 
{
    if (rfb_is_big_endian())
    {
        return x;
    }
    else
    {
        return (uint16_t)((x>>8) | (x<<8));
    }
}

/* Convert the 32 bit integer from host byte order to network byte order and vice versa */
inline uint32_t rfb_host_nwbyteorder_conv32(unsigned int x) 
{
    if (rfb_is_big_endian())
    {
        return x;
    }
    else
    {
        /*Changing to big endian assuming nw byte order is 32bit*/
        return (uint32_t)((x>>24) | 
                        ((x&0x00FF0000) >> 8) |
                        ((x&0x0000FF00) << 8) |
                        (x<<24));
    }
}

/* get the current system time in ticks */
uint32_t rfb_get_time_in_ticks(void)
{
    struct  timespec ts;
    int     res;
    uint32_t   ticks = 0;


    res = clock_gettime(CLOCK_REALTIME, &ts);
    if (res != -1)
    {
        ticks  = (ts.tv_sec) * RFB_CLOCK_TICKS_PER_SEC;
        ticks += ts.tv_nsec / RFB_CLOCK_TICK_IN_NS;
    }

    return (ticks);
}

/* get the current system time in seconds */
uint32_t rfb_gettime_in_sec()
{
    uint32_t   seconds = 0;
    unsigned long ticks = 0;


    ticks = OSTimeGet ();
    seconds  = ticks/RFB_CLOCK_TICKS_PER_SEC;

    return (seconds);
}
