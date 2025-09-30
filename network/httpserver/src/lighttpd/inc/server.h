#ifndef _SERVER_H_
#define _SERVER_H_

#include "base.h"

/* start NDS */
#include <signal.h>
#ifndef __sig_atomic_t_defined
typedef int sig_atomic_t;
#endif
/* end NDS */

int config_read(server *srv, const char *fn);
int config_set_defaults(server *srv);

/* start NDS */
void main_thread_routine(void);
/* end NDS */

#endif
