#ifdef FAT_SUPPORT
#include "mwpcdisk.h"

int pcntrl_get_power_count(void)    /* __fn__*/
{
    return(1);
}

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
