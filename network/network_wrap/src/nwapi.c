/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Network Wrapper
*  File Name           :  nwapi.c
*  Author              :  Susant R
*
*  Description         :  Network info functions for getting netork info
*                      :    & setting network parameters
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* ULive01271204 */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e578 -e148 -e38*/

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h> /* For malloc and free */
#include <string.h> /* For string functions */
#include <sys/socket.h>
#ifndef STBS
#include <linux/sockios.h> /* For socket operations and socket IOCTL */
/* for packet socket*/
#ifdef __ANDROID__
#include <netinet/udp.h>
#else
#include <linux/udp.h>
#endif
#include <linux/if_ether.h> 
#include <linux/if_packet.h> 
#include <sys/ioctl.h> /* For ioctl() */
#include <netinet/ip.h>
#else
#include "ip_stbs_ext.h"
#endif

#include <arpa/inet.h>  /* For inet_ntoa() */
#include <unistd.h> /* For close() */
#include <netinet/in.h>


#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* network wrapper include */
#include "nwtype.h"
#include "nwapi.h"

#include "apitype.h"

 /* ULive01147538 Include path modified according to the FOS_INC spec */
/* xnet libray include */
#include "nds/xnet.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e578 +e148 +e38*/

/*
    Fix me:-
    1)
    I think NUMBER_OF_ROUTE_ENTRIES may depend on box. Right now ipHelper has
    implemented route -FC, which returns many entries on call to
    xnet_route_get_table_entries(). We need to iterate through all
    the returned enteries to find out default gateway.

    2) In function NWGetDefaultGW() we dont check for interface name.
       When box has multiple interfaces we may end up passing wrong gw
       to caller. This is a very rare scenario as of now.

    ToDO :-
    When number of OS port functions increases we need to move them to
    seperate header files.
*/

#define NUMBER_OF_ROUTE_ENTRIES (6)


/* Changes  for Packet socket implementation */

#ifndef NW_MAX_PACKSOCK_FRAME_SIZE
#define NW_MAX_PACKSOCK_FRAME_SIZE      (1500)  /* MTU of ethernet*/
#endif

#define NW_PACKSOCK_BROADCAST_DEST_IP   (0xFFFFFFFF)
#define NW_PACKSOCK_SRC_IP_ZERO     (0x00000000)        /* Source ip to be used in DHCP Discover */

#define NW_ETHDR_IPPROTO        (0x0800)
#define NW_IPHDR_LEN_4BYTES (5)         /* IP header length interms of 4 bytes */
#define NW_IPHDR_VERSION        (4)         /* IP header version    */
#define NW_IPHDR_ID         (0x02)
#define NW_IPHDR_PROTO_UDP  (0x11)
#define NW_DHCP_SOURCE_PORT (68)
#define NW_DHCP_DESTN_PORT  (67)
#define NW_IPHDR_DHCP_TTL       (64)

NW_CHAR_T f_dhcp_frame[NW_MAX_PACKSOCK_FRAME_SIZE] = {0};   /* frame that will be put on the wire by packet socket */

/* internal functions used for calculating various check sums   */
static NW_UINT16_T  ip_checksum_calc(NW_UINT16_T *iphdr,NW_INT32_T len);
static NW_UINT16_T  udp_checksum_calc(const void *buff, size_t len, NW_ULONG_T src_addr, NW_ULONG_T dest_addr);
NW_STATUS MWGetCMStatus(NW_UINT32_T * const carrier);

extern char * NW_GetVersion();
/* CQ899404, by default iface_index would be NW_IFACE_ETHERNET */
static NW_UINT8_T f_current_iface_index = NW_IFACE_ETHERNET;


/*******************************************************************************
 *
 *  Function Name   :   udp_checksum
 *  Description     :   Calculate the UDP Checksum. { ---- Please refer RFC 768 -----}
 *  Parameters      :   IN: buff
 *                  IN: len
 *                  ---- for pseudo header -----
 *                  IN: src_addr    (source ip address)
 *                  IN: dest_addr (destination ip address)
 *  Changes         :   NONE
 *  Returns         :   checksum
 *
******************************************************************************/
static NW_UINT16_T  udp_checksum_calc(  const void *buff, size_t len,
                                    NW_ULONG_T src_addr, NW_ULONG_T dest_addr)
{
        NW_UINT16_T *buf= (NW_UINT16_T *)buff;
        NW_UINT16_T *ip_src=(NW_UINT16_T *)&src_addr, *ip_dst=(NW_UINT16_T *)&dest_addr;
        NW_INT32_T sum;
        NW_INT32_T length=len;

        sum = 0;
        while (len > 1)
        {
                sum += *buf++;
                if (sum & 0x80000000)
                        sum = (sum & 0xFFFF) + (sum >> 16);
                len -= 2;
        }

        if ( len & 1 ){ /*  Add the padding if the packet lenght is odd     */
                sum += *((uint8_t *)buf);
        }

        /* Add the pseudo-header    */
        sum += *(ip_src++);
        sum += *ip_src;

        sum += *(ip_dst++);
        sum += *ip_dst;

        sum += htons(NW_IPHDR_PROTO_UDP);
        sum += htons(length);

        /* Add the carries      */
        while (sum >> 16){
                sum = (sum & 0xFFFF) + (sum >> 16);
        }

        /* Return the one's complement of sum       */
        return ( (NW_UINT16_T)(~sum)  );
}

/*******************************************************************************
 *
 *  Function Name   :   in_cksum
 *  Description     :   Calculate the IP Checksum. { ---- Please refer RFC 1071 -----}
 *  Parameters      :   IN: iphdr
 *                  IN: len
 *  Changes         :   NONE
 *  Returns         :   checksum
 *
******************************************************************************/
static NW_UINT16_T  ip_checksum_calc(NW_UINT16_T *iphdr, NW_INT32_T len)

{
  register NW_INT32_T sum = 0;
  register NW_UINT16_T *data_s = iphdr;
  register NW_INT32_T nleft = len;

    while ( nleft > 1 )
    {
        sum += *data_s++;
        nleft -= 2;
    }

    if ( nleft == 1 )
    {
        NW_UINT8_T temp = 0;

        memcpy(&temp, data_s, 1);

        sum += temp;
    }

    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);

    return ~sum;
}

