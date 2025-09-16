#include <time.h>
#include <errno.h>
#include <stdio.h>
#include <fcntl.h>

#include "sqliteInt.h"
#include "os.h"
#include "workaround_posix.h"  



char* DBENGINE_getcwd(char *buf, size_t size)
{
#ifdef POSIX_SUBSET
	return "/NDS/";
#else
	return getcwd(buf,size);
#endif
}

struct DBENGINE_tm* DBENGINE_localtime(const time_t *ptime)
{
#ifdef POSIX_SUBSET
	static struct DBENGINE_tm mytm ;
	static struct DBENGINE_tm *pTm = &mytm ;
	pTm->tm_year =106;
	pTm->tm_mon  = 6;
	pTm->tm_hour =12;
	pTm->tm_mday = 6;
	pTm->tm_min  =59;
	pTm->tm_sec  =59;
	return pTm;
#else
	return localtime(ptime);
#endif

}

/* accces */
//unsigned long  GetFileAttributesW( unsigned short lpFileName );

int DBENGINE_access(const char *pathname, int mode)
{
#if OS_WIN
	return 0;
#else
#ifdef POSIX_SUBSET
	int fd;
	fd =open (pathname,O_RDWR);
	if (fd <0)
		return -1;
	else
	{
		close(fd);
		return 0;
	}
#else
	return access(pathname,mode);	
#endif
#endif
}

time_t DBENGINE_time(time_t *t)
{
#ifdef POSIX_SUBSET
	return 0;
#else
	return time(t);
#endif
}

i64 DBENGINE_allshr(i64 a,int b)
{
#ifdef POSIX_SUBSET
	i64 mod_2;
	int i;
	i64 result = a;
	for (i=0; i < b; i++)
	{
		mod_2 = result % 2;
		result =((a - mod_2)/2) ;
	}
	return result ;
#else
	return allshr(a,b);
#endif
}





