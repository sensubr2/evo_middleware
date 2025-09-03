/*****************************************************************************
 *  Copyright (c) 2006  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  CDI
 *  Task/Module Name    :  HDI2CDI shim
 *  File Name           :  ip_fe.h
 *  Author               :  Arun Medapati
 *  Originated          :   
 *
 *  Description         : public API used to control the IPFrontEnd device
 *
 ******************************************************************************
 *
 *  Last Modification
 *  -----------------
 *  
 *
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00621490 -USB ethernet Network device support modifications
CQ=>ULive00621500 -IP FrontEnd modifications
CQ=>ULive00664091 - GET CR#52: Cable STBs working behind 3rd party IP Routers - Merge all ER40 changes into the ER41 code base - v1.26 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73
CQ=>ULive00859707- SHIM configuration for number of tuner and IP front ends v1.90
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
*/


#ifndef _IP_FE_H
#define _IP_FE_H

#if defined( IP_FRONTEND_SUPPORTED ) || defined(ETH_STATUS_NOTIFICATION)

typedef enum 
{
   INTERFACE_CARRIER_UNKNOWN=0,
   INTERFACE_CARRIER_OFF,
   INTERFACE_CARRIER_DETECTED
}INTERFACE_CARRIER_STATE;

#endif /*#if defined( IP_FRONTEND_SUPPORTED ) || defined(ETH_STATUS_NOTIFICATION) */

#define MAX_INTERFACE_NAME_LEN 6

/* here, SHIM_CONFIG_NUM_IPFRONTEND_DEVICES should be identified from the SHIM_config.mk file */
#ifdef SHIM_CONFIG_NUM_IPFRONTEND_DEVICES 
#define SHIM_MAX_IP_FRONT_ENDS (SHIM_CONFIG_NUM_IPFRONTEND_DEVICES)
#else
#define SHIM_MAX_IP_FRONT_ENDS (0)
#endif /* SHIM_CONFIG_NUM_IPFRONTEND_DEVICES */

#ifdef IP_FRONTEND_SUPPORTED
/*CDI Proxy*/
#define IP_FRONT_END_OPEN     iCDIP_open
#define IP_FRONT_END_CLOSE    iCDIP_close
#define IP_FRONT_END_IOCTL    iCDIP_ioctl_wait

/*should be moved to drivint.h*/
#define IPFE_DEVICE_NAME DRIVER_BASE"ipfrontend"

#define IPFE_INTERFACE_NAME "eth0"

/*IPFE states*/
#define IPFE_STATE_CLOSED         0x0001
#define IPFE_STATE_OPENED     0x0002
#define IPFE_STATE_CONFIGURED  0x0004
#define IPFE_STATE_CONFIGURED_TO_START 0x0008
#define IPFE_STATE_STARTED     0x0010
#define IPFE_STATE_CONFIGURED_CARRIER_OFF 	 0x0020
#define MAX_IP_TUNER_XCONNECTIONS       3

/* This structure is used for mantainig a link list */
typedef struct shim_ip_net_src_list
{
   SHIM_IP_NET_SRC *ipNetSrc; /*  Thsi will be updated with the IP_NET_SRC information. */
   unsigned char notifyLockStatus; /* Used for notifying the lock status to Core. */
   struct shim_ip_net_src_list *next; /* This will be used for maintaining the linked list */
} SHIM_IP_NET_SRC_LIST;

/* This is used for updating the IP_NET_SRC list. */
typedef struct ip_net_src_list
{
   SHIM_IP_NET_SRC ipNetSrc; /*  Thsi will be updated with the IP_NET_SRC information. */
   // SHIM_IP_NET_SRC_LIST *shimIPNetSrc; /*  Thsi will be updated with the IP_NET_SRC information. */
   // XCONNECTION xconnection; /* This will be updated with the xconnection which as requested for Activate */
   struct ip_net_src_list *next; /* This is used for having a linked list. */
}IP_NET_SRC_LIST;

typedef struct ipv4_net_src_list_ex
{
   IPV4_ADDRESS_FILTER  ipNetSrc; /*  Thsi will be updated with the IP_NET_SRC information. */
   struct ipv4_net_src_list_ex *next; /* This is used for having a linked list. */
}IPV4_NET_SRC_LIST_EX;