/*******************************************************************************
 *
 *  Function Name   :   NWSendPacketSockBCast
 *
 *  Description     :   Open a packet socket, bind it to an interface and send a packet out thru it.
 *                      1) this will have the source ip as 0.0.0.0
 *                      2) this will be a broadcast packet, ip 255.255.255.255
 *                      3) dest and src port are hardcoded for DHCP
 *                      4) dest MAC will be FF:FF:FF:FF:FF:FF
 *                      5) src MAC will be as per the interface name
 *                  Unlinke normal TCP/IP sockets or Raw sockets, packet sockets are bind()'ed
 *                  using the interface name. There are again two variants to bind a socket of
 *                  this type. One which uses sockaddr_pkt does so based on the interface name,
 *                  the other which uses sockaddr_ll does so based on the interface number.
 *                  Older linux kernels support sockaddr_pkt and hence this is used here.
 *
 *                  For more info refer
 *                  1)  "../net/af_packet.c" of the kernel source
 *                  2)  "man 7 packet"
 *
 *  Parameters      :   IN: data    (This is the payload(DHCP Request) to be sent)
 *                  IN: data_len    (Payload length)
 *                  IN: iface_name  (name of the interface)
 *  Changes         :   NONE
 *  Returns         :   ret_status
 *
******************************************************************************/
NW_STATUS NWSendPacketSockDHCPBCast(    NW_CHAR_T *data,
                                                NW_UINT16_T data_len,
                                                NW_CHAR_T *iface_name)
{
    NW_INT32_T  on  = 1;
    NW_INT32_T  len_sent    = -1;
    NW_INT32_T packetsock_desc      = -1;
    NW_STATUS ret_status    = NWS_NOT_OK;

    struct ethhdr *ethernet_hdr         = (struct ethhdr *)f_dhcp_frame;
    struct iphdr *ip_hdr                = (struct iphdr *)( (char *)ethernet_hdr + sizeof(struct ethhdr));
    struct udphdr *udp_hdr          = (struct udphdr *)( (char *)ip_hdr + sizeof(struct iphdr));


    struct sockaddr iface_addr                  = {0};
    NW_HW_ADDR hw_address       = {0};
    struct sockaddr_pkt from_interface  = {0};  /* inteface address struct used to bind packet socket */
    NW_INT32_T  total_packet_size   = data_len+sizeof(struct ethhdr) + sizeof(struct iphdr)+sizeof(struct udphdr) ;




    NW_DEBUG(("nwapi.c, NWSendPacketSockDHCPBCast() called  total packet size = %d\n",total_packet_size));

    if( total_packet_size > NW_MAX_PACKSOCK_FRAME_SIZE ){

        NW_ERROR(("nwapi.c, NWSendPacketSockDHCPBCast() :: Total data size more than Frame size, NOT OK \n"));
            ret_status = NWS_NOT_OK;
    }
    else{

        if( strlen(iface_name) > MAX_IFACE_NAME_LENGTH ){

            NW_ERROR(("nwapi.c, NWSendPacketSockDHCPBCast() :: interface name is more than \
                MAX_IFACE_NAME_LENGTH = %d bytes\n",MAX_IFACE_NAME_LENGTH));
        }
        else {
            ret_status = NWS_OK;
        }
    }


/* Stage 1: Open a packet socket here   */

/* Socket family is AF_PACKET, the type is SOCK_PACKET, other types are SOCK_RAW and SOCK_DGRAM.    */
/* The last arg ETH_P_ALL indicates the type of interface to which this socket is going to be tried with, the       */
/* interface could be an ethernet interface, 802 and so on. Refer netdevices.h for more infor. ETH_P_ALL is a   */
/* special value which tells that this socket can be used with all supported interfaces.                        */

    if( NWS_OK == ret_status ){

        if( (packetsock_desc = socket(AF_PACKET, SOCK_PACKET, htons(ETH_P_ALL) )) < 0){

            NW_ERROR(("nwapi.c, NWOpenPacketSock() :: Error opening the packet socket\n"));

        }
        else {

            NW_DEBUG(("nwapi.c, packetsock_desc = %d\n",packetsock_desc ));

            memset(&from_interface, 0, sizeof(from_interface));
                    from_interface.spkt_family = AF_PACKET;
/* to fix the warning type [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                    strcpy((char*)from_interface.spkt_device,iface_name);
#else
                    strcpy(from_interface.spkt_device,iface_name);
#endif
                    from_interface.spkt_protocol = htons(ETH_P_ALL);

/* When binding, the data in from_interface is as per sockadd_pkt, but bind does a check for size against sockaddr   */
/* so declare the variable as sockaddr_pkt and fill the data, just type cast it to sockaddr. Its quite safe as sockaddr  */
/* is a superset of socket address types and meant for this kind of use.                                        */
            if (bind(packetsock_desc, (void *)(&from_interface), sizeof(struct sockaddr)) < 0 ) {

                    NW_ERROR(("nwapi.c, NWOpenPacketSock() :: bind() failed for [%s]\n",iface_name));

                ret_status = NWS_NOT_OK;

            }
            else{

                ret_status  = NWS_OK;
                NW_DEBUG((" nwapi.c, bind()  SUCCESS !!!\n"));
            }

        }
    }



/* Stage 2: if socket was opened correctly, lets try and do a send by forming all the required headers  */
    if( NWS_OK == ret_status){

        /* fist get he MAC addr of the interface based on the name */
        if( (ret_status = NWGetIfaceHWAddr(iface_name, &hw_address)) == NWS_OK){

            NW_DEBUG(("nwapi.c, NWGetIfaceHWAddr() returned OK. \n"));
                  NW_DEBUG((" Mac address of the interface %s \n",iface_name));
                  NW_DEBUG((" %2x:%2x:%2x:%2x:%2x:%2x  \n", hw_address.address.ethernet[0],
                                                                        hw_address.address.ethernet[1],
                                                                        hw_address.address.ethernet[2],
                                                                        hw_address.address.ethernet[3],
                                                                    hw_address.address.ethernet[4],
                                                                    hw_address.address.ethernet[5]));

        /* since this is a packet socket, the address here means the address of the interface.  */
        /* dest ip is not the address which we are refering here, its considered so in normal   */
        /* sockets that operate thru the ip stack For more info on this refer "af_packet.c" in  */
        /* kernel source.                                                           */

            memset(&iface_addr, 0, sizeof(struct sockaddr));
            strcpy(iface_addr.sa_data,iface_name);

            /* AF_INET was older, newer is AF_PACKET*/
            /*addr.sa_family = AF_PACKET;   */


            /* lets clear the frame */
            memset(f_dhcp_frame, 0, NW_MAX_PACKSOCK_FRAME_SIZE);

            /* Put the payload */
             memcpy(  (f_dhcp_frame+total_packet_size-data_len),  (data), (data_len) );

        /*----------- UDP HEADER ------------------*/
            udp_hdr->source         = htons(NW_DHCP_SOURCE_PORT);
            udp_hdr->dest       = htons(NW_DHCP_DESTN_PORT);
            udp_hdr->len        = htons(sizeof(struct udphdr) + data_len);
            udp_hdr->check  = udp_checksum_calc(udp_hdr,
                                                sizeof(struct udphdr) +data_len,
                                        NW_PACKSOCK_SRC_IP_ZERO,
                                        NW_PACKSOCK_BROADCAST_DEST_IP);

        /*----------- ETHERNET HEADER ------------------*/

            /* dest MAC address, since broad cast, ff:ff:ff:ff:ff:ff */
            ethernet_hdr->h_dest[0] =   0xFF;
            ethernet_hdr->h_dest[1] =   0xFF;
            ethernet_hdr->h_dest[2] =   0xFF;
            ethernet_hdr->h_dest[3] =   0xFF;
            ethernet_hdr->h_dest[4] =   0xFF;
            ethernet_hdr->h_dest[5] =   0xFF;

        /* source mac has to be got by querying for the interface info, but for short cut, im hard coding it here */
            ethernet_hdr->h_source[0]   =   hw_address.address.ethernet[0];
            ethernet_hdr->h_source[1]   =   hw_address.address.ethernet[1];
            ethernet_hdr->h_source[2]   =   hw_address.address.ethernet[2];
            ethernet_hdr->h_source[3]   =   hw_address.address.ethernet[3];
            ethernet_hdr->h_source[4]   =   hw_address.address.ethernet[4];
            ethernet_hdr->h_source[5]   =   hw_address.address.ethernet[5]; /* eth0 Mac ends with 58 */

        /* protocol type  to IP. */
            ethernet_hdr->h_proto   =   htons(NW_ETHDR_IPPROTO);


        /*----------- IP HEADER ------------------*/
            ip_hdr->ihl     =   NW_IPHDR_LEN_4BYTES;                                /* 5 x 4bytes = 20 bytes    */
            ip_hdr->version =   NW_IPHDR_VERSION;
            ip_hdr->tos     =   0x00;

            /* total len is (iphdr+udphdr+payload)  */
            ip_hdr->tot_len =   htons(total_packet_size - sizeof( struct ethhdr));
            ip_hdr->id      =   htons(NW_IPHDR_ID);

            /*fragment flags (3 bits) and fragment offset (15 bits) fields  */

            /*fragment flag bits  [0][1][0]......................................................    *//* this says dont fragment the packet */
            /*offset               ............[0][0][0][0][0][0][0][0][0][0][0][0][0] *//* offset is zero */
            ip_hdr->frag_off    =   htons(0x4000);

            ip_hdr->ttl     =   NW_IPHDR_DHCP_TTL;                  /* ttl value taken from Linux DHCP request  */
            ip_hdr->protocol    =   NW_IPHDR_PROTO_UDP;             /* it says UDP  */
#ifdef ENABLE_LP64_SUPPORT //Wrong pointer type passed
			 ip_hdr->check   =   ip_checksum_calc((NW_UINT16_T*)ip_hdr, sizeof(struct iphdr));
#else		
            ip_hdr->check   =   ip_checksum_calc(ip_hdr, sizeof(struct iphdr));
#endif
            ip_hdr->saddr       =   htonl(NW_PACKSOCK_SRC_IP_ZERO);
            ip_hdr->daddr       =   htonl(NW_PACKSOCK_BROADCAST_DEST_IP);


        /*-------- All Headers framed ----------------*/

        /* Lets set the sock to broadcast. Apart from this there are othre flags which may come in handy. */
        /* Check Man page for more. */

            if (setsockopt(packetsock_desc, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on)) < 0) {

                NW_ERROR(("nwapi.c, NWSendPacketSockDHCPBCast() :: setsockopt()  failed \n"));
                ret_status = NWS_NOT_OK;
            }
            else{
                NW_DEBUG(("nwapi.c, setsockopt() SO_BROADCAST successfull\n"));

            /* Can we send the packet after all this circus ??*/
                if ((len_sent = sendto(packetsock_desc,
                                    f_dhcp_frame,
                                    total_packet_size,
                                    0,
                                    &iface_addr,
                                    sizeof(struct sockaddr))) < 0 ){

                    NW_ERROR(("nwapi.c, NWSendPacketSockDHCPBCast() :: sendto() FAILED\n"));
                    ret_status = NWS_NOT_OK;
                }
                else{

                /* send to sent some data out, thats sufficient to say NWS_OK               */
                /* if it sent less than the intended amount of data, this call will be called again */

                    ret_status = NWS_OK;

                /* if sendto() sent less data than we intended */
                    if(len_sent < total_packet_size){

                        NW_DEBUG(("nwapi.c, sendto() sent less than intended length, sent only = %d !!!\n",
                                                                                            len_sent));

                    }
                    else {

                        NW_DEBUG(("nwapi.c, sendto() SUCCESS sent = %d !!!\n",len_sent));
                        NW_DEBUG(("nwapi.c, ethhdr = %d, ipheader = %d, udpheader = %d data_len = %d \n",
                            sizeof(struct ethhdr) , sizeof( struct iphdr),sizeof(struct udphdr), data_len));


                    }

                }
            }
        }
        else {
            NW_ERROR(("nwapi.c, NWSendPacketSockDHCPBCast() :: NWGetIfaceHWAddr()  FAILED\n"));
        }

    }


/* Stage 3:irrespective of what happened above, we try and close the socket here    */
    if( packetsock_desc != -1)
    {
        close(packetsock_desc);

        NW_DEBUG(("nwapi.c, NWClosePacketSock() DONE \n"));

    }

    NW_DEBUG(("nwapi.c, NWSendPacketSockDHCPBCast() returns %d\n",ret_status));

    return (ret_status);

}



NW_STATUS NWInitialise(void)
{
    /* This module is been used by multiple modules
     * Each one cannot assure that its already been intialized
     */
    static NW_BOOLEAN nw_initialised = NW_FALSE;

    if(NW_FALSE == nw_initialised)
    {
    	 NW_DEBUG(("nwapi.c, NWInitialise - Network Wrapper Version  %s",NW_GetVersion()));
        nw_initialised = NW_TRUE;
        return(xnet_initialise());
    }
    else
    {
        return NWS_OK;
    }
}

void NWTerminate(void)
{
    NW_DEBUG(("nwapi.c, NWTerminate - Network Wrapper Version  %s", NW_GetVersion()));
    xnet_terminate();
}

NW_STATUS NWGetIfaceHWAddr(const NW_IFACE_NAME iface_name,
                           NW_HW_ADDR * const hw_address)
{
    XNetIfName *xnet_ifName = (XNetIfName *)iface_name;
    XNetHWAddress xnet_ifHWAddress;
    NW_UINT16_T i;
    NW_STATUS ret_status = NWS_NOT_OK;

    if( xnet_if_get_hw_address(*xnet_ifName, &xnet_ifHWAddress) == 0 )
    {
        hw_address->addressType = xnet_ifHWAddress.addressType;
        for(i = 0; i < NW_IFACE_NAMESIZE; i++)
        {
            hw_address->address.ethernet[i] = xnet_ifHWAddress.address.ethernet[i];
        }
        NW_DEBUG(("nwapi.c, NWGetIfaceHWAddr - Get Hardware address success "));
        ret_status = NWS_OK;
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWGetIfaceHWAddr - Get Hardware address failure "));
    }

    return ret_status;
}

