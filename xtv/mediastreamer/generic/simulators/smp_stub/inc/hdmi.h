/**** HDMI.H ***********/

#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef STBS
#include <poll.h>
#else
#include <sys/poll.h>
#endif

#include <time.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/select.h>
#include <stdlib.h>

#include <errno.h>

#ifndef STBS
#include <signal.h>
#endif 

#include <platform_config.h>
#include <common.h>
#include <dvihdmi.h>
#include <digitaloutput.h>

extern char* errno2String(void);

int startHdmi( uint32_t hfd );	// hfd = File descriptor
void stopHdmiThread(void);
int setupHdmi( uint32_t hfd );	// hfd = File descriptor
