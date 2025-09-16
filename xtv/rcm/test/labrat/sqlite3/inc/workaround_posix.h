#include <time.h>
#include <errno.h>
#include <stdio.h>

#include "sqliteInt.h"
#include "os.h"

#if OS_UNIX
#include <sys/time.h>
#include <unistd.h>
#endif

#define DBENGINE_F_DUPFD 	(0x0000)
#define	DBENGINE_F_RDLCK			1		/* shared or read lock */
#define	DBENGINE_F_UNLCK			2		/* unlock */
#define	DBENGINE_F_WRLCK			3		/* exclusive or write lock */

struct DBENGINE_flock {
	 short  l_type;      /* Type of lock; F_RDLCK, F_WRLCK, F_UNLCK. */
	 short  l_whence;    /* Flag for starting offset. */
	 off_t  l_start;     /* Relative offset in bytes. */
	 off_t  l_len;       /* Size; if 0 then until EOF. */
	 pid_t  l_pid;       /* Process ID of the process holding the lock; returned with F_GETLK. */

};
struct DBENGINE_tm
{
	int tm_sec;			/* Seconds.	[0-60] (1 leap second) */
	int tm_min;			/* Minutes.	[0-59] */
	int tm_hour;			/* Hours.	[0-23] */
	int tm_mday;			/* Day.		[1-31] */
	int tm_mon;			/* Month.	[0-11] */
	int tm_year;			/* Year	- 1900.  */
	int tm_wday;			/* Day of week.	[0-6] */
	int tm_yday;			/* Days in year.[0-365]	*/
	int tm_isdst;			/* DST.		[-1/0/1]*/
	long int tm_gmtoff;		/* Seconds east of UTC.  */
	char *tm_zone;	/* Timezone abbreviation.  */
};


int DBENGINE_access(const char *pathname, int mode);
time_t DBENGINE_time(time_t *t);
struct DBENGINE_tm* DBENGINE_localtime(const time_t *ptime);
char* DBENGINE_getcwd(char *buf, size_t size);
i64 DBENGINE_allshr (i64 a, int b);









	