NW_STATUS NWGetIfaceIPAddrs(const NW_IFACE_NAME iface_name,
                            NW_IP_ADDR * const ip_addresses,
                            const NW_INT32_T num_addresses,
                            NW_UINT32_T * const num_addresses_returned,
                            const NW_UINT32_T if_filter)
{
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetIpAddress xnet_ifIpAddresses[NW_IFACE_MAX_ADDR]; /* Size is configurable  */
    NW_STATUS ret_status = NWS_NOT_OK;
    NW_UINT16_T i = 0;

    ret_status = xnet_if_get_addresses(*xnet_ifName,
                                      xnet_ifIpAddresses,
                                      num_addresses,
                                      num_addresses_returned,
                                      if_filter);

    if( (0 == ret_status) && (*num_addresses_returned != 0) )
    {
        for( i = 0; i < (*num_addresses_returned); i++ )
        {
            switch(xnet_ifIpAddresses[i].address.ss_family)
            {
                case AF_INET:
                    ip_addresses[i].address.ipv4_addr = ((struct sockaddr_in *)&(xnet_ifIpAddresses[i].address))->sin_addr.s_addr ;
                    ip_addresses[i].type = AF_INET;
                    break;
                case AF_INET6:
                    ip_addresses[i].type = AF_INET6;
                    memcpy(ip_addresses[i].address.ipv6_addr,&((struct sockaddr_in6 *)&(xnet_ifIpAddresses[i].address))->sin6_addr, sizeof(struct sockaddr_in6));
                    break;
                default:
                    NW_DEBUG(("nwapi.c, NWGetIfaceIPAddrs - Error Wrong family"));
            }
        }
        NW_DEBUG(("nwapi.c, NWGetIfaceIPAddrs - Get IP address success"));
        ret_status = NWS_OK;
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWGetIfaceIPAddrs - Get IP address failure"));
    }

    return ret_status;
}

NW_STATUS NWSetIfaceIPAddrs(const NW_IFACE_NAME iface_name,
                            NW_IP_ADDR * const ip_addresses,
                            NW_ULONG_T netmask)
{
    NW_INT32_T if_filter = NW_FILTER_IPV4, l_num_addresses = 2;
    NW_UINT32_T num_addresses_returned ;
    NW_UINT8_T sin_family = 0;
    NW_ULONG_T temp_netmask = 0;
    NW_UINT32_T iterator = 0;
    NW_UINT32_T prefixLength = 0;
    NW_STATUS ret_status = NWS_NOT_OK;
    struct sockaddr_in * sockaddr_in_address;
    struct sockaddr_in6 * sockaddr_in6_address;
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetIpAddress xnet_ifIpAddresses;
    XNetIpAddress xnet_ifIpAddresses_existing[2]; /* Size of 2 is used TEMPORARILY */

    if(!ip_addresses)
    {
        NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error parameter NULL"));
    }
    else
    {
        switch(ip_addresses[0].type)
        {
            case AF_INET:
            {
                sin_family = AF_INET;
                break;
            }
            case AF_INET6:
            {
                sin_family = AF_INET6;
                break;
            }
            default:
            {
                NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error Unknown Family"));
                break;
            }
        }

        /* First get and delete all the existing ip addresses */
        ret_status = xnet_if_get_addresses(*xnet_ifName,xnet_ifIpAddresses_existing,l_num_addresses
                            ,&num_addresses_returned,if_filter);

        if(ret_status < 0)
        {
            NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error in address retrieval"));
        }
        else
        {


            if(num_addresses_returned >0){
            ret_status = xnet_if_del_address(*xnet_ifName,(const XNetIpAddress * const)&xnet_ifIpAddresses_existing);
            }
            if(ret_status < 0)
            {
                NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error in deleting address"));
            }
            else
            {
                 /* Set the desired flags */
                xnet_ifIpAddresses.flags = XNET_IP_ADDRESS_FLAG_STATE|XNET_IP_ADDRESS_FLAG_BROADCAST|XNET_INTERFACE_FLAG_DEBUG;

                temp_netmask = netmask;
                while (temp_netmask > 0)
                {
                    if(temp_netmask & 0x1)
                    {
                        prefixLength++;
                    }
                    temp_netmask = temp_netmask >> 1;
                }

                xnet_ifIpAddresses.prefixLength = prefixLength;
                if(sin_family == AF_INET)
                {
                    sockaddr_in_address = (struct sockaddr_in *)&xnet_ifIpAddresses.address;
                    sockaddr_in_address->sin_family = sin_family;
                    sockaddr_in_address->sin_addr.s_addr = ip_addresses->address.ipv4_addr;
                    sockaddr_in_address = (struct sockaddr_in *)&xnet_ifIpAddresses.associatedAddress.broadcast ;
                    sockaddr_in_address->sin_family = sin_family;
                    /*BroadCast Address is ip address | (not of subnet mask)*/
                    temp_netmask= ~netmask;
                    sockaddr_in_address->sin_addr.s_addr = ip_addresses->address.ipv4_addr | temp_netmask;

                }

                else if(sin_family == AF_INET6)
                {
                    /*Todo Add broadcast address in ipv6*/
                    sockaddr_in6_address = (struct sockaddr_in6 *)&xnet_ifIpAddresses.address;
                    sockaddr_in6_address->sin6_family = sin_family;
                    memcpy(ip_addresses->address.ipv6_addr,&(sockaddr_in6_address->sin6_addr),sizeof(struct in6_addr));
                }

                ret_status = xnet_if_add_address(*xnet_ifName,&xnet_ifIpAddresses);
                if(ret_status < 0)
                {
                     NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error add address failure"));
                }
            }
        }
    }
    return ret_status;
}

NW_STATUS NWDelIfaceIPAddrs(const NW_IFACE_NAME iface_name)
{
     XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
     NW_STATUS ret_status = NWS_NOT_OK;      
     XNetIpAddress xnet_ifIpAddresses;
     XNetIpAddress xnet_ifIpAddresses_existing[2]; /* Size of 2 is used TEMPORARILY */
     NW_INT32_T if_filter = NW_FILTER_IPV4, l_num_addresses = 2;
     NW_UINT32_T num_addresses_returned ;

    /*  get and delete all the existing ip addresses */
    ret_status = xnet_if_get_addresses(*xnet_ifName,xnet_ifIpAddresses_existing,l_num_addresses
                        ,&num_addresses_returned,if_filter);        

    if(ret_status < 0)
    {
        NW_DEBUG(("nwapi.c, NWDelIfaceIPAddrs - Error in address retrieval"));
    }
    else
    {
        if(num_addresses_returned >0)
        {
            ret_status = xnet_if_del_address(*xnet_ifName,(const XNetIpAddress * const)&xnet_ifIpAddresses_existing);                    
            NW_DEBUG(("nwapi.c, NWDelIfaceIPAddrs - Deleted existing  address"));
        }
        if(ret_status < 0)
        {
            NW_DEBUG(("nwapi.c, NWDelIfaceIPAddrs - Error in deleting address"));
        }
    }
        
    return ret_status;
}


NW_STATUS NWGetIfaceNetmask(const NW_IFACE_NAME  iface_name,
                            NW_IP_ADDR * const ip_addresses,
                            const NW_UINT32_T num_addresses,
                            NW_UINT32_T * const num_addresses_returned,
                            const NW_UINT32_T if_filter)
{
    NW_UINT32_T i = 0;
    NW_UINT32_T j = 0;
    NW_ULONG_T netmask = 0;
    NW_STATUS ret_status = NWS_NOT_OK;
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetIpAddress xnet_ifIpAddresses[NW_NETMASK_MAX_SIZE]; /* Size of 2 is used TEMPORARILY */

    ret_status = xnet_if_get_addresses(*xnet_ifName,xnet_ifIpAddresses,num_addresses
                            ,num_addresses_returned,if_filter);

    if( (ret_status == 0) && (*num_addresses_returned != 0) )
    {

       for( i=0; i < (*num_addresses_returned) ; i++)
        {
            if( xnet_ifIpAddresses[i].prefixLength )
            {
                /* Check if IPv4 or IPv6 address */
                if( (xnet_ifIpAddresses[i].address.ss_family == AF_INET)
                    || (xnet_ifIpAddresses[i].address.ss_family == AF_INET6) )
                {

                    switch(xnet_ifIpAddresses[i].address.ss_family)
                    {

                        case AF_INET:
                        {
                            ip_addresses[i].type = AF_INET;

                            /* Apply the mask for IPv4 address */
                            for(j = 1, netmask = 0x80000000; j < xnet_ifIpAddresses[i].prefixLength; j++)
                            {
                                netmask = ( netmask|netmask>>1 );
                            }
                            ip_addresses[i].address.ipv4_addr = htonl(netmask);
                        }
                        break;

                        /* Apply the mask for IPv4 address */
                        case AF_INET6:
                        {
                            ip_addresses[i].type = AF_INET6;

                            /* Need to implement it yet */
                        }
                        break;
                    }
                }
            }
        }
        ret_status = NWS_OK;
        NW_DEBUG(("nwapi.c, NWGetIfaceNetmask - Get NetMask Success"));
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWGetIfaceNetmask - Get NetMask failure"));
    }

    return ret_status;
}

NW_STATUS NWGetDefaultGW(const NW_IFACE_NAME iface_name,
                         NW_IP_ADDR * const iface_defaultGw)
{
    NW_UINT32_T xnet_numEntries = NUMBER_OF_ROUTE_ENTRIES;
    NW_UINT32_T xnet_numEntriesReturned = 0;
    NW_UINT32_T xnet_ifFilter = XNET_FILTER_IPV4|XNET_FILTER_REACHABLE_ENTRIES;
    NW_UINT32_T i = 0;
    NW_STATUS ret_status = NWS_NOT_OK;
    struct sockaddr_in * ip_address;
                            /* As of now we support only ipv4, we can get only
                                corresponding enteries from iphelper*/
    XNetRouteEntry  xnet_routeEntries[NUMBER_OF_ROUTE_ENTRIES];

    /* function return status is not checked, even in case it returns error(EOVERFLOW)
     * the return structure has valid values
     */
    xnet_route_get_table_entries(xnet_routeEntries, xnet_numEntries,&xnet_numEntriesReturned,xnet_ifFilter);
    if( xnet_numEntriesReturned != 0 )
    {
        if(xnet_numEntries < xnet_numEntriesReturned)
        {
            /*Ip helper returns number of route enteries present in kernel
                We need to limit xnet_numEntriesReturned to local array size*/

            xnet_numEntriesReturned = xnet_numEntries;
        }

        for(i = 0; i < xnet_numEntriesReturned; i++)
        {
            ip_address = (struct sockaddr_in *)(&(xnet_routeEntries[i].destination));
            if(ip_address->sin_addr.s_addr == 0)
            {
                ip_address = (struct sockaddr_in *)(&(xnet_routeEntries[i].netmask));
                if(ip_address->sin_addr.s_addr == 0)
                {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
            /* For multi-interface support, we need to check for interface and get the Default gateway */
                    if( strcmp(iface_name, xnet_routeEntries[i].interface) == 0 ) 
#endif
                    {
                        switch(xnet_routeEntries[i].gateway.ss_family)
                        {
                            case AF_INET:
                            {
                                iface_defaultGw->type = AF_INET;
                                iface_defaultGw->address.ipv4_addr = ((struct sockaddr_in *)&(xnet_routeEntries[i].gateway))->sin_addr.s_addr;
                            }
                            break;

                            case AF_INET6:
                            {
                                iface_defaultGw->type = AF_INET6;
                                memcpy(iface_defaultGw->address.ipv6_addr,&xnet_routeEntries[i].gateway,sizeof(struct sockaddr_in6));
                            }
                            break;

                        }
                    ret_status = NWS_OK;
                    NW_DEBUG(("nwapi.c, NWGetDefaultGW - Get default gateway Success"));
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT                                  
    /* break from for loop, as we got GW addr successfully */
                    break;
#endif
                    }
                }
            }
        }
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWGetDefaultGW - Get default gateway failure"));
    }

    return ret_status;
}

