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
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_ip.h
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Wrapper for IP calls. If underlying call changes, we only modify this file.
*
*
******************************************************************************/
#ifndef __IP_RUM__
#define __IP_RUM__
#include "rum.h"
#include "rum_common.h"

/* Max size of an IPV6 address represented in string is 45 bytes
   rounded off to 48 for word alignment */
#define MAX_IPV6_ADDR_STR_LEN (48)

typedef enum RUM_IP_TYPE_tag
{
    RUM_IP_TYPE_UNDEF,
    RUM_IP_TYPE_V4,
    RUM_IP_TYPE_V6
}RUM_IP_TYPE;

typedef struct RUM_IPList_tag {
    UBYTE ipAddress[MAX_IPV6_ADDR_STR_LEN]; /* Size enough to hold a IPV6 address also in string format*/
    RUM_IP_TYPE  ipType;
} RUM_IPList;


#define RUM_MAX_IP_PER_INTERFACE 3  /*ipv4, maybe ipv6 also ?*/


/*--------------------------------------------
             RUM_IPGetDefaultInterfaceIPAddress
--------------------------------------------*/
/*!
 *  \brief
 *       Call to get device IP address list
 *       Currently only one IPV4 address associated with the default interface
 *       is returned , later it has to be enhanced to support IPV6 if required
 *
 *  \param[out] ipList (list of ip's)
 *  \param[In/out] Size of the ipList passed , will return the actual no. of IP
 *                 addresses filled.
 *  \return RUM_IP_STATUS_OK / RUM_IP_STATUS_NOT_OK
*/
RUM_STATUS RUM_IPGetDefaultInterfaceIPAddress(RUM_IPList* ipList, uint8_t *numIP);

#endif

