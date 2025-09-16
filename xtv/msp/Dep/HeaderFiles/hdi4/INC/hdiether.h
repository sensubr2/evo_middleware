/*****************************************************************************
*  Copyright (c) 2006  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : HDI TEST TOOL 4
*  Task/Module Name        : HDI/CORE
*  File Name           : hdiether.h
*  Author          : Yong-Hae Lee
*  Originated          : 
*
*  Description         : Data Type & HDI Function for Ethernet
*              :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sundlee  $$Date:   Aug 16 2006 12:47:02  $
*
******************************************************************************/

#ifndef _HDIETHER_H_
#define _HDIETHER_H_

/*****************************************************************************/
/* Defines                                                                   */
/*****************************************************************************/


/*****************************************************************************/
/* typedefs - enumerations                                                   */
/*****************************************************************************/
/* EN_NETWORK_STATUS is similar to CM_NETWORK_STATUS which is already defined in hdicable.h */
typedef enum en_network_status                                           
{                                                                        
    EN_NO_ERROR = 0,        /* No error */                                   
    EN_EINVAL = 1,          /* Invalid function call (parameter) */              
    EN_ENETDOWN = 2,        /* Network is down (send failed) */              
    EN_ENETUNREACH = 3,         /* Network unreachable (keep alive failed) */    
    EN_ENOTINITIALIZED = 4,     /* Not initialised */                        
    EN_EOUTPUTFULL = 5,         /* Send failed due to output list being full */  
    EN_ERENTRANT = 6,       /* Non re-entrancy error */                      
    EN_ERSCINITFAIL = 7,        /* Resource initialisation failed */             
    EN_ETIMEDOUT = 8        /* Timeout */                                        
} EN_NETWORK_STATUS;                                                     

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/
typedef struct                       
{
    ULONG alignmentErrors;
    ULONG fcsErrors;
    ULONG singleCollisionFrames;
    ULONG multipleCollisionFrames;
    ULONG deferredTransmissions;
    ULONG lateCollisions;
    ULONG excessiveCollisions;
    ULONG internalMacTransmitErrors; 
    ULONG carrierSenseErrors;
    ULONG frameTooLongs;
    ULONG internalMacReceiveErrors;  
} EN_STAT_DATA;

/* TBD */
typedef struct
{
    void *p_input;
    void *p_output;
    ULONG input_buffer_size;
    ULONG output_buffer_size;
    ULONG output_length;
    ULONG major_code;
    ULONG minor_code;
} EN_IOCTL_DATA;

typedef struct
{
    BOOLEAN ipv4_supported;
    BOOLEAN ipv6_supported;
    ULONG multicast_list_num;
}EN_CAPABILITY;

/*****************************************************************************/
/* public function prototypes                                                */
/*****************************************************************************/
extern HDI_STATUS CORERequestEthernetRxDataBuffer(USHORT length, void **buffer);
extern HDI_STATUS COREEthernetDataReceived(UBYTE *buffer, USHORT length);
extern HDI_STATUS COREEthernetDataSent(UBYTE *buffer);

extern HDI_STATUS HDIGetEthernetCapability(EN_CAPABILITY *capability_p);
extern HDI_STATUS HDIEthernetInitialise(UBYTE *mac_address);
extern HDI_STATUS HDIEthernetOpen(void);
extern HDI_STATUS HDIEthernetSend(UBYTE *buffer, USHORT length);
extern HDI_STATUS HDIEthernetSendDone(UBYTE *buffer, USHORT length, EN_NETWORK_STATUS *error);
extern HDI_STATUS HDIEthernetClose(void);
extern HDI_STATUS HDIEthernetSetMulticastList(UBYTE *pMACAddr, USHORT elems);
extern HDI_STATUS HDIEthernetRemoveMulticastList(UBYTE *pMACAddr, USHORT elems);
extern HDI_STATUS HDIEthernetGetMulticastList(UBYTE *pMACAddr, USHORT max_elems, USHORT *elems_p);
extern HDI_STATUS HDIEthernetSetIPVersion(EN_VERSION version);
extern HDI_STATUS HDIEthernetIoctl(EN_IOCTL_DATA *ioctl_data);
extern HDI_STATUS HDIEthernetStats(EN_STAT_DATA *statistics);
extern HDI_STATUS HDIEthernetDown(void);

#endif /* _HDIETHER_H_ */