NW_STATUS NWAddRouteEntry(const NW_IFACE_NAME iface_name,
                          NW_IP_ADDR * const route_entry,
                          NW_ULONG_T netmask,
                          NW_IP_ADDR * const destination)
{
    XNetRouteEntry route_table_entry;
    NW_INT8_T type;
    NW_STATUS ret_status = NWS_NOT_OK;
    struct sockaddr_in * p_ipv4_addr;

#ifdef NW_DEBUG_ENABLE
    NW_UINT32_T xnet_ifFilter = 0xFF;
    NW_UINT32_T xnet_numEntries = NUMBER_OF_ROUTE_ENTRIES;
    NW_UINT32_T xnet_num_entries_returned = 0;
    NW_UINT32_T i;
    XNetRouteEntry  xnet_route_entries[NUMBER_OF_ROUTE_ENTRIES];
    xnet_route_get_table_entries(xnet_route_entries, xnet_numEntries,&xnet_num_entries_returned,xnet_ifFilter);
    NW_DEBUG(("nwapi.c, NWAddRouteEntry - Number of entries returned = %d\n",xnet_num_entries_returned));

        if( xnet_num_entries_returned != 0 )
        {
            for(i = 0; i < xnet_num_entries_returned; i++)
            {

                p_ipv4_addr = (struct sockaddr_in *)(&(xnet_route_entries[i].destination));
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - %d gateway flag = %x \n",i,xnet_route_entries[i].flags));
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - %d AF type = %d destination ip = %x\n",i,p_ipv4_addr->sin_family,p_ipv4_addr->sin_addr.s_addr));
                p_ipv4_addr = (struct sockaddr_in *)(&(xnet_route_entries[i].netmask));
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - %d gateway flag = %x \n",i,xnet_route_entries[i].flags));
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - %d AF type = %d netmask ip = %x\n",i,p_ipv4_addr->sin_family,p_ipv4_addr->sin_addr.s_addr));
                p_ipv4_addr = (struct sockaddr_in *)(&(xnet_route_entries[i].gateway));
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - %d AF type = %d gateway ip = %x\n",i,p_ipv4_addr->sin_family,p_ipv4_addr->sin_addr.s_addr));
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - %d type is %d\n",i,xnet_route_entries[i].type));
            }
        }
#endif
    if(!route_entry && !destination)
    {
        NW_DEBUG(("nwapi.c, NWAddRouteEntry - FatalError is having route_entry as NULL pointer!!!\n"));
    }
    else
    {
        if(destination)
        {
            type = destination->type;
        }
        if(route_entry)
        {
            type = route_entry->type;
        }
        memset((void *)&route_table_entry, 0, sizeof(route_table_entry));
        switch(type)
        {
            case AF_INET:
            {
                route_table_entry.type = AF_INET;
                route_table_entry.destination.ss_family = AF_INET;
                route_table_entry.gateway.ss_family = AF_INET;
                route_table_entry.netmask.ss_family = AF_INET;
                p_ipv4_addr = (struct sockaddr_in *)(&(route_table_entry.destination));
                if(destination)
                {
                    p_ipv4_addr->sin_addr.s_addr = destination->address.ipv4_addr;
                    route_table_entry.flags = XNET_ROUTE_FLAG_HOST ;
                }
                else
                {
                    p_ipv4_addr->sin_addr.s_addr = 0;
                    route_table_entry.flags = 0;
                    route_table_entry.flags = XNET_ROUTE_FLAG_NET;

                }
                p_ipv4_addr->sin_family = AF_INET;
                route_table_entry.flags |= XNET_ROUTE_FLAG_INTERFACE;

                /*Netmask*/
                p_ipv4_addr = (struct sockaddr_in *)(&(route_table_entry.netmask));
                p_ipv4_addr->sin_addr.s_addr = netmask;
                p_ipv4_addr->sin_family = AF_INET;

                /*Gateway entry*/
                p_ipv4_addr = (struct sockaddr_in *)(&(route_table_entry.gateway));
                p_ipv4_addr->sin_family = AF_INET;
                if(route_entry)
                {
                    p_ipv4_addr->sin_addr.s_addr = route_entry->address.ipv4_addr;
                }
                else
                {
                    p_ipv4_addr->sin_addr.s_addr = 0xffffffff;
                }

                strncpy(route_table_entry.interface, iface_name,16);
                ret_status = NWS_OK;
                route_table_entry.type = 0;
            }
            break;
            case AF_INET6:
            {
                /*
                    Todo IPv6 router settings
                */
            }
            break;
            default:
            {
                NW_DEBUG(("nwapi.c, NWAddRouteEntry - Error Wrong Type"));
            }
            break;
        }

        if(ret_status == NWS_OK)
        {

            ret_status= xnet_route_add_entry(&route_table_entry);
            if(ret_status != NWS_OK)
            {
                NW_ERROR(("nwapi.c, NWAddRouteEntry - RouteEntry :: "));
        }
    }
    }
    NW_DEBUG(("nwapi.c, NWAddRouteEntry - NWAddRouteEntry() exit status = %d\n",ret_status));

    return ret_status;
}

NW_STATUS NWDelRoutingEntry(const NW_IFACE_NAME iface_name)
{
    NW_UINT32_T xnet_numEntries = NUMBER_OF_ROUTE_ENTRIES;
    NW_UINT32_T xnet_num_entries_returned = 0;
    NW_UINT32_T xnet_if_filter = XNET_FILTER_IPV4|XNET_FILTER_REACHABLE_ENTRIES;
    NW_STATUS ret_status = NWS_NOT_OK;
    NW_UINT32_T i = 0, l_flags = 0;

    XNetRouteEntry  *xnet_route_entries = NULL;

    xnet_route_entries  = (XNetRouteEntry *)malloc(sizeof(XNetRouteEntry)*
                                                         NUMBER_OF_ROUTE_ENTRIES);

    if(NULL != xnet_route_entries)
    {
        xnet_route_get_table_entries(xnet_route_entries,
                                     xnet_numEntries,
                                     &xnet_num_entries_returned,
                                     xnet_if_filter);
    }

    NW_DEBUG(("nwapi.c, NWDelRoutingEntry - Number of entries returned = %d",xnet_num_entries_returned));

    if( xnet_num_entries_returned != 0 )
    {
        if(xnet_num_entries_returned > xnet_numEntries)
        {
            NW_DEBUG(("nwapi.c,Warning!! NWDelRoutingEntry - Number of entries returned > allocated array "));
            xnet_num_entries_returned = xnet_numEntries;
        }
        for(i = 0; i < xnet_num_entries_returned; i++)
        {
            NW_DEBUG(("nwapi.c, NWDelRoutingEntry - %d interface = %s gateway flag = %x\n",
                i,
                xnet_route_entries[i].interface,
                xnet_route_entries[i].flags));

            if( strcmp(xnet_route_entries[i].interface,iface_name) == 0 )
            {
                 NW_DEBUG(("nwapi.c, NWDelRoutingEntry - %s entry is getting removed \n", 
                    xnet_route_entries[i].interface));

                if(0 == xnet_route_del_entry(&xnet_route_entries[i]))
                {
                    ret_status = NWS_OK;
                    NW_DEBUG(("nwapi.c, NWDelRoutingEntry - Deleting existing default gateway Success"));
                }
                else
                {
                    ret_status = NWS_NOT_OK;
                    NW_DEBUG(("nwapi.c, NWDelRoutingEntry - Deleting existing default gateway Failure"));
                }
            }
        }
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWDelRoutingEntry - xnet_route_get_table_entries is failed"));
    }

    NW_DEBUG(("nwapi.c, NWDelRoutingEntry - Exiting.....  ret_status = %d",ret_status));

    if(xnet_route_entries != NULL)
    {
        free(xnet_route_entries);
        xnet_route_entries = NULL;
    }
    return ret_status;
}

NW_STATUS NWSetBroadcastRoute(const NW_IFACE_NAME iface_name)
{

    NW_INT32_T l_flags = 0;
    NW_STATUS ret_status = NWS_NOT_OK;
    XNetRouteEntry rt;

    NW_DEBUG(("nwapi.c, NWSetBroadcastRoute - Entering....."));

    memset((void *)&rt,0,sizeof(XNetRouteEntry));
/* to fix the warning type [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
        xnet_if_get_flags(iface_name, (uint32_t *)&l_flags);
#else
        xnet_if_get_flags(iface_name, &l_flags);
#endif
        l_flags |= XNET_INTERFACE_FLAG_UP;

    if((ret_status = xnet_if_set_flags(iface_name, l_flags))==-1)
    {
        NW_ERROR(("nwapi.c, NWSetBroadcastRoute - setFlags::"));
    }
    else
    {
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    /*If co-existence of interfaces is enabled, then do not delete existing route entry, otherwise when 
                                                                                                    the 2nd interface  comes up, it will delete the existing route entry of the 1st interface */
        rt.destination.ss_family=AF_INET;
        rt.netmask.ss_family = AF_INET;
        rt.gateway.ss_family = AF_INET;

        rt.flags = XNET_ROUTE_FLAG_NET;
        /*Delete the previously set broadcast entry.
        We really dont have to worry about the interface flag here. Just ignore the same.*/
        xnet_route_del_entry(&rt);
#endif        

        rt.destination.ss_family=AF_INET;
        rt.netmask.ss_family = AF_INET;
        rt.gateway.ss_family = AF_INET;

        rt.flags = XNET_ROUTE_FLAG_NET|XNET_ROUTE_FLAG_INTERFACE ; /*Now bind the flag to this
                                                                    Interface.*/

        strncpy(rt.interface,iface_name,NW_MAX_SIZEOF_INTERFACE_NAME);/*Not using strcpy since strncpy is more safe then strcpy*/

        ret_status = xnet_route_add_entry(&rt);
    }

