/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  (Core) (Servmon)
*  File Name           :  ip_types.h
*  Author              :  Sharda B.
*  Originated          :  06/03/2009
*
*  Description         :  All CORE internal types can be added here.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   shardab  $$Date:   Mar 06 2009 15:47:28  $
******************************************************************************/

#ifndef IP_TYPES_H
#define IP_TYPES_H

/* NOTE - There are equivalents for these IP Address
          related types in apitype.h. Usage of the below
          types should be avoided in future */

#define IPV6_ADDRESS_STRING_LENGTH         (48)
#define IPV4_ADDRESS_STRING_LENGTH         (16)

/*! \brief This structure will hold the port and IPv4 address information. */
typedef struct ip_v4_address
{
    BYTE ip_address[IPV4_ADDRESS_STRING_LENGTH];/*<! IPv4 address in dotted decimal format*/
}IP_V4_ADDRESS;

/*! \brief This structure will hold the port and IPv6 address information. */
typedef struct ip_v6_address
{
    BYTE ip_address[IPV6_ADDRESS_STRING_LENGTH];/*<! IPv6 address in dotted decimal format */
}IP_V6_ADDRESS;

/*! \brief  This structure will be filled with either IPv4/IPv6 information based on the
    protocol type choosen. */
typedef struct IP_Address_Info
{
    UBYTE inet_address_family;
    union
    {
        IP_V6_ADDRESS ip_v6_address;/*<! Contains IPv6 address and port information. */
        IP_V4_ADDRESS ip_v4_address;/*<! Contains IPv4 address and port information. */
    }address_type;
    USHORT  port_no; /*<! updated with the port information. */
}IP_ADDRESS_INFO;

#endif /* !IP_TYPES_H */

