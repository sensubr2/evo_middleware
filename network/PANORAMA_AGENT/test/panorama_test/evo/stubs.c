#include <semaphore.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <pthread.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <fcntl.h>
#include <errno.h>

#include "evo.h"
#include "test_utils.h"
//#include "stub_defs.h"
#include "systemutil_thread.h"

//#include "primitive_types_spec.c"
//#include "evo_types_spec.c"


#define PRINT_FUNC printf("stubs:%s\n", __FUNCTION__);
#define EMPTY_SYSTEM_STATUS(__s) { PRINT_FUNC return (__s);}
#define LOG(fmt, ...)   printf("<EVO_STUBS>:<%s>:<%d> ",__FUNCTION__,__LINE__); printf(fmt, ##__VA_ARGS__); printf("\n")

#ifdef DEBUG_TEST_STUBS
#define DEBUG_LOG(fmt, ...)   printf("<EVO_STUBS>:<%s>:<%d> ",__FUNCTION__,__LINE__); printf(fmt, ##__VA_ARGS__); printf("\n")
#else
#define DEBUG_LOG(fmt, ...)
#endif

#define DEFAULT_VAL_STRING		   "COUCOU"
#define DEFAULT_VAL_INT			  (2U)
#define DEFAULT_VAL_HEX_STRING	   "0xCAFE"
#define DEFAULT_NUM_INSTANCES		(2U)

#include "pan_conf.h"
#undef __USE_MISC
#include "stubs.h"

/*=============================================================PRIVATE ATTRIBUTES================================================================*/

static struct ShutdownTracker_Tag{
	int counter;
	const char *last;
} ShutdownTracker = {0,""};
/*=============================================================FORWARD FUNCTIONS DEFINITIONS================================================================*/


/*====================================================================PRIVATE FUNCTIONS=====================================================================*/

/*====================================================================PUBLIC  FUNCTIONS=====================================================================*/

/*=================================================================STUBS IMPLEMENTATION==========================================================*/

SYSTEM_STATUS g_shutdown_ret_stat = PAN_STATUS_OK;
void STUBS_SetShutdownRet(int shutDownRet)
{
	g_shutdown_ret_stat = shutDownRet;
}

void STUBS_GetShutdownType(int *numShutdowns, const char **lastType)
{
	*numShutdowns = ShutdownTracker.counter;
	*lastType = ShutdownTracker.last;
	ShutdownTracker.counter = 0;
	ShutdownTracker.last = "";
}

void callPANCB(int cbID, int* params)
{
	switch(cbID)
	{
		/* TODO E have CBs */
	}
}