#ifdef NW_DEBUG_ENABLE
    if(ret_status == -1)
    {
        NW_ERROR(("nwapi.c, NWSetBroadcastRoute - routeEntry::"));
    }
#endif

    NW_DEBUG(("nwapi.c, NWSetBroadcastRoute - Exiting.....  ret_status = %d",ret_status));
    return ret_status;

}

NW_STATUS NWSetBroadcastRouteDown(const NW_IFACE_NAME iface_name)
{

    NW_INT32_T l_flags = 0 , l_flags_off =0 ;
    NW_STATUS ret_status = NWS_NOT_OK;

    NW_DEBUG(("nwapi.c, NWSetBroadcastRouteDown - Entering....."));

/* to fix the warning type [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
        xnet_if_get_flags(iface_name, (uint32_t *)&l_flags);
#else
        xnet_if_get_flags(iface_name, (uint32_t *)&l_flags);
#endif

        l_flags_off = XNET_INTERFACE_FLAG_UP;
        l_flags = l_flags & (~l_flags_off);

    if((ret_status = xnet_if_set_flags(iface_name, l_flags))==-1)
    {
        NW_ERROR(("nwapi.c, NWSetBroadcastRouteDown - setFlags::"));
    }

#ifdef NW_DEBUG_ENABLE
    if(ret_status == -1)
    {
        NW_ERROR(("nwapi.c, NWSetBroadcastRouteDown - routeEntry::"));
    }
#endif

    NW_DEBUG(("nwapi.c, NWSetBroadcastRouteDown - Exiting.....  ret_status = %d",ret_status));
    return ret_status;

}

NW_STATUS NWSetDefaultGW(const NW_IFACE_NAME iface_name,
                         NW_IP_ADDR * const iface_defaultGw)
{
    NW_UINT32_T xnet_numEntries = NUMBER_OF_ROUTE_ENTRIES;
    NW_UINT32_T xnet_num_entries_returned = 0;
    NW_UINT32_T xnet_if_filter = XNET_FILTER_IPV4|XNET_FILTER_REACHABLE_ENTRIES;
    NW_STATUS ret_status = NWS_NOT_OK;
    NW_UINT32_T i = 0, l_flags = 0;
    struct sockaddr_in * p_ipv4_addr;
     XNetRouteEntry  xnet_default_route_entry;
    XNetRouteEntry  *xnet_route_entries = NULL;

    xnet_route_entries  = (XNetRouteEntry *)malloc(sizeof(XNetRouteEntry)*
                                                         NUMBER_OF_ROUTE_ENTRIES);

    memset((void *)&xnet_default_route_entry ,0,sizeof(XNetRouteEntry));

    /* first delete existing default gateway */
    if(NULL != xnet_route_entries)
    {
        xnet_route_get_table_entries(xnet_route_entries,
                                     xnet_numEntries,
                                     &xnet_num_entries_returned,
                                     xnet_if_filter);
    }

    NW_DEBUG(("nwapi.c, NWSetDefaultGW - Number of entries returned = %d",xnet_num_entries_returned));
    if( xnet_num_entries_returned != 0 )
    {
        if(xnet_num_entries_returned > xnet_numEntries)
        {
            NW_DEBUG(("nwapi.c,Warning!! NWSetDefaultGW - Number of entries returned > allocated array "));
            xnet_num_entries_returned = xnet_numEntries;
        }
        for(i = 0; i < xnet_num_entries_returned; i++)
        {
            p_ipv4_addr = (struct sockaddr_in *)(&(xnet_route_entries[i].destination));
            NW_DEBUG(("nwapi.c, NWSetDefaultGW - %i gateway flag = %x\n",i,xnet_route_entries[i].flags));
            if(p_ipv4_addr->sin_addr.s_addr == 0)
            {
                p_ipv4_addr = (struct sockaddr_in *)(&(xnet_route_entries[i].netmask));
                if(p_ipv4_addr->sin_addr.s_addr == 0)
                {
                    NW_DEBUG(("nwapi.c, NWSetDefaultGW - default gateway flag = %x\n",xnet_route_entries[i].flags));
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT                                  
                    if( strcmp(iface_name, xnet_route_entries[i].interface) == 0 ) /* For multi-interface support, we need to delete any existing default entry 
                                                                                      Only for the same interface for which this delete request has come*/
#endif                                                                                                                            
                    {
                    if(0 == xnet_route_del_entry(&xnet_route_entries[i]))
                    {
                        ret_status = NWS_OK;
                        NW_DEBUG(("nwapi.c, NWSetDefaultGW - Deleting existing default gateway Success"));
                    }
                    else
                    {
                        ret_status = NWS_NOT_OK;
                        NW_DEBUG(("nwapi.c, NWSetDefaultGW - Deleting existing default gateway Failure"));

                    }
                    }
                }
            }
            if(NWS_OK == ret_status)
            {
                /* We have found and deleted the default gateway entry
                 * there is no use in still iterating through the loop
                 */
                break;
            }

        }
        if((NWS_OK == ret_status) || (i>=xnet_num_entries_returned))
        {
            switch(iface_defaultGw->type)
            {
            case AF_INET:
                {
                    xnet_if_get_flags(iface_name, &l_flags);
                    l_flags |= XNET_INTERFACE_FLAG_UP;
                    if(xnet_if_set_flags(iface_name, l_flags) == -1)
                    {
                        NW_ERROR(("nwapi.c, NWSetDefaultGW - setFlags::"));
                    }
                    p_ipv4_addr = (struct sockaddr_in *)(&(xnet_default_route_entry.destination));
                    p_ipv4_addr->sin_addr.s_addr = 0;
                    p_ipv4_addr->sin_family = AF_INET;
                    p_ipv4_addr = (struct sockaddr_in *)(&(xnet_default_route_entry.netmask));
                    p_ipv4_addr->sin_addr.s_addr = 0;
                    p_ipv4_addr->sin_family = AF_INET;
                    xnet_default_route_entry.flags = XNET_ROUTE_FLAG_GATEWAY|XNET_ROUTE_FLAG_INTERFACE|XNET_ROUTE_FLAG_NET;
                    p_ipv4_addr = (struct sockaddr_in *)(&(xnet_default_route_entry.gateway));
                    p_ipv4_addr->sin_family = AF_INET;
                    p_ipv4_addr->sin_addr.s_addr = iface_defaultGw->address.ipv4_addr;
                    NW_DEBUG(("nwapi.c, NWSetDefaultGW - iface_nameGateway ip is %s",inet_ntoa(p_ipv4_addr->sin_addr)));
                    strncpy(xnet_default_route_entry.interface, iface_name,NW_MAX_SIZEOF_INTERFACE_NAME);
                    xnet_default_route_entry.type = 0;
                    ret_status = NWS_OK;
                }
                    break;
            case AF_INET6:
                {
                /*
                To do :: Take care of ipv6 router settings.
                */
                    ret_status = NWS_NOT_OK;
                }
                break;
            default:
                {
                ret_status = NWS_NOT_OK;
                }
                break;
            }

            NW_DEBUG(("nwapi.c, NWSetDefaultGW - After Initializing entry ret_status NWSetDefaultGateway ret_status = %d",ret_status));
            if(NWS_OK == ret_status)
            {
                ret_status= xnet_route_add_entry(&xnet_default_route_entry);
                if(ret_status != NWS_OK)
                {
                    NW_ERROR(("nwapi.c, NWSetDefaultGW - GATEWAY:: "));
                }
            }
        }
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWSetDefaultGW - Set default gateway failure"));
    }

    NW_DEBUG(("nwapi.c, NWSetDefaultGW - Exiting.....  ret_status = %d",ret_status));

    if(xnet_route_entries != NULL)
    {
        free(xnet_route_entries);
        xnet_route_entries = NULL;
    }
    return ret_status;
}

NW_STATUS NWGetDNSServers(NW_IP_ADDR * const dns_server_list,
                          const NW_UINT8_T num_addresses,
                          NW_UINT8_T * const num_addresses_returned)
{
    NW_INT32_T i;
    struct sockaddr_storage xnet_addresses[NET_DNS_MAX_NAMESERVERS];
    NW_STATUS ret_status = NWS_NOT_OK;

    if(xnet_dns_get_servers((struct sockaddr_storage * const)&xnet_addresses,num_addresses,num_addresses_returned) == 0)
    {
        if(*num_addresses_returned != 0)
        {
            for(i = 0; i < *num_addresses_returned; i++)
            {
                dns_server_list[i].type = xnet_addresses[i].ss_family;
                switch(xnet_addresses[i].ss_family)
                {
                    case AF_INET:
                    {
                        dns_server_list[i].address.ipv4_addr = ((struct sockaddr_in *)&(xnet_addresses[i]))->sin_addr.s_addr;
                    }
                    break;

                    case AF_INET6:
                    {
                        memcpy(dns_server_list[i].address.ipv6_addr,&((struct sockaddr_in6 *)&(xnet_addresses[i]))->sin6_addr,sizeof(struct in6_addr));
                    }
                    break;

                    default:
                    {
                        NW_DEBUG(("nwapi.c, NWGetDNSServers - Error Unknown Family"));
                    }
                    break;
                }
            }
            ret_status = NWS_OK;
            NW_DEBUG(("nwapi.c, NWGetDNSServers - Get DNS SERVER LIST Success"));
        }
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWGetDNSServers - Get DNS SERVER LIST failure"));
    }

    return ret_status;
}

