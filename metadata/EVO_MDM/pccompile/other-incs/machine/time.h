/*
  THIS FILE HAS BEEN MODIFIED OR ADDED BY STMicroelectronics, Inc. 1999-2004
*/

#ifndef	_MACHTIME_H_
#define	_MACHTIME_H_

#if defined(__ST200)
#include <machine/sysconf.h>
#define _CLOCKS_PER_SEC_  sysconf(_SC_LX_CLOCKS_PER_SEC)
#else

#if defined(__rtems__) || defined(__os21posix__)
#define _CLOCKS_PER_SEC_  sysconf(_SC_CLK_TCK)
#else /* !__rtems__&& !__os21posix__ */
#if defined(__arm__) || defined(__thumb__)
#define _CLOCKS_PER_SEC_ 100
#endif
#endif /* !__rtems__ && !__os21posix__ */
#endif /* __ST200 */

#endif	/* _MACHTIME_H_ */


