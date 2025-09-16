#ifndef _types_h_
#define _types_h_
/****************************************************************
*
* FILENAME
*	        types.h
*
* PURPOSE
*	        Defines system wide types
*
* AUTHOR
*	        MMAC - JD
*
* DATE
* $Date: 9/01/02 12:45p $
*
* $Revision: 1 $
*
*****************************************************************
*
* Copyright 1998 NEC Electronics (UK) Ltd.
*
* This file is the property of NEC Electronics (UK) Ltd. The
* unauthorised use, copy and transfer of all or any part of this
* file is forbidden.
*
****************************************************************/

#include "mmac_config.h"

typedef char 				I8;
typedef unsigned char 		UI8;
typedef short				I16;
typedef unsigned short		UI16;
typedef long				I32;
typedef unsigned long		UI32;

/* Currently Greenhills does not provide support for
 * 64-bit ints in 32-bit mode.  When they do, we might
 * change to long long types.
 */
#ifdef MMAC_64_BIT
typedef long long		I64;
typedef unsigned long long	UI64;

#else
typedef struct
{
	UI32 low;
	UI32 high;
}UI64;

typedef struct
{
	UI32 low;
	I32 high;
}I64;
#endif

typedef UI8	MMAC_BOOL;

#define MMAC_FALSE	(MMAC_BOOL) (0)
#define MMAC_TRUE	(MMAC_BOOL)	(1)

/****************************************************************/
/*                     END OF UNIT                              */
/****************************************************************/

#endif