NW_STATUS NWSetDNSServers(NW_IP_ADDR * const dns_server_list,
                          const NW_UINT8_T num_addresses)
{
    NW_INT32_T iterator;
    NW_INT8_T addr_family;
    NW_STATUS ret_status = NWS_NOT_OK;
    struct sockaddr_in * p_ip_address;
    struct sockaddr_storage xnet_addresses[NET_DNS_MAX_NAMESERVERS];

    if(!num_addresses || !dns_server_list)
    {
        ret_status = NWS_NOT_OK;
    }
    else
    {
        for(iterator = 0; iterator < num_addresses && iterator < NET_DNS_MAX_NAMESERVERS; iterator++)
        {
            addr_family = dns_server_list[iterator].type;
            switch(addr_family)
            {
                case AF_INET:
                {
                    xnet_addresses[iterator].ss_family = AF_INET;
                }
                break;
                case AF_INET6:
                {
                    xnet_addresses[iterator].ss_family = AF_INET6;
                }
                break;
                default:
                {
                }
                break;
            }
        }

        if(AF_INET == addr_family)
        {
            for(iterator = 0; iterator < num_addresses && iterator < NET_DNS_MAX_NAMESERVERS; iterator++)
            {
                xnet_addresses[iterator].ss_family = AF_INET;
                p_ip_address = (struct sockaddr_in *)&xnet_addresses[iterator];
                p_ip_address->sin_addr.s_addr = dns_server_list[iterator].address.ipv4_addr ;
            }
        }

        iterator = num_addresses > NET_DNS_MAX_NAMESERVERS ? NET_DNS_MAX_NAMESERVERS : iterator;

        ret_status = xnet_dns_set_servers(xnet_addresses,iterator);
        if(0 != ret_status)
        {
            ret_status = NWS_NOT_OK;
            NW_DEBUG(("nwapi.c, NWSetDNSServers - Set DNS SERVER LIST failure"));
        }
    }

    if(num_addresses == 0)
    {
        ret_status = NWS_OK;
    }
    return ret_status;

}

/* CQ899404: sets the current Iface_index */
void NWSetCurrentIface(NW_UINT8_T Iface_index)
{
    f_current_iface_index = Iface_index;
}

NW_STATUS NWGetPhysicalMediaStatus(const NW_IFACE_NAME iface_name,
                                   NW_UINT32_T * const carrier)
{
    NW_STATUS ret_status = NWS_NOT_OK;
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetPhysicalMediaSettings settings;

    if( NW_IFACE_CM == f_current_iface_index )
    {
        /*We get the carrier state using SNMP*/
        ret_status = MWGetCMStatus(carrier);
    }
    else
    if( NW_IFACE_ETHERNET == f_current_iface_index )
    {
#ifdef FEATURE_GENIE_SUPPORT    
        /* ethernet removed simulation done here for genie testing */
		if(SimulateGetEthernetConnectionState() == FALSE)
		{
			* carrier = NW_MEDIA_CARRIER_OFF;
			ret_status = NWS_OK;			
		}
		else
#endif
		{
        /* if ethtool is available in driver then this function updates the carrier state */
        if(0 == xnet_media_get_physical_status(*xnet_ifName, &settings, carrier))
        {
            ret_status = NWS_OK;
        }
    }
    }
    return ret_status;
}

/*ULive01128936 */
NW_STATUS NWGetPhysicalMediaStatusEx(const NW_IFACE_NAME iface_name,
                                   NW_UINT32_T * const carrier,NW_MEDIA_SETTINGS *media_setting)
{
    NW_STATUS ret_status = NWS_NOT_OK;
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetPhysicalMediaSettings media_setting_local ;

    if (NULL == media_setting)
    {
        return ret_status;
    }
    media_setting->duplex = NW_MEDIA_DUPLEX_UNDEFINED ;
    media_setting->speed  = NW_MEDIA_SPEED_UNDEFINED ;

    if(( NW_IFACE_ETHERNET == f_current_iface_index )||( NW_IFACE_CM== f_current_iface_index ))
    {
        /* if ethtool is available in driver then this function updates the carrier state */
        if(0 == xnet_media_get_physical_status(*xnet_ifName, &media_setting_local, carrier))
        {
            media_setting->duplex = 0 ;
            media_setting->speed  = 0 ;

            if(media_setting_local.duplex & XNET_MEDIA_DUPLEX_UNDEFINED)
            {
                media_setting->duplex = media_setting->duplex | NW_MEDIA_DUPLEX_UNDEFINED ;
            }
            if(media_setting_local.duplex & XNET_MEDIA_DUPLEX_HALF)
            {
                media_setting->duplex = media_setting->duplex | NW_MEDIA_DUPLEX_HALF ;
            }
            if(media_setting_local.duplex & XNET_MEDIA_DUPLEX_FULL)
            {
                media_setting->duplex = media_setting->duplex | NW_MEDIA_DUPLEX_FULL ;
            }
            if(media_setting_local.duplex & XNET_MEDIA_DUPLEX_AUTO)
            {
                media_setting->duplex = media_setting->duplex | NW_MEDIA_DUPLEX_AUTO ;
            }

            if(media_setting_local.speed & XNET_MEDIA_SPEED_UNDEFINED)
            {
                media_setting->speed = media_setting->speed | NW_MEDIA_SPEED_UNDEFINED ;
            }
            if(media_setting_local.speed & XNET_MEDIA_SPEED_ETHERNET_10BASE_T)
            {
                media_setting->speed = media_setting->speed | NW_MEDIA_SPEED_ETHERNET_10BASE_T ;
            }
            if(media_setting_local.speed & XNET_MEDIA_SPEED_ETHERNET_100BASE_TX)
            {
                media_setting->speed = media_setting->speed | NW_MEDIA_SPEED_ETHERNET_100BASE_TX;
            }
            if(media_setting_local.speed & XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX)
            {
                media_setting->speed = media_setting->speed | NW_MEDIA_SPEED_ETHERNET_1000BASE_TX;
            }
            if(media_setting_local.speed & XNET_MEDIA_SPEED_ETHERNET_AUTO)
            {
                media_setting->speed = media_setting->speed | NW_MEDIA_SPEED_ETHERNET_AUTO;
            }
            ret_status = NWS_OK;
        }
     }
    return ret_status;
}

NW_STATUS NWGetIfaceStatistics(const NW_IFACE_NAME iface_name,
                          NW_UINT8_T *buffer, NW_UINT16_T buffer_size)
{
    NW_STATUS ret_status = NWS_NOT_OK;
#ifdef FEATURE_DEBUG_DIAGNOSTICS
    NW_UINT32_T length = 0;
    XNetIfName * ifName = (XNetIfName *)iface_name;
    XNetIfStatisticsEx net_statistics = {0,};
    XNetIfPacketStatistics *rxtx_stats = &net_statistics.statsData.ifStats;

    memset(buffer,0x0,buffer_size);

    if((xnet_if_get_statistics_ex(*ifName,XNET_IF_STATISTICS_TYPE_TX_RX_STATS, &net_statistics)) == 0)
    {
        snprintf(buffer+length,buffer_size-length," Transmitted Data:\n");
        length = strlen(buffer);
        
        snprintf(buffer+length,buffer_size-length," packets: %u errors: %u dropped: %u collisions: %u\n overruns: %u carrier: %u\n",
            rxtx_stats->tx.packetsSent, rxtx_stats->tx.packetErrors, rxtx_stats->tx.packetsDropped, 
            rxtx_stats->tx.collisions, rxtx_stats->tx.overruns, rxtx_stats->tx.carriers);
        length = strlen(buffer);
        
        snprintf(buffer+length,buffer_size-length," Received Data:\n");
        length = strlen(buffer);
        
        snprintf(buffer+length,buffer_size-length," packets: %u errors: %u dropped: %u\n multicast: %u overruns: %u frame: %u\n", 
            rxtx_stats->rx.packetsReceived, rxtx_stats->rx.packetErrors, rxtx_stats->rx.packetsDropped, 
            rxtx_stats->rx.multicast, rxtx_stats->rx.overruns, rxtx_stats->rx.frames);
        length = strlen(buffer);

        ret_status = NWS_OK;
    }
#endif

    return ret_status;
}

NW_STATUS NWGetStatistics(const NW_IFACE_NAME iface_name,
                          NW_ULONG_T *param_value,
                          NW_ULONG_T param_type)
{

    NW_STATUS ret_status = NWS_NOT_OK;
    XNetIfName * ifName = (XNetIfName *)iface_name;
    XNetIfStatistics net_statistics;

    if((ret_status = xnet_if_get_statistics(*ifName,&net_statistics))== 0)
    {
        switch(param_type)
        {
            case MULTICAST_TX_COUNT:
                /*
                    We dont have api to find number of multicast packets transmitted
                */
                /* *param = net_statistics.tx.packetsSent; */
                break;
            case MULTICAST_RX_COUNT:
            {
                *param_value = net_statistics.rx.multicast;
            }
            break;

            case UNICAST_TX_COUNT:
            {
                *param_value = net_statistics.tx.packetsSent;
            }
            break;

            case UNICAST_RX_COUNT:
            {
                *param_value = net_statistics.rx.packetsReceived;
            }
            break;
            /*ULive01128936 */
            case NW_TX_BYTES_COUNT:
            {
                *param_value = net_statistics.tx.bytes ;
            }
            break;

            case NW_RX_BYTES_COUNT:
            {
                *param_value = net_statistics.rx.bytes ;
            }
            break;

            default:
            {
                ret_status = NWS_NOT_OK;
            }
            break;
        }
    }
    else
    {
        NW_ERROR(("nwapi.c, NWGetStatistics - Getting packets statistics failure"));
    }

    return ret_status;
}

NW_STATUS NWGetIfaceDHCPAddr(const NW_IFACE_NAME iface_name,
                             NW_IP_ADDR * const ip_address)
{
    NW_CHAR_T buffer[BUFSIZ + 1];
    NW_CHAR_T *str = NULL;
    NW_STATUS ret_status = NWS_NOT_OK;
    FILE * read_fp = NULL;
    struct sockaddr_in sockaddr_in_address;

    memset(buffer, '\0', sizeof(buffer));

    /* Get the DHCP IP address */
    if( strcmp(iface_name,"eth0") == 0 )
    {
        read_fp = fopen(NW_ETH0_DHCP_CONF_FILE, "r");
    }
    else if( strcmp(iface_name,"eth1") == 0 )
    {
        read_fp = fopen(NW_ETH1_DHCP_CONF_FILE, "r");
    }
    while(read_fp != NULL)
    {
        if( NULL != fgets(buffer, BUFSIZ, read_fp))
        {
            /* Extract the IP ADDR and copy it */
            str = strstr(buffer,"DHCPSID");
            if(str)
            {
                inet_aton(str+8,&sockaddr_in_address.sin_addr);
                ip_address->address.ipv4_addr = sockaddr_in_address.sin_addr.s_addr;
                ip_address->type = AF_INET;
                ret_status = NWS_OK;
                NW_DEBUG((" NETWORK INFO : Get DHCP IP ADDR Success %s %s\n",str,str+8));
                break;
            }

        }
    }

    if(read_fp)
    {
        fclose(read_fp);
    }
    return ret_status;
}

