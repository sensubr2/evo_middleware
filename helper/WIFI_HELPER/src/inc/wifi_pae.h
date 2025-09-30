/**
*   @file wifi_pae.h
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
* ----------------------------------------------------------------------
*
*  This file along with wifi_pae.c is part of Wifi PAE L2 Socket module.
*  This is a small module which provides the functionality of opening a RAW L2 socket and sending and receiving
*  data from it.
* 
*  This module is used by Wifi Supplicant state machine module.
* 
*  Wifi Supplicant module calls wifi_pae_packet_init to open a RAW socket and registers the socket fd with Wifi Poll Module
*  with the wifi_pae_l2_data_handler function to handle the data received.
*
*  When any data is available in the RAW socket, wifi_pae_l2_data_handler function is called by the Wifi Poll Module.
*  wifi_pae_l2_data_handler function stores the received data in the EAP buffer list and generates a Wifi Supplicant state machine event 
*  SUPP_PAE_EVENT_EAP_RECEIVED by calling wifi_supp_pae_set_event.
* 
*/

#ifndef _XWIFI_PAE_H_
#define _XWIFI_PAE_H_


#define WIFI_L2_MINIMUM_LENGTH	14

/**
*   @brief This function opens a RAW socket and binds it with the wifi interface specified by the ifIndex
*          and the protocol. 
*
*   @param[in] ifIndex - Wifi interface index to which the opened RAW socket is bound to
*   @param[in] protocol - the protocol to which the socket is bounnd to
*   @return returns the opened socket descriptor
*/
extern int wifi_pae_packet_init(int ifIndex, int protocol);

/**
*   @brief This function closes the socket descriptor which was opened earlier
*/
extern void wifi_pae_packet_close(int fd);

#if (defined WIFI_SUPP_SM_SUPPORT || defined WIFI_WPS_SUPPORT)


/**
*   @brief This function sends the data on to the raw socket
*   @param[in] data - This pointer is casted to WifiEAPBuf. The caller should store the fd and data to be sent in this structure.
*   @return returns the return value of send system call
*/
extern int wifi_pae_send(void *data);

/**
*   @brief This function receives the data from the raw socket
*   @param[in] data - This pointer is casted to WifiEAPBuf, and the received data is stored in this structure.
*   @return Returns -1 on failure, else returns the number of bytes received
*/
extern int wifi_pae_receive(void *resp);


/**
*   @brief This function is called when the data is available in the RAW socket.
*          This function receives the data by calling the wifi_pae_receive. It then adds the 
*          received data into the EAP Buffer list and generates the Wifi supplicant event SUPP_PAE_EVENT_EAP_RECEIVED
*          to process the recieved data by the Wifi Supplicant state machine module
*/
extern int wifi_pae_l2_data_handler(int paeL2Fd);


/**
*   @brief Union to represent the PAE packet header
*/
typedef union pae_packet_info
{
    /* this is the pae raw packet header */
    unsigned char packetInfo[6];
    struct
    {
        unsigned short protocol; /**< first two bytes are protocol */
        unsigned short headerType; /**< next two are headerType */
        unsigned short packetType; /**< last two are packetType */
    };
    
}WifiPaePacketInfo;
#endif  /* WIFI_SUPP_SM_SUPPORT || WIFI_WPS_SUPPORT */


#endif
/* end of file */
