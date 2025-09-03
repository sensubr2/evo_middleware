/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */
#include "includes.h"

#ifdef PRINTF_SUPPORTED
/* Print string to console/serial */
void os_printf(const char *fmt, ...)
{
    va_list args;
    char buf[1024];

    if (in_intr)
	return;

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    buf[sizeof(buf) - 1] = 0;

    printf(buf);
}

/* Print string and halt stack execution */
void os_panic(const char *fmt, ...)
{
    va_list args;
    char buf[1024];
    
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    buf[sizeof(buf)-1] = 0;
    
    os_printf("port_panic - %s\n", buf);
    while (1)
        ;
}

#ifdef DEBUG

/* Print a string to debug console */
void os_dprintf(const char *fmt, ...)
{
    va_list args;
    char buf[1024];

    if (in_intr)
	return;

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    buf[sizeof(buf) - 1] = 0;

#ifdef DEBUG_WITH_TIMERS
    os_printf("%3d ms:  %s", dbg_get_time_diff(), buf);
#else
    os_printf("%s", buf);
#endif
}
#endif
#endif