/*********************************************************************************
 *
 *  Function Name : NWGetMcastGroupList
 *  Description   : Get the multicast IP addressese(layer 3 address) that an interface
 *                  has joined.
 *                  The implementation shall complete the ip_addresses array as
 *                  far as space allows, and set the num_addresses_returned
 *                  field to the number of entries completed.If the interface
 *                  addresses list is too large to fit the allocated array, the
 *                  function shall return -1 . In this case, the implementation
 *                  completes all the entries in the ip_addresses array and
 *                  shall set the num_addresses_returned to the number of entries
 *                  available from the implementation (this number being greater
 *                  than num_addresses). The client may call this function again
 *                  having allocated a larger array for ip_addresses.
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : num_addresses - NW_HW_ADDR * const, Maximum Array size
 *                  Output : ip_addresses - NW_IP_ADDR * const, IP addr array
 *                  Output : num_addresses_returned - NW_UINT32_T * const,
 *                                                      array populated
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *                  NWS_OVERFLOW - ERROR - more entries available than requested
 *
 *********************************************************************************/
NW_STATUS NWGetMcastGroupList(const NW_IFACE_NAME iface_name,
                              NW_IP_ADDR * const mcast_group_list,
                              const NW_UINT8_T num_addresses,
                              NW_UINT8_T * const num_addresses_returned)
{
    NW_INT32_T mcast_to_read = 0;
    NW_INT32_T mcast_read = 0;
    NW_CHAR_T buffer[NW_BUFSIZE];
    NW_CHAR_T *str = NULL;
    NW_STATUS ret_status = NWS_NOT_OK;
    FILE * read_fp = NULL;

    if( (NULL == num_addresses_returned)
      && (NULL == mcast_group_list) )
    {
        ret_status = NWS_PARAMETER_ERROR;
    }

    /* Open the file with multicast group information */
    read_fp = fopen(NW_MCAST_INFO_FILE, "r");
    if( (NULL != read_fp) && (NWS_PARAMETER_ERROR != ret_status)  )
    {

        memset(buffer, '\0', sizeof(buffer));

        /* The iface details are spread across multiple lines
         * Eg:
         ----------------------------------------------------------------------------
         * Idx     Device    : Count Querier       Group    Users Timer    Reporter
         * 1       eth0      :     2      V2
         *                                      010000E0     1 0:00000000         0
         *                                      010000E0     1 0:00000000         0
         ----------------------------------------------------------------------------
         */

        /* Read a line from the file */
        while( NULL != fgets(buffer, NW_BUFSIZE, read_fp) )
        {
            NW_DEBUG(("nwapi.c, NWGetMcastGroupList str read = %s",buffer));
            if( 0 == mcast_to_read )
            {
                /* Check if the interested iface details will follow
                 * Set the mcast_to_read variable depending on the value read from file
                 */
                str = strstr(buffer, iface_name);
                if(str)
                {
                    NW_DEBUG(("nwapi.c, NWGetMcastGroupList - Found the interface details"));
                    str = strstr(buffer, ":");

                    if(str)
                    {
                        /* Skip the colon */
                        str++;
#ifdef ENABLE_LP64_SUPPORT // Wrong format specifier which is for 64bit data
			sscanf(str,"%u",&mcast_to_read);
#else
                        sscanf(str,"%lu",&mcast_to_read);
#endif
                        NW_DEBUG(("nwapi.c, NWGetMcastGroupList - No of mcast addrs = %d",mcast_to_read));
                    }

                }
            }
            else /* Mcast address of interested iface */
            {
                /* Check if memory is provided by client to copy address */
                if( num_addresses > mcast_read )
                {
                    /* Skip all white spaces */
                    while(*str == ' ')
                    {
                        str++;
                    }

                    mcast_group_list[mcast_read].type = AF_INET;
#ifdef ENABLE_LP64_SUPPORT  //Wrong specifier which may create problem later
				 sscanf(buffer,"%lx",&mcast_group_list[mcast_read].address.ipv4_addr); 
#else
			     sscanf(buffer,"%x",&mcast_group_list[mcast_read].address.ipv4_addr);
#endif
                }

                mcast_read++;
                if( mcast_read == mcast_to_read )
                {
                    break;
               }

            }
            memset(buffer, '\0', sizeof(buffer));
        }

        if( mcast_to_read > num_addresses )
        {
           *num_addresses_returned = mcast_to_read;
           ret_status = NWS_OVERFLOW;
        }
        else
        {
           *num_addresses_returned = mcast_read;
           ret_status = NWS_OK;
        }


        if(read_fp)
        {
            fclose(read_fp);
        }
    }

    NW_DEBUG(("nwapi.c, NWGetMcastGroupList ret_status = %d",ret_status));
    return ret_status;
}


/***************************************************************************
*  FUNCTION    :   SetHostsEntry()
*  DESCRIPTION :   This function will update the HOSTS file with the
*  hosts_entries that has been sent. It is mandate that in the
*  HOSTS_FILE_ENTRIES it is required to fill address and domain name alias
*  is opitional.
*
*  Parameters  : *hosts_entries - INPUT -  a pointer to an array of
*              HOSTS_FILE_ENTRIES, which will be filled into hosts file.
*
*      hostsCount - INPUT - should be set to the total entries in array.
*
*  RETURNS     :   NW_STATUS
*                  NWS_OK - If HOSTS file is updated with hosts entries successfully.
*                  NWS_NOT_OK - If Not able to update the HOSTS file. because of error
*                  in opening file, or any other reason.
*  NOTES       :   None    .
****************************************************************************/
NW_STATUS NWSetHostsEntry(NW_HOSTS_FILE_ENTRIES *hosts_entries,
                          NW_INT32_T hostsCount)
{
    NW_UINT32_T count = 0;
    NW_STATUS status = NWS_OK;
    FILE *hosts_file = NULL;

    do {
        hosts_file = fopen(NW_HOST_CONFIG_FILE, "a+");

        if (!hosts_file)
        {
            status = NWS_NOT_OK;
            break;
        }

        for (count = 0; count < hostsCount; count++)
        {
            fprintf (hosts_file, "\n%s\t%s\t%s",
                     hosts_entries[count].ip_address,
                     hosts_entries[count].domain_name,
                     hosts_entries[count].alias_name);
        }

        fclose(hosts_file);

    }while(NW_FALSE);

    return status;
}
/****************************************************************************
*  FUNCTION    :   NWDelAllHostsEntry()
*  DESCRIPTION :   This function will delete and recreate hosts file
*
*  Parameters  : None
*
*  RETURNS     :   NW_STATUS
*                  NWS_OK - If HOSTS file is updated with hosts entries successfully.
*                  NWS_NOT_OK - If Not able to update the HOSTS file. because of error
*                               in opening file, or any other reason.
*  NOTES       :   None    .
****************************************************************************/

NW_STATUS NWDelAllHostsEntries(NW_VOID_T)
{
    NW_STATUS status = NWS_OK;
    FILE *hosts_file = NULL;

    do{
       hosts_file = fopen(NW_HOST_CONFIG_FILE, "w+");

       if (!hosts_file)
       {
           status = NWS_NOT_OK;
           break;
       }

       fclose(hosts_file);

    }while(NW_FALSE);

    return status;

}

/****************************************************************************
*  FUNCTION    :   GetHostsEntry()
*  DESCRIPTION :   This function will fill the hosts entries in
*      hosts_entries parameter, and hostsCount should be set with the total
*      size of the array. If the size is less than the total entries of
*      HOSTS file then the array will be filled with the total entries that
*      is provided.
*  Parameters  : *hosts_entries - OUTPUT -  a pointer to an array of
*                HOSTS_FILE_ENTRIES, which will be filled with hosts entries.
*               *hostsCount - INOUT - should be set to total size of array, and it
*                           will be set to the total entries made to the array.
*
*  RETURNS     :   NW_STATUS
*                  NWS_OK - If the array is filled with hosts entries  successfully.
*                  NWS_NOT_OK - If Not able to fill the HOSTS entries in the array.
*                               because of error in opening file, or any other reason.
*  NOTES       :   None    .
****************************************************************************/
NW_STATUS NWGetHostsEntry(NW_HOSTS_FILE_ENTRIES *hosts_entries,
                          NW_INT32_T *hostsCount)
{
    NW_STATUS status = NWS_NOT_OK;
    return status;
}

/***************************************************************************
*  FUNCTION    :   GetHostsEntriesCount()
*  DESCRIPTION :   This function will return the total number of hosts
*              entries present in hosts file. if the hosts file does not
*  exist or not able to read the hosts file then function will return -1.
*
*  Parameters  :
*              NONE
*
*  RETURNS     :   NW_INT32_T
*                 Grater than or equal to zero - if Hosts file read is success and
*                  the number of entries in HOSTS file.
*                 -1 - If Not able to open HOSTS file, or not able to read HOSTS
*                  file.
*  NOTES       :   None    .
****************************************************************************/
NW_INT32_T NWGetHostsEntriesCount(NW_VOID_T)
{
    NW_INT32_T count = 0;
    return count;
}


#ifndef STBS
/****************************************************************************
 *  FUNCTION    :   NWGetInterfaceInfo()
 *  DESCRIPTION :   This function gets the ipaddress, netmask and broadcast route for
 *                          the interface name.
 *
 *  Parameters  :   iface_name: [i/p] Example eth1:0 for GETHDPVR with CR52
 *                       iface_info: [o/p] Output parameter to hold ip addr, netmask and broadcast addr.
 *
 *  RETURNS     :   NWS_OK on success.
 *                       else returns NWS_NOT_OK
 *
 ****************************************************************************/
