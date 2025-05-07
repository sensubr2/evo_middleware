/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	basictypes.h
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Basic type definitions
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef BASICTYPES_H
#define BASICTYPES_H

#ifdef XTVSER_CONFIG_OS_VXWORKS 
#include <stdio.h>
#endif /* #ifdef XTVSER_CONFIG_OS_VXWORKS  */
#include "xtvtypes.h"

#ifndef MW_OTV

#include "type.h"
#include "apitype.h"

#else

#ifndef NULL
#ifdef  __cplusplus
#define NULL    0
#else
#define NULL    ((void *)0)
#endif
#endif

#ifndef MW_OTV_EPG_BUILD

#ifdef FALSE
#undef FALSE
#endif

#ifdef TRUE
#undef TRUE
#endif


typedef enum boolean {
    FALSE = 0,
    TRUE  = 1
} BOOLEAN;
#endif /* #ifndef MW_OTV_EPG_BUILD */
#endif /* #ifndef MW_OTV */

#ifndef BASETYPES
#define BASETYPES

/* These are already defined in type.h or apitype.h */
#ifndef MW_CORE
typedef long LONG;
typedef unsigned char UBYTE;
#ifndef  XTVSER_CONFIG_OS_VXWORKS 
#ifndef MW_OTV_EPG_BUILD
typedef unsigned long ULONG;
typedef unsigned short USHORT;
#endif /* #ifndef MW_OTV_EPG_BUILD */
#endif /* #ifndef  XTVSER_CONFIG_OS_VXWORKS  */
#endif /* #ifndef MW_CORE */


#ifndef XTVSER_CONFIG_OS_VXWORKS 
typedef BOOLEAN BOOL;
typedef unsigned char UCHAR;
#endif /* #ifndef XTVSER_CONFIG_OS_VXWORKS   */

typedef UBYTE *PUBYTE;
typedef ULONG *PULONG;
typedef USHORT *PUSHORT;
typedef UCHAR *PUCHAR;
typedef char *PSZ;
typedef void *PVOID;

#endif /* #ifndef BASETYPES */

#define KILO_BYTE                   (1024)
#define INVALID_HANDLE_VALUE		(0)
#define INVALID_TASK_ID				(0xFFFFFFFF)

#endif

