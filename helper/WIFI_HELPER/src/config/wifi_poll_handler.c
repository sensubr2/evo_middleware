/**
*   @file wifi_poll_handler.c
*
*   Copyright (c) NDS Limited 2011
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*
*   ------------------
*
*   Plesae see wifi_poll_handler.h for some description on this module
*/

#include "wifi_handler.h"
#include "wifi_poll_handler.h"
#include <stdio.h>
#include <string.h>
#include <poll.h>

int wifi_is_valid_poll_fd(int fd);

/**
*   @brief static variables which maintain the poll fd array
*/
static struct pollfd pollFdArray[XWIFI_MAX_POLL_FDS];

/**
*   @brief This array stores the registered poll data function pointers
*/
static poll_data_handler poll_data_fnptr[XWIFI_MAX_POLL_FDS];

/**
*   @brief static variable which stores the numnber of fds in the poll fd array
*/
static int noOfPollFds = 0;
static int i;

/**
*   default poll time. This will be overwritten with the polltime specified in the wifi_poll_init function
*/
static int pollTime = 200; /*200 milliseconds */


/**
*   @brief This function initializes the wifi pill module
*   @param[in] polltime - in milliseconds which will be used as poll timeout
*/
int wifi_poll_init(int polltime)
{
    memset(pollFdArray,0,sizeof(pollFdArray));
    memset(poll_data_fnptr,0,sizeof(poll_data_fnptr));
    noOfPollFds = 0;

    pollTime = polltime;        
    return 0;
}


/**
*   @brief This function adds a file descriptor to the poll fd array
*   @param[in] fd - file descriptor to be added to the poll array
*   @param[in] fnptr - poll data handler function, which will be called when data is available for this fd
*/
int wifi_add_fd_to_poll(int fd,poll_data_handler fnptr)
{
    WIFIH_ENTER();
        
    if(noOfPollFds < XWIFI_MAX_POLL_FDS)
    {
        WIFIH_INFO(("Adding fd [%d] to poll fd array : [%d]",fd,noOfPollFds));
        /* store the poll fd and the poll data handler in the respective arrays */
        pollFdArray[noOfPollFds].fd = fd;
        pollFdArray[noOfPollFds].events = POLLIN;
        pollFdArray[noOfPollFds].revents = 0;
        poll_data_fnptr[noOfPollFds] = fnptr;
        
        noOfPollFds++;

        WIFIH_EXIT_VOID();
        return 0;
    }
    
    WIFIH_EXIT_VOID();
    return -1;
}

/**
*   @brief This function removes the fd from the poll fd list
*   @param[in] fd - file descriptor to be removed from the poll fd list
*   
*           Presently this function is not yet implemented. Need to implement it
*/
int wifi_remove_fd_from_poll(int fd)
{
    int8_t i = 0;

    WIFIH_ENTER();
    WIFIH_INFO(("fd to be remove [%d]",fd));

    for(i = 0;i < noOfPollFds;i++)
    {
        if(pollFdArray[i].fd == fd)
        {
            memset(&pollFdArray[i], 0, sizeof(pollFdArray[i]));

            if(i < (noOfPollFds - 1))
            {
                memcpy(&pollFdArray[i],&pollFdArray[noOfPollFds-1],sizeof(pollFdArray[i]));
                memset(&pollFdArray[noOfPollFds], 0, sizeof(pollFdArray[i]));
            }
            noOfPollFds --;
            break;
        }
    }

    WIFIH_EXIT_VOID();
    return 0;
}

/**
*   @brief This function polls for the registered fds in the poll fd list
*          If data is available in any registered fd, the poll data handler function for that fd is called
*          This function has to be called by Wifi Manager thread periodically to check if the registered fds 
*          have any data
*/
int wifi_poll_for_data(void)
{   
    if(noOfPollFds < 1)
        return -1;

    
    if(poll(pollFdArray, noOfPollFds, pollTime) > 0)
    {
        for(i = 0; i < noOfPollFds; i++)
        {
            if(pollFdArray[i].revents & POLLIN)
            {
                WIFIH_INFO(("Data available in poll[%d]",i));
                /* data is available in this poll. Call the poll data function handler */
                poll_data_fnptr[i](pollFdArray[i].fd);
            }
        }
    }

    return 0;
}

int wifi_is_valid_poll_fd(int fd)
{
    int is_valid = 0;
    int i = 0;

    WIFIH_ENTER();

    for(i = 0;i < noOfPollFds;i ++)
    {
        if(fd == pollFdArray[i].fd)
        {
            WIFIH_INFO(("fd [%d] matched at [%d]",pollFdArray[i].fd,i));
            is_valid = 1;
            break;
        }
    }

    WIFIH_EXIT(is_valid);
    return is_valid;
}