NW_STATUS NWGetInterfaceInfo(const NW_IFACE_NAME iface_name, NW_IFACE_INFO *iface_info)
{
    NW_INT32_T skfd = -1;
    NW_STATUS status = NWS_NOT_OK;
    struct ifreq ifr_get;
    struct sockaddr_in *sin_get;

    do
    {
        skfd  = socket((sa_family_t)AF_INET, SOCK_DGRAM,0) ;

        if(skfd < 0)
        {
            NW_ERROR(("Socket"));
            break;
        }

        memset(&ifr_get, 0, sizeof(struct ifreq) );
        strcpy(ifr_get.ifr_name, iface_name);

        /*ip addr*/
        if ( ioctl(skfd, SIOCGIFADDR, &ifr_get ) < 0)
        {
            NW_ERROR(("SIOCGIFADDR"));
            break;
        }

        sin_get = (struct sockaddr_in *)&ifr_get.ifr_addr;

        NW_DEBUG(("nwapi.c, NWGetInterfaceInfo ip addr of %s is - %s",
                            iface_name, inet_ntoa(sin_get->sin_addr)));

        iface_info->ip_addr = sin_get->sin_addr.s_addr;

        /*Netmask*/
        if (ioctl(skfd, SIOCGIFNETMASK, &ifr_get) < 0)
        {
            NW_ERROR(("SIOCGIFNETMASK"));
            break;

        }

        sin_get = (struct sockaddr_in *)&ifr_get.ifr_netmask;

        NW_DEBUG(("nwapi.c, NWGetInterfaceInfo Netmask of %s is - %s",
                            iface_name, inet_ntoa(sin_get->sin_addr)));

        iface_info->netmask = sin_get->sin_addr.s_addr;

        /*Broadcast addr */
        if (ioctl(skfd, SIOCGIFBRDADDR, &ifr_get) < 0)
        {
            NW_ERROR(("SIOCGIFBRDADDR"));
            break;
        }

        sin_get = (struct sockaddr_in *)&ifr_get.ifr_broadaddr;

        NW_DEBUG(("nwapi.c, NWGetInterfaceInfo Broadcast addr of %s is - %s",
                            iface_name, inet_ntoa(sin_get->sin_addr)));

        iface_info->broadcast_addr = sin_get->sin_addr.s_addr;
        status = NWS_OK;
    }while(NW_FALSE);

    if(skfd > 0)
    {
        close(skfd);
    }

    return status;

}

/****************************************************************************
 *  FUNCTION    :   NWSetInterfaceInfo()
 *  DESCRIPTION :   This function  sets the ipaddress, netmask and broadcast route for
 *                          the interface name.
 *
 *  Parameters  :   iface_name: [i/p] Example eth1:0 for GETHDPVR with CR52
 *                       iface_info: [i/p] Input parameter holding ip addr, netmask and broadcast addr.
 *
 *  RETURNS     :   NWS_OK on success.
 *                       else returns NWS_NOT_OK
 *
 ****************************************************************************/
NW_STATUS NWSetInterfaceInfo(const NW_IFACE_NAME iface_name, NW_IFACE_INFO *iface_info)
{
    NW_INT32_T skfd = -1;
    NW_STATUS status = NWS_NOT_OK;
    struct ifreq ifr;
    struct sockaddr_in sin;

    do
    {
        skfd  = socket((sa_family_t)AF_INET, SOCK_DGRAM,0) ;

        if(skfd < 0)
        {
            NW_ERROR(("Socket"));
            break;
        }

        memset(&ifr, 0, sizeof(struct ifreq));
        memset(&sin, 0, sizeof(struct sockaddr));

        strcpy(ifr.ifr_name, iface_name);
        sin.sin_family = AF_INET;

        /* Setting the ip address */
        sin.sin_addr.s_addr = iface_info->ip_addr;
        memcpy(&ifr.ifr_addr, &sin, sizeof(struct sockaddr));
        if (ioctl(skfd, SIOCSIFADDR, &ifr) < 0)
        {
            NW_ERROR(("SIOCSIFADDR"));
            break;
        }

        /* Setting the Netmask */
        sin.sin_addr.s_addr = iface_info->netmask;
        memcpy(&ifr.ifr_addr, &sin, sizeof(struct sockaddr));
        if (ioctl(skfd, SIOCSIFNETMASK, &ifr) < 0)
        {
            NW_ERROR(("SIOCSIFNETMASK"));
            break;
        }

        /* Setting the Broadcast address */
        sin.sin_addr.s_addr = iface_info->broadcast_addr;
        memcpy(&ifr.ifr_addr, &sin, sizeof(struct sockaddr));
        if (ioctl(skfd, SIOCSIFBRDADDR, &ifr) < 0)
        {
            NW_ERROR(("SIOCSIFBRDADDR"));
            break;
        }

        status = NWS_OK;
    }while(NW_FALSE);

    if(skfd > 0)
    {
        close(skfd);
    }

    return status;
}

#else

NW_STATUS NWGetInterfaceInfo(const NW_IFACE_NAME iface_name, NW_IFACE_INFO *iface_info)
{
    const NW_INT32_T num_addresses= 1;
    NW_UINT32_T num_addresses_returned;
	NW_ULONG_T netmask = 0;
    const NW_UINT32_T if_filter = NW_FILTER_IPV4;
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetIpAddress xnet_ifIpAddresses[2]; /* Size of 2 is used TEMPORARILY */
    NW_STATUS ret_status = NWS_NOT_OK;
    NW_UINT16_T i = 0, j = 0;

    ret_status = xnet_if_get_addresses(*xnet_ifName,
                                      xnet_ifIpAddresses,
                                      num_addresses,
                                      &num_addresses_returned,
                                      if_filter);

    if( (0 == ret_status) && (num_addresses_returned != 0) )
    {
        for( i = 0; i < (num_addresses_returned); i++ )
        {
            if(AF_INET == xnet_ifIpAddresses[i].address.ss_family)
            {

                iface_info->ip_addr = ((struct sockaddr_in *)&(xnet_ifIpAddresses[i].address))->sin_addr.s_addr;
                /* Apply the mask for IPv4 address */
                if( xnet_ifIpAddresses[i].prefixLength )
                {
                    for(j = 1, netmask = 0x80000000; j < xnet_ifIpAddresses[i].prefixLength; j++)
                    {
                        netmask = ( netmask|netmask>>1 );
                    }
                    iface_info->netmask = htonl(netmask);
                }
                if(XNET_IP_ADDRESS_FLAG_BROADCAST == xnet_ifIpAddresses[i].flags)
                {
                    iface_info->broadcast_addr = 
                        ((struct sockaddr_in *)&(xnet_ifIpAddresses[i].associatedAddress.broadcast))->sin_addr.s_addr;
                }
            }
        }
        NW_DEBUG(("nwapi.c, NWGetIfaceIPAddrs - Get IP address success"));
        ret_status = NWS_OK;
    }
    else
    {
        ret_status = NWS_NOT_OK;
        NW_DEBUG(("nwapi.c, NWGetIfaceIPAddrs - Get IP address failure"));
    }

    return ret_status;
}

NW_STATUS NWSetInterfaceInfo(const NW_IFACE_NAME iface_name, NW_IFACE_INFO *iface_info)
{
    NW_INT32_T if_filter = NW_FILTER_IPV4, l_num_addresses = 2;
    NW_UINT32_T num_addresses_returned ;
    NW_UINT8_T sin_family = AF_INET;
    NW_ULONG_T temp_netmask = 0;
    NW_UINT32_T iterator = 0;
    NW_STATUS ret_status = NWS_NOT_OK;
    struct sockaddr_in * sockaddr_in_address;
    XNetIfName  * xnet_ifName = (XNetIfName *)iface_name;
    XNetIpAddress xnet_ifIpAddresses;
    XNetIpAddress xnet_ifIpAddresses_existing[2]; /* Size of 2 is used TEMPORARILY */
    NW_ULONG_T netmask = iface_info->netmask;



    /* First get and delete all the existing ip addresses */
    ret_status = xnet_if_get_addresses(*xnet_ifName,xnet_ifIpAddresses_existing,l_num_addresses
    ,&num_addresses_returned,if_filter);

    if(ret_status < 0)
    {
        NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error in address retrieval"));
    }
    else
    {
        if(num_addresses_returned >0)
        {
            ret_status = xnet_if_del_address(*xnet_ifName,(const XNetIpAddress * const)&xnet_ifIpAddresses_existing);
        }
        if(ret_status < 0)
        {
            NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error in deleting address"));
        }
        else
        {
            /* Set the desired flags */
            xnet_ifIpAddresses.flags = XNET_IP_ADDRESS_FLAG_STATE|XNET_IP_ADDRESS_FLAG_BROADCAST|XNET_INTERFACE_FLAG_DEBUG;
            xnet_ifIpAddresses.prefixLength = netmask;
            sockaddr_in_address = (struct sockaddr_in *)&xnet_ifIpAddresses.address;
            sockaddr_in_address->sin_family = AF_INET;
            sockaddr_in_address->sin_addr.s_addr = iface_info->ip_addr;
            sockaddr_in_address = (struct sockaddr_in *)&xnet_ifIpAddresses.associatedAddress.broadcast ;
            /*BroadCast Address is ip address | (not of subnet mask)*/
            for(iterator = 1, temp_netmask = 0x80000000; iterator < netmask; iterator++)
            {
                temp_netmask = ( temp_netmask|temp_netmask>>1 );
            }
            temp_netmask= ~temp_netmask;
            sockaddr_in_address->sin_addr.s_addr =htonl(htonl(iface_info->ip_addr)|temp_netmask);

        }
        ret_status = xnet_if_add_address(*xnet_ifName,&xnet_ifIpAddresses);
        if(ret_status < 0)
        {
            NW_DEBUG(("nwapi.c, NWSetIfaceIPAddrs - Error add address failure"));
        }
    }

    return ret_status;
}

#endif

/****************************************************************************
*  FUNCTION    :   NWCreateSocket()
*  DESCRIPTION :   This function will create a socket of specified type
*                  and protocol.
*
*  Parameters  :   type - the type of protocol to be created.
*                    protocol - the protocol for which the socket belongs to
*
*  RETURNS     :   NW_LONG_T - the socket descriptor created
****************************************************************************/
NW_LONG_T NWCreateSocket(NW_INT32_T type,NW_INT32_T protocol)
{
    NW_LONG_T sockdesc = NW_INVALID_SOCKET;

    sockdesc = socket(AF_INET,type,protocol);

    if(NW_INVALID_SOCKET == sockdesc)
    {
        NW_ERROR(("error in socket creation"));
    }

    return sockdesc;
}

/****************************************************************************
*  FUNCTION    :   NWGetIPHeaderLen()
*  DESCRIPTION :   This function retreives the IP header length from the response
*                  received from the server.
*
*  Parameters  :   NW_INT8_T *buff - pointer to the buffer containing the response
*
*  RETURNS     : - NW_UINT16_T - the length of the Ip header in bytes
*
********************************************************************************/

NW_UINT16_T NWGetIPHeaderLen(NW_INT8_T* buff)
{
    struct iphdr *ip_hdr ;
    NW_UINT16_T iphdrlen = 0;

    if(NULL != buff)
    {
        /* Retreive just the ip header length field "ihl" from the ip header */
        ip_hdr = (struct iphdr*)buff;
        iphdrlen = (ip_hdr->ihl * NW_WORDS_TO_BYTES); // number of 32-bit words *4 = bytes*/
    }
    else
    {
        NW_DEBUG(("nwapi.c, NWGetIPHeaderLen - invalid parameter passed"));
    }
    return (iphdrlen);
}

