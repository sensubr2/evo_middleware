#include <unistd.h>

#if !defined( _TEST_SLEEP_ )
#define _TEST_SLEEP_

#define DLY (50)

/* ---------------------------------------------------------------------------- */
#include <time.h>
int test_sleep(int msec)
{
	usleep(msec*1000);    /* In the posix subset */

/* 	struct timespec delay; */
	
/* 	if(msec<=0) return 0; */
/* 	delay.tv_sec = msec/1000; */
/* 	delay.tv_nsec= 1000*1000*(msec%1000); */
	
/* 	nanosleep(&delay, NULL); */
	return 0;
}

#endif