typedef struct ip_front_end_device 
{
   int    fd;
   IPFrontEndCapsEx caps;
   XCONNECTION             xconnection[MAX_IP_TUNER_XCONNECTIONS];/* no of xconnections currently sharing tuner */
   int                     num_shares;
   IPFrontEndConfiguration config; 
   int state; 
   IP_NET_SRC_LIST *ipFENetSrcList;
   IPV4_NET_SRC_LIST_EX *ipFENetSrcListV4Ex;
   INTERFACE_CARRIER_STATE interfaceCarrierState;  
   OS_EVENT  *sem_IPFeStatus;     
} IPFrontEndDevice;


/* This will initialize the IPFrontEnd devices */
HDI_STATUS IPFEInit(void);

/* This opens an IPFrontEnd device based on the 'dev_no' */
HDI_STATUS IPFEOpen(int dev_no);

/* This configures the particular IPFrontEnd device based on the protocol (IPV4 or IPV6) and mode (buffered or direct) */
HDI_STATUS IPFEConfigure (int dev_no, int protocol, int mode);

/* This creates a socket for the IPFrontEnd device based on the ipaddresses and ports specified for the source and destination. 
   filter_type specifies the type of filtering (src filtering/dest filtering/both) */
HDI_STATUS IPFEAddGroup(int dev_no, const char *source_ipaddress, unsigned short source_port, const char *dest_ipaddress, unsigned short dest_port, int filter_type);

/* This removes a socket for the IPFrontEnd device based on the ipaddresses and ports specified for the source and destination. 
 *filter_type specifies the type of filtering (src filtering/dest filtering/both) */
HDI_STATUS IPFERemoveGroup(int dev_no, const char *source_ipaddress, unsigned short source_port, const char *dest_ipaddress, unsigned short dest_port, int filter_type);

/* This enables the IPFrontEnd device to start filtering the packets based on the groups added */
HDI_STATUS IPFEStart(int dev_no);

/* This stops the IPFrontEnd device to filter the packets */
HDI_STATUS IPFEStop (int dev_no);

/* This is used to close the IPFrontEnd device */
HDI_STATUS IPFEClose (int dev_no);

#endif /* IP_FRONTEND_SUPPORTED */

#ifdef ETH_STATUS_NOTIFICATION
/* These functions are added to support ethernet PLUG and UN PLUG notification 
   to the middleware */ 
/* SHIM_CONFIG_ETH_INTERFACE_NAME can be defined in makefile or defines.mk and which is project specific. If not, default it is defined to "eth0" */
#ifndef SHIM_CONFIG_ETH_INTERFACE_NAME     
#define SHIM_CONFIG_ETH_INTERFACE_NAME    "eth0"
#endif

#ifndef SHIM_CONFIG_MAX_ETHERNET_DEVICES 
#define MAX_ETHERNET_DEVICES    2
#else
#define MAX_ETHERNET_DEVICES SHIM_CONFIG_MAX_ETHERNET_DEVICES
#endif

typedef enum
{
   ETHERNET_CONFIG_STATE_INIT=0, /* If the device is in configured state */
  ETHERNET_CONFIG_STATE_OPEN, /* If the device is in Open State */
   ETHERNET_CONFIG_STATE_CLOSE, /* If the device is in Closed state */
   ETHERNET_CONFIG_STATE_UNKNOWN = 0xFF /* If the device is in unknown state. */
}ETHERNET_CONFIG_STATE;

typedef struct ethernet_device
{
    ETHERNET_CONFIG_STATE ethConfigState;
    INTERFACE_CARRIER_STATE  ethCarrierState;
    char  interfaceName[MAX_INTERFACE_NAME_LEN];
}NETWORK_DEVICE;

HDI_STATUS EtherInit(void);
HDI_STATUS SHIM_EthernetInitialise(char *);
HDI_STATUS SHIM_EthernetOpen(char *);
HDI_STATUS SHIM_EthernetClose(char *);
HDI_STATUS SHIM_EthernetDown(char *);

/* This funtion returns the number of active ethernet connections */
USHORT GetNumberOfActiveEthernetConnections(void);

#endif /* ETH_STATUS_NOTIFICATION */

#endif 
