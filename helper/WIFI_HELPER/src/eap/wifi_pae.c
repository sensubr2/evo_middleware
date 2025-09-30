/**
*   @file wifi_pae.c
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
*   ---------------------------------------------------------------------
*   This file is part of Wifi PAE L2 Socket module. Please see the wifi_pae.h for more 
*   comments on this.
*
*
*   This module uses the WifiEAPBuf to store the received data. Please see wifi_eap_buf.c and wifi_eap_buf.h for more
*   information on this
*/


#include "wifi_pae.h"
#include "wifi_eap_buf.h"
#include <net/if.h>
#include "nds/xwifi.h"
#include "wifi_handler.h"
#include <stdio.h>
#include <net/if.h>
#include <string.h>
#include <poll.h>
#include<netinet/in.h>

#include <sys/socket.h>
#include <errno.h>
#include <stdlib.h>

#include <errno.h>

#include <netpacket/packet.h>
#include <net/ethernet.h>       /* the L2 protocols */
#include "wifi_supp_pae_sm.h"
#include "wifi_manager.h"
/*
#include <asm/types.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h>     // The L2 protocols  
*/

static int sockFdPae = -1;

extern bool wifi_is_supplicant_required(const XWifiIfName ifName);
extern int wifi_is_valid_poll_fd(int fd);


/**
*   @brief This function opens a RAW socket and binds it with the wifi interface specified by the ifIndex
*          and the protocol. 
*
*   @param[in] ifIndex - Wifi interface index to which the opened RAW socket is bound to
*   @param[in] protocol - the protocol to which the socket is bounnd to
*   @return returns the opened socket descriptor
*/
#if 1
int wifi_pae_packet_init(int ifIndex, int protocol)
{
    int sockFd;
    struct sockaddr_ll llAddr;

    WIFIH_ENTER();
    
    /*create the socket */
    sockFd = socket(PF_PACKET,SOCK_RAW,htons(protocol));
   
    if(sockFd < 0)
    {
        WIFIH_INFO(("Error : RAW Socket creation failed : errno = [%d][%s] : returning -1",errno,strerror(errno)));
		WIFIH_EXIT_VOID();
        return -1;
    }

    memset(&llAddr,0,sizeof(struct sockaddr_ll));
    llAddr.sll_ifindex = ifIndex;
    llAddr.sll_family = PF_PACKET;
    llAddr.sll_protocol = htons(protocol);

    /*now bind the socket to the above sockaddr */
    if(bind(sockFd,(struct sockaddr *)&llAddr,sizeof(struct sockaddr_ll)) < 0)
    {
        /*bind error */
        WIFIH_INFO(("Error : RAW Socket bind failed : errno = [%d][%s] : returning -1",errno,strerror(errno)));
		WIFIH_EXIT_VOID();
        return -1;
    }

        
    /*return the socket descriptor */
    sockFdPae = sockFd;
    WIFIH_EXIT(sockFd);
    return sockFd;
}
#else
int wifi_pae_packet_init(int ifIndex, int protocol)
{
    int sockFd;
    struct sockaddr_ll llAddr;

    WIFIH_ENTER();
    
    /*create the socket */
    sockFd = socket(PF_PACKET,SOCK_DGRAM,htons(protocol));
   
    if(sockFd < 0)
    {
        WIFIH_INFO(("Error : RAW Socket creation failed : errno = [%d][%s] : returning -1",errno,strerror(errno)));
		WIFIH_EXIT_VOID();
        return -1;
    }

    memset(&llAddr,0,sizeof(struct sockaddr_ll));
    llAddr.sll_ifindex = ifIndex;
    llAddr.sll_family = PF_PACKET;
    llAddr.sll_protocol = htons(protocol);

    /*now bind the socket to the above sockaddr */
    if(bind(sockFd,(struct sockaddr *)&llAddr,sizeof(struct sockaddr_ll)) < 0)
    {
        /*bind error */
        WIFIH_INFO(("Error : RAW Socket bind failed : errno = [%d][%s] : returning -1",errno,strerror(errno)));
		WIFIH_EXIT_VOID();
        return -1;
    }

        
    /*return the socket descriptor */
    sockFdPae = sockFd;
    WIFIH_EXIT(sockFd);
    return sockFd;
}

#endif

/**
*   @brief This function closes the socket descriptor which was opened earlier
*/
void wifi_pae_packet_close(int fd)
{
    close(fd);
}



#if (defined WIFI_SUPP_SM_SUPPORT || defined WIFI_WPS_SUPPORT)

