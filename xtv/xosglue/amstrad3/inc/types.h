#ifndef _types_h_
#define _types_h_

#include "mmac_config.h"

/****************************************************************        
*                                                                        
* FILENAME                                                              
*	        types.h                                                         
*                                                                        
* PURPOSE                                                               
*	        Defines system wide types
*                                                                        
* AUTHOR                                                                
*	        JD                                                   
*                                                                        
* DATE                                                                 
*	        27/APR/1998                                                      
*                                                                        
* HISTORY
*
* $Log: types.h $
*  \main\8 6/25/2002 2:02 PM mawsong
* change UI64 from unsigned long long to unsigned long when using intent
* 
*  \main\7 6/24/2002 9:52 AM dowdellj
* CHANGES AFTER COMPILING WITH MISRA
* 
*  \main\6 4/12/2002 10:30 AM mawsong
* change long type to 64 bits for MMAC_RTOS_INTENT
* 
*  \main\5 9/12/01 8:06 PM gojimah
*  \main\4 7/23/01 1:28 PM dowdellj
* Added RPC Event
* 
*  \main\3 6/27/01 3:05 PM dowdellj
*
*****************************************************************        
*                                                                     
* Copyright 1998-2001 NEC Electronics (UK) Ltd.                            
*                                                                     
* This file is the property of NEC Electronics (UK) Ltd. The          
* unauthorised use, copy and transfer of all or any part of this  
* file is forbidden.                                                       
*                                                                     
****************************************************************/     

typedef char			I8;
typedef unsigned char 		UI8;
typedef short				I16;
typedef unsigned short		UI16;
/* INTENT: long to 64-bits */
#if MMAC_RTOS_INTENT
typedef int					I32;
typedef unsigned int		UI32;
#else
typedef long				I32;
typedef unsigned long		UI32;
#endif

typedef UI32 MMAC_RPC_EVENT;

/* Currently Greenhills does not provide support for
 * 64-bit ints in 32-bit mode.  When they do, we might
 * change to long long types.
 */
#if MMAC_UI64_STRUCT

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

#else

#if MMAC_RTOS_INTENT
typedef long			I64;
typedef unsigned long	UI64;
#else
typedef long long			I64;
typedef unsigned long long	UI64;
#endif

#endif

typedef	struct
{
	I16		left;
	I16		right;
	I16		top;
	I16		bottom;
}	MMAC_RECT;

typedef	struct
{
	I16	x;
	I16	y;
}	MMAC_COORD;

typedef UI8	MMAC_BOOL;

#define MMAC_FALSE	0
#define MMAC_TRUE	!(MMAC_FALSE)

/****************************************************************/ 
/*                     END OF UNIT                              */ 
/****************************************************************/ 

#endif
