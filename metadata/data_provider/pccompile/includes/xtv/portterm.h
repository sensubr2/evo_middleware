//
// portterm.h
//  
//   EBS - ERTFS
//  
//   Copyright EBS Inc , 1993,1994,1995
//   All rights reserved.
//   This code may not be redistributed in source or linkable object form
//   without the consent of its author.
//
//
//    Module description:
//        This file contains terminal IO routines used by the sample programs
//        and by routines that print diagnostics. 
//
//        Two sets of macros are exported from this module.. tm_gets() and
//        tm_printf() and tm_printf_x(X,Y,Z).
//        tm_gets() reads a line from the console, tm_printf() implements
//        a XDBG_Printf algorithm to the console.
//  
// Printf and gets are not essential for the operation of rtfs but are handy
// please search the code for where they are used and replace them with 
// os specific code.

//#include <stdio.h>

//#include "types.h"
//#include "debug.h"
/*#define MMAC_DEBUG_ENABLE */
#if 0 /*def MMAC_DEBUG_ENABLE */

#define tm_gets(X) MMAC_DEBUG_GetChar( X )
#define tm_printf(X) MMAC_DEBUG_Print( MMAC_DEBUG_MSG, X)
#define tm_printf_2(X,Y) MMAC_DEBUG_Print(MMAC_DEBUG_MSG, X,Y)
#define tm_printf_3(X,Y,Z) MMAC_DEBUG_Print(MMAC_DEBUG_MSG, X,Y,Z)

#else
#if 1 /*def _MSC_VER */
#define tm_gets(X)			XDBG_gets(X)
#define tm_printf(X)		XDBG_Printf(X)
#define tm_printf_2(X,Y)	XDBG_Printf(X, Y)
#define tm_printf_3(X,Y,Z)  XDBG_Printf(X,Y,Z)

#else
#define tm_gets(X) 
#define tm_printf(X) 
#define tm_printf_2(X,Y) 
#define tm_printf_3(X,Y,Z) 
#endif /*_MSC_VER */

#endif //MMAC_DEBUG_ENABLE


