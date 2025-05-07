/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _COMPILER_GCC_H_
#define _COMPILER_GCC_H_

/* Global mandatory definitions */
#define __RESTRICT__
#define __VOLATILE__ volatile
#define __INLINE__ inline
#define __PACKED_PRE__
#define __PACKED_POST__ __attribute__ ((packed))

#ifdef CONFIG_DEBUG_ATTRIB
#define CONFIG_DEBUG_ATTRIB_FIRST  __attribute__((format(printf,1,2)))
#define CONFIG_DEBUG_ATTRIB_SECOND __attribute__((format(printf,2,3)))
#define CONFIG_DEBUG_ATTRIB_THIRD  __attribute__((format(printf,3,4)))
#endif

#endif

