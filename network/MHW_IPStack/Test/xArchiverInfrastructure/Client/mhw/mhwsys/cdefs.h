/* This file is a wrapper for GNU's sys/cdefs.h.
 */

/* MG
#include "C:/cygwin/usr/include/sys/cdefs.h"
*/
#include "cdefs_cygwin.h"

#undef __inline
#ifdef __cplusplus
#  define   __inline inline
#endif

/* we do not want throw() after our function declarations */
/* our compiler provides Gnu C extensions, but not Gnu C++ ! */
#undef __THROW
#define __THROW

