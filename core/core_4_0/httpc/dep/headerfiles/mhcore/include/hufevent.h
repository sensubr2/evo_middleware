/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : 
*  Task/Module Name    : Huffman Compression Task
*  File Name           : hufevent.h
*  Author              : Lee Edwards
*  Originated          : 06/05/03
*
*  Description         : Definitions for huffman task events and payloads
*                      
******************************************************************************/
#ifndef __HUFFEVENT_H__
#define __HUFFEVENT_H__
 
#define HUFF_EV_OFFSET                      (0x50000000UL)

#define HUFF_EV_COMPRESS_SUBTABLE           (HUFF_EV_OFFSET + 0x01)

typedef struct huff_pl_compress_subtable
{
    SERVICE_REF service_ref;
    USHORT start_date;
} HUFF_PL_COMPRESS_SUBTABLE;
 
#endif /* __HUFFEVENT_H__ */




