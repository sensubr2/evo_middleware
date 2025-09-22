/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

  Project:			Win32 Kernel Implementation / Runtime
  Component:		crt
  CVS Module		platform/win32

  $Id: stdint.h,v 1.1 2004/09/13 15:33:55 taylorst Exp $

*************************************************************************** */

#ifndef __xstdint_h__
#ifndef __INCvxTypesh
#ifndef _STDINT

#define _STDINT
#define __INCvxTypesh
#define __xstdint_h__
#include <xtvtypes.h>

// For solving definition problems in VxWrks.
#ifdef VXWORKS 
typedef long fpos_t; 
#endif

#ifndef _SSIZE_T
typedef int ssize_t;
#define _SSIZE_T
#endif

typedef unsigned char	uchar_t;
typedef unsigned short	ushort_t;
typedef unsigned int	uint_t;
typedef unsigned long	ulong_t;

typedef unsigned char	 uint8_t;
typedef unsigned short	 uint16_t;
typedef unsigned long	 uint32_t;

typedef signed char		int8_t;
typedef signed short	int16_t;
#ifndef __GNUC__
typedef signed long		int32_t;
#else
typedef signed int int32_t;
#endif /* __GNUC__ */
/*
#if defined (CROSSNT)
typedef unsigned long long uint64_t;
typedef signed long long int64_t;
#else
typedef unsigned __int64 uint64_t;
typedef signed __int64  int64_t;
#endif
*/
#endif /* _STDINT */
#endif /* __INCvxTypesh */
#endif /* __xstdint_h__ */
