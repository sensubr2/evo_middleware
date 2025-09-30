/*
  THIS FILE HAS BEEN MODIFIED OR ADDED BY STMicroelectronics, Inc. 1999-2003
*/

/**
*** static char sccs_id[] = "$Id: param.h,v 1.3 2001/01/18 01:09:37 frb Exp $ ";
**/

#ifndef _SYS_PARAM_H
# define _SYS_PARAM_H

#include <sys/config.h>
#include <machine/endian.h>
#include <machine/param.h>

#include <time.h>
#include <limits.h>

# define HZ (CLOCKS_PER_SEC / 1000)
# define NOFILE	(60)
# define PATHSIZE (1024)
# define MAX_ALARM   (ULONG_MAX / (HZ * 2))
# define MAX_VTALARM (ULONG_MAX / (HZ * 2))
# define MAX_PROF    (ULONG_MAX / (HZ * 2))

#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))

#endif
