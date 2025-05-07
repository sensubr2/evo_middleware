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
*  Project Name        : Core 3.0
*  Task/Module Name    : IP Interface Handling
*  File Name           : trcabldrv.h
*  Author              : Jeremy Samways
*  Originated          : 17 August 2001
*
*  Description         : DEBUG_ERROR output.
*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.2  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:04:10  $
*
******************************************************************************/
/* Debug output routines - mimics RTIP */
extern void debug_error(char *string, int type, long val1, long val2);
/* DEBUG_ERROR #defines */
#define DEBUG_ERROR(STR, TYPE, X1, X2)          \
        debug_error((char *)(STR), TYPE, (long)(X1), (long)(X2))

#define NOVAR       0       /* write string only, i.e.val1 and val2 are invalid */
#define EBS_INT1    1       /* val1 is an integer */
#define EBS_INT2    2       /* val1 and val 2 are an integers */
#define LINT1       3       /* val1 is a long signed integer */
#define LINT2       4       /* val1 and val 2 are long signed integers */
#define DINT1       5       /* val1 is a long unsigned integer */
#define DINT2       6       /* val1 and val 2 are long unsigned integers */
#define STR1        7       /* val1 is a string */
#define STR2        8       /* val1 and val 2 are strings */
#define PTR1        9       /* val1 is a pointer */
#define PTR2        10      /* val1 & val2 are pointers */
#define IPADDR      11      /* val1 is an IP address of type PFBYTE */
#define ARPC_ENTRY  12      /* val1 is an arp cache entry */
#define ETHERADDR   13      /* val1 is an ethernet address */
#define PKT			14		/* a packet */

