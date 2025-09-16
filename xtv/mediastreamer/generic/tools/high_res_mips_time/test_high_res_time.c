#include <stdio.h>
#include <fcntl.h>

int sleep_seconds = 2;

int main ()
{
    int fd;
    int bytes_read;
    unsigned long time1;
    unsigned long time2;
    int i=0;

    fd = open("/proc/high_res_time", O_RDONLY);

    if (fd == -1)
    {
	
        perror ("Error opening /proc/high_res_time");
	return 1;
    }

    bytes_read = read(fd, &time1, sizeof(time1));
    sleep(sleep_seconds);
    read(fd, &time2, sizeof(time2));
    printf ("Diff : %lu\n", (time2-time1)/sleep_seconds);
/*
    while (bytes_read != 0)
    {
	printf ("time %lu - bytes read %d\n",time, bytes_read);
	bytes_read = read(fd, &time, sizeof(time));
	if (i>10000) break;
    } 
*/
    close(fd);
    return 0; 
}
