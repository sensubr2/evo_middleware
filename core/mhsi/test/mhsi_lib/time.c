#include <stdio.h>
#include <string.h>

#define SECONDS_PER_DAY         (60 * 60 * 24)
#define SECONDS_PER_HOUR        (60 * 60)
#define SECONDS_PER_MINUTE      (60)
#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */

int main(int argc, char** argv)
{
    unsigned long int mjd,mutc,input,min,hour,sec;

    input = atoi(argv[1]);

    mjd = (input / SECONDS_PER_DAY)+MJD_01JAN1970;

    mutc = input % SECONDS_PER_DAY;

    printf("\ntimestamp :%lu mjd :%lu mutc :%lu",input,mjd,mutc);

    hour = mutc/SECONDS_PER_HOUR;
    mutc %= SECONDS_PER_HOUR;
    min = mutc/SECONDS_PER_MINUTE;
    sec = mutc%SECONDS_PER_MINUTE;

    printf("\nHH:MM:SS[%lu:%lu:%lu]",hour,min,sec );
}
