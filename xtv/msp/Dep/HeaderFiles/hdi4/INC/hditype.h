/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hditype.h
*  Author              : Jon Taylor
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   jhoonshin  $$Date:   Feb 12 2009 12:27:10  $
*
******************************************************************************/

#ifndef _HDITYPE_H
#define _HDITYPE_H


/* standard return values from HDI functions */

/*  OK and NOT_OK defined in type.h          */

#define FEATURE_NOT_SUPPORTED      2
#define FEATURE_NOT_IMPLEMENTED    3
#define HARDWARE_RESTRICTION       4
#define PARAMETER_ERROR            5
#define NO_PID                     6
#define NO_SPACE                   7
#define INCOMPLETE_TRANSFER        8
#define NO_XCONNECTION             9
#define MAX_XCONNECTIONS_ASSIGNED 10
#define HDI_EN_SEND_PENDING       11
#define PORT_ERROR                12
#define NO_PTS                    13
/* values 11..15 reserved */


/* Following HDI_STATUS definitions are dedicated to SHIM only. 
   SHIM's dedicated return values should be larger than 0x1000 */
#define ASYNCHRONOUS            0x1001

#define DEMUX_NOT_ALLOCATED     0xFFFFFFFF
#define PRODUCER_NOT_ALLOCATED  0xFFFFFFFF
#define CONSUMER_NOT_ALLOCATED  0xFFFFFFFF

typedef USHORT HDI_STATUS;

typedef struct packet_transfer_params
{
    UBYTE  *write_p;
    USHORT main_transfer_size;
    UBYTE  *buffer_start_p;
    USHORT additional_transfer_size;
} PACKET_TRANSFER_PARAMS;

typedef struct yuv_colour
{
    UBYTE y;
    UBYTE u;
    UBYTE v;
} YUV_COLOUR;

/* Remote addressing range */
typedef enum hdi_ir_address
{
    HDI_IR_PRIMARY,
    HDI_IR_SECONDARY,
    HDI_IR_TERTIARY, 
    HDI_IR_QUATERNARY
}HDI_IR_ADDRESS;

typedef enum
{
    EN_VERSION_IPV4    = 0,
    EN_VERSION_IPV6    = 1,
    EN_VERSION_IPV4_V6 = 2
}EN_VERSION;

typedef enum line_21_modes
{
    LINE_21_INSERTION_OFF = 0,
    LINE_21_INSERTION_ON  = 1  
} LINE_21_MODES;

#endif /* #ifndef _HDITYPE_H */

