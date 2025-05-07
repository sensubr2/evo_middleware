extern "C" 
{
    #include "type.h"
    #include "apitype.h"
    #include "apigui.h"
    #include "apigui32.h"
    #include "davinciapi.h"
    #include "ucos.h"
    #include "malloc.h"
    #include "davinci2d.h"
	#include "asyncimagedecode.h"
	#include "worker_thread_api.h"


    extern int f_controlOSQCreate;
	extern int f_controlOSTaskCreate;

	extern int f_controlHeapAllocate;
	extern int f_controlOSQPostPayload;

    #define SUCCESS 0 
    #define NOMEM 4097
    #define FAILED 65535

    int32_t WorkerThread_Init(void);
	uint32_t WorkerThread_JobEnqueue(JOB_DESCRIPTION *jd);
	extern void* workerThreadMain(void *params);
}

