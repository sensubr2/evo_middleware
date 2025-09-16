
/* --------------------------- */
/* Author : Yair Mirsky        */
/* ----------------------------*/

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

static int high_res_time_fd = -1;
static int ticks_per_second = 0;

unsigned long ms_profiler_port_get_ticks(void)
{
    unsigned long time;

    if ( read(high_res_time_fd, &time, sizeof(time)) == sizeof(time))
	return time;
    return 0;
}

int ms_profiler_get_ticks_per_second(void)
{
    unsigned long time;

    if (high_res_time_fd == -1)
    {

	high_res_time_fd = open("/proc/high_res_time", O_RDONLY);
	if (high_res_time_fd == -1)
	{
	    perror("Are you sure you /proc/high_res_time is installed?\n");
	    return 0;
	}
	time = ms_profiler_port_get_ticks();
	sleep(1);
	ticks_per_second = ms_profiler_port_get_ticks()-time;
    }

    return ticks_per_second;
}