/**
*   @brief This function sends the data on to the raw socket
*   @param[in] data - This pointer is casted to WifiEAPBuf. The caller should store the fd and data to be sent in this structure.
*   @return returns the return value of send system call.
*
*   This function expects the caller to frame entire L2 header.
*/
#if 1
int wifi_pae_send(void *data)
{
    WifiEAPBuf *eapBuf = (WifiEAPBuf *)data;
    int ret;
   
    if(!eapBuf)
    {
        return -1;
    }

    #ifdef WIFI_HELPER_DEBUG_EXTRA
    WIFIH_INFO(("sockFd = [%d] : Data = \n",eapBuf->sockFd));
    for(ret = 0; ret < eapBuf->dataLength; ret++)
        printf("%x :",eapBuf->data[ret]);

    printf("\n");
    #endif
    
    ret = send(eapBuf->sockFd,eapBuf->data,eapBuf->dataLength,0);
    WIFIH_INFO(("send retval = [%d]",ret));
    return ret;    
}
#else
int wifi_pae_send(void *data)
{
    WifiEAPBuf *eapBuf = (WifiEAPBuf *)data;
    int ret;
    struct sockaddr_ll ll;
    
    if(!eapBuf)
    {
        return -1;
    }

    WIFIH_INFO(("sockFd = [%d] : Data = \n",eapBuf->sockFd));

    #ifdef WIFI_HELPER_DEBUG
    for(ret = 0; ret < eapBuf->dataLength; ret++)
        printf("%x :",eapBuf->data[ret]);

    printf("\n");
    #endif

    
	memset(&ll, 0, sizeof(ll));
	ll.sll_family = AF_PACKET;
	ll.sll_ifindex = eapBuf->ifIndex;
	ll.sll_protocol = htons(eapBuf->protocol);
	ll.sll_halen = ETH_ALEN;
	memcpy(ll.sll_addr, eapBuf->destAddr, ETH_ALEN);
		
    ret = sendto(eapBuf->sockFd,eapBuf->data,eapBuf->dataLength,0, (struct sockaddr *) &ll, sizeof(ll));
    WIFIH_INFO(("sendto retval = [%d]",ret));
    return ret;    
}

#endif


/**
*   @brief This function receives the data from the raw socket
*   @param[in] data - This pointer is casted to WifiEAPBuf, and the received data is stored in this structure.
*   @return Returns -1 on failure, else returns the number of bytes received
*/
int wifi_pae_receive(void *resp)
{
    WifiEAPBuf *eapBuf = (WifiEAPBuf *)resp;

    WIFIH_ENTER();

    
    if(!eapBuf)
    {
        WIFIH_INFO(("eapBuf is NULL, returning -1"));
        WIFIH_EXIT_VOID();
        return -1;
    }

    
    struct sockaddr_ll llAddr;
    socklen_t srcLength;
    unsigned char *recvBuf;
    int recvdLength = 0;
    unsigned char *data;
    srcLength = sizeof(struct sockaddr_ll);
    WifiPaePacketInfo *packetInfo;

    /* TODO : Need to see what is the optimal size to allocate. 1000 is just too huge */
    recvBuf = malloc(1000);
    memset(&llAddr,0,sizeof(struct sockaddr_ll));
    recvdLength = recvfrom(eapBuf->sockFd,recvBuf,1000,0,(struct sockaddr *)&llAddr,&srcLength);

    do
    {    	
        if(recvdLength <= WIFI_L2_MINIMUM_LENGTH)
        {
            WIFIH_INFO(("recvdLength is <= WIFI_L2_MINIMUM_LENGTH, returning -1"));
            WIFIH_EXIT_VOID();
            recvdLength = -1;
            break;
        }

        /*allocate memory for eapBuf data */
        
        if(!wifi_eapb_alloc_data(eapBuf,recvdLength))
        {
            WIFIH_INFO(("wifi_eapb_alloc_data failed, returning -1"));
            WIFIH_EXIT_VOID();
            recvdLength = -1;
            break;
        }

        /*copy the data */
        data = wifi_eapb_put(eapBuf,recvdLength);

        if(!data)
        {
            /*some problem */
            WIFIH_INFO(("wifi_eapb_put failed, returning -1"));
            WIFIH_EXIT_VOID();
            recvdLength = -1;
            break;
        }


        #ifdef WIFI_HELPER_DEBUG_EXTRA
        {
            WIFIH_INFO(("received length = [%d]",recvdLength));
            int i;
            printf("\n----------Received L2 packet -----------------\n");
            for(i = 0; i < recvdLength; i++)
                printf("%x : ",recvBuf[i]);

            printf("\n---------------------------\n");
        }
        #endif
        
        memcpy(data,recvBuf,recvdLength);

        /*copy the source address */
        memcpy(eapBuf->sourceAddr,llAddr.sll_addr,sizeof(XWifiMacAddress));
        eapBuf->ifIndex = llAddr.sll_ifindex;

        packetInfo = (WifiPaePacketInfo *)eapBuf->private;
        packetInfo->protocol = llAddr.sll_protocol;
        packetInfo->headerType = llAddr.sll_hatype;
        packetInfo->packetType = llAddr.sll_pkttype;
    }while(0);

    free(recvBuf);

   
    WIFIH_EXIT(recvdLength);
    return recvdLength; 
}


