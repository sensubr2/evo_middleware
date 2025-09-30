/**
*   @file wifi_poll_handler.h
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
*----------------------------------------------------------------------
*   This file, along with wifi_poll_handler.c is part of Wifi Poll Handler module.
*
*   Wifi Poll Handler module is a very small module, which provides the functionality
*   to poll for data in the fds registered. If data is avaialable on a registered fd,
*   a call back is given to the poll data handler.
*
*   A fd has to be registered with this module by calling the wifi_add_fd_to_poll providing
*   the file descriptor (fd) and the call back function pointer to handle the poll data.
*   The registered fd can be de registered by calling wifi_remove_fd_from_poll.
*
*   Wifi manager thread has to call the function wifi_poll_for_data, to see if data is avaiable in
*   in the registered fds. If data is available, call back to the registered poll handler is done.
*
*   This module does not create any thread and hence the Wifi Manager thread has to call wifi_poll_for_data
*   periodically to check for the availability of data.
*
*   Presently this module is used by the Wifi Supplicant PAE state machine to check if data is avaialable in the 
*   PAE L2 RAW socket. 
*
*   This module can also be used by nl80211 configuration driver module to check if netlink socket response/event is received
*   in the netlink socket fd.
*
*   wext module does not use it, as there is no asynchronous notification from the wireless extensions kernel drivers.
*
*   Please also se wifi_poll_handler.c for the implementation of this module
*/

#ifndef _WIFI_POLL_HANDLER_H
#define _WIFI_POLL_HANDLER_H

/**
*   @brief Maximum poll fds that can be registered.
*          Presently this module supports 3. It can be increased if there is a need
*/
#define XWIFI_MAX_POLL_FDS  4

/**
*   @brief Call back function to handle the poll data 
*   @param[in] fd - fd on which data is available
*/
typedef int (*poll_data_handler)(int fd);

/**
*   @brief This function initializes the wifi pill module
*   @param[in] polltime - in milliseconds which will be used as poll timeout
*/
extern int wifi_poll_init(int polltime);

/**
*   @brief This function adds a file descriptor to the poll fd list
*   @param[in] fd - file descriptor to be added to the poll list
*   @param[in] fnptr - poll data handler function, which will be called when data is available for this fd
*/
extern int wifi_add_fd_to_poll(int fd,poll_data_handler fnptr);

/**
*   @brief This function removes the fd from the poll fd list
*   @param[in] fd - file descriptor to be removed from the poll fd list
*/
extern int wifi_remove_fd_from_poll(int fd);

/**
*   @brief This function polls for the registered fds in the poll fd list
*          If data is available in any registered fd, the poll data handler function for that fd is called
*/  
extern int wifi_poll_for_data(void);

#endif
/* end of file */
