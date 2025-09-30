/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : test/debug over IP
*  File Name           : ipdebug.c
*  Author              : Abhishek Desai.
*  Originated          : 28 Jan 2009
*
*  Description         :  header file for testing and debugging functionality
*                        using the IP interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef IP_DEBUG_H
#define IP_DEBUG_H

extern void IpDebugPostEthSem(void);
extern void IpDebugPendEthSem(void);

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES

/* 1497402 */
#if !defined (FDT_MAX_FILL_BUF_SIZE)
#define FDT_MAX_FILL_BUF_SIZE 10*1024
#endif

#if !defined (FDT_MAX_DATA_BLOCK_COUNT)
#define FDT_MAX_DATA_BLOCK_COUNT 15
#endif

typedef struct fillbuff
{
    BOOLEAN buffer_full;
    USHORT  offset;
    BYTE fillBuf[FDT_MAX_FILL_BUF_SIZE];    
 }FILLBUFF;

BYTE LOGWriteFile (USHORT length, UBYTE *log_data_p);
BYTE InitUSBFile(void);


#endif /* ENABLE_FAST_DEBUG_TRACES */


#endif /*IP_DEBUG_H*/