/**
*   @brief This function is called when the data is available in the RAW socket.
*          This function receives the data by calling the wifi_pae_receive. It then adds the 
*          received data into the EAP Buffer list and generates the Wifi supplicant event SUPP_PAE_EVENT_EAP_RECEIVED
*          to process the recieved data by the Wifi Supplicant state machine module
*/
int wifi_pae_l2_data_handler(int paeL2Fd)
{
    int retval;
    int is_valid_fd = 0;
    XWifiIfName ifName;
    WifiEAPBuf *eapBuf;
	

    WIFIH_ENTER();
    WIFIH_INFO(("socket fd = %d",paeL2Fd));

    is_valid_fd = wifi_is_valid_poll_fd(paeL2Fd);
    WIFIH_INFO(("is_valid_fd = %d",is_valid_fd));
    /* if valid fd then only read the data otherwise discard */
    if(0 == is_valid_fd)
    {
        WIFIH_EXIT_VOID();
        return -1;
    }

    /* allocate memory for the data to be received */
    eapBuf = wifi_eapb_alloc(0);
    eapBuf->sockFd = paeL2Fd;
    
    retval = wifi_pae_receive(eapBuf);

    if(retval == -1)
    {
        WIFIH_INFO(("wifi_pae_receive failed, returning -1"));
        WIFIH_EXIT_VOID();
        return -1;
    }

    memset(ifName,0,sizeof(ifName));
    if_indextoname(eapBuf->ifIndex,ifName);


	/*
	*	Get the Wifi interface state. If the state is CONNECTING or CONNECTED, then  the L2 message
	*	is  EAPOL Handshake message. If the state is WPS_ENROLLING, then the l2 message is WPS message.
	*   If in other state, (which should not happen), then igore the message
	*/
	retval = wifi_manager_get_iface_state(ifName);
    WIFIH_INFO(("[%s] is in state [%d]",ifName,retval));

	if(retval == WIFI_STATE_STA_CONNECTING || retval == WIFI_STATE_STA_CONNECTED)
	{

	    /* 
	        first check if the supplicant support is required by this wifi interface.
	        If the support is not required, then discard the received EAP packet 
	    */

	    if(!wifi_is_supplicant_required(ifName))
	    {
	        WIFIH_INFO(("Supplicant support is not required for this interface [%s]",ifName));
	        /* supplicant support is not required for this interface. Discard the packet */
	        wifi_eapb_free(eapBuf);
	        return -1;
	    }		

		
	    /* supplicant support is required for this interface */
	    /* add the received eapBuf to eaplist */
	    wifi_eapb_add_to_list(eapBuf);

	    /* 
	        set the event SUPP_PAE_EVENT_EAP_RECEIVED - SUPP_PAE_BE_EVENT_PROCESS_EAP 
	        and notify the supplicant pae state machine about it
	    */
		wifi_supp_handle_l2_packet(ifName);
        
        retval = 0;
	}
	else if(retval == WIFI_STATE_STA_WPS_ENROLLING)
	{
        /* add the received eapBuf to eaplist */
	    wifi_eapb_add_to_list(eapBuf);

        /* set the WPS event WPS_EVENT_PROCESS_EAP */
        wifi_wps_set_event(ifName,WPS_EVENT_PROCESS_EAP);
        retval = 0;
	}
    else
    {
        retval = -1;
    }
    WIFIH_EXIT(retval);
    return retval;
}

#else 
int wifi_pae_l2_data_handler(int paeL2Fd)
{
    return -1;
}
#endif/* WIFI_SUPP_SM_SUPPORT  || WIFI_WPS_SUPPORT */