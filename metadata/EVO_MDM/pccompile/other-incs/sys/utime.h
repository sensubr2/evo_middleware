#ifndef _SYS_UTIME_H
#define _SYS_UTIME_H

/*   
     This file overrides  utime.h in libc/include/sys.
*/

#ifdef __cplusplus
extern "C" {
#endif

#include <sys/types.h>

struct utimbuf 
{
  time_t actime;
  time_t modtime; 
};

#ifdef __cplusplus
};
#endif

#endif /* _SYS_UTIME_H */
