/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMTask.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace NDS_NS;
using namespace CTM_NS;

#define CTMTaskClassName "CTM Task"


/* Define static class member */
void * CTMTaskClass::ctm_task_sync_sem_handle;

#if defined _MSC_VER && !defined CTM_LABRAT
#include <stddef.h>
typedef unsigned long	u_int32;
typedef u_int32		ot_uid;
typedef	u_int32	date_t;
typedef struct
{
	char *	prod_name, appl_name;
	ot_uid	prodid, applid;
	date_t	expiration_date;
	u_int32	authorization_flags;
	size_t	file_limits;
	size_t	file_usage;
} secure_attb;

static int o_fs_register_client( secure_attb *client_attb, const char* client_home ) {
	return 0;
}
#endif

CTMTaskClass::CTMTaskClass() : Task(CTMTaskClassName) {}

static inline bool continueCondition(bool flag) {
#ifdef _MSC_VER
    return flag;
#else
    return true;
#endif
}

extern "C"
{
	/* For testing on PC!!.
	task_sync_sem is a semaphore that was already created by CORE */
	extern void* task_sync_sem;
}

void CTMTaskClass::main(void* data) {

	/* Block CTM task main function until process creation completes successfully. The 
	semaphore is released by CTMTaskClass::run */
	NDSOS::requestSemaphore(ctm_task_sync_sem_handle);

	/* TBD: Assert CTM task is ready : assert (CTMTask::getInstance()->handle_ != UNDEF_ULONG); */ 

#ifndef CTM_LABRAT
	#ifdef CTM_MW_CORE

		/* Block CTM task until higher priority tasks start running.
		This is the task initialization pattern defined by core.  */

		/* semaphore already created by CORE, and at this point should be taken */
		X_NDS_OS_RequestSemaphore (task_sync_sem); /* TBD - CQ 136449 */
	#endif
#endif

	/* Perform task initializations common to OTV and CORE */
    bool res = true;
    NDS_NS::Queue* queue = CTMTask::getInstance()->getQueue();
	XSTATUS stat = CTM::getInstance()->init(queue);

#ifndef CTM_LABRAT
	#ifdef CTM_MW_CORE
		/* Release semaphore regardless of the value of 'stat' so that 
		other processes aren't blocked */
		X_NDS_OS_ReleaseSemaphore (task_sync_sem); /* TBD - CQ 136449 */
	#endif
#endif

	if (XSTATUS_OK != stat)
	{
		/* Assert zero. CTM task is not running properly */
		return;
	}

#ifdef CTM_MW_OTV
	CTMTask::getInstance()->registerWithOtvfs();
#endif /* CTM_MW_OTV */

    do {
        res = queue->processNextMsg();
    }
    while (continueCondition(res));
}

bool CTMTaskClass::run(int priority, unsigned long stackSize) {

	bool ret = false;

	XSTATUS sem_stat = NDSOS::createSemaphore(&ctm_task_sync_sem_handle, 0 /* Create a locked semaphore */);

	if (X_OK == sem_stat)
	{
		ret = Task::run(main, priority, stackSize);
		sem_stat = NDSOS::releaseSemaphore(ctm_task_sync_sem_handle);
		if (true == ret)
		{
			/* Return failure if there were any problems with the semaphore */
			ret = (X_OK == sem_stat);
		}
	}
	return ret; 
}

bool CTMTaskClass::shutdown() {
	return XSTATUS_OK == CTM::getInstance()->shutdown();
}

#ifdef CTM_MW_OTV
void CTMTaskClass::registerWithOtvfs() {
	static secure_attb register_client_attributes; /* must be static */
	static char PROD_NAME[10]="NDS XSG";
	static char APP_NAME[10]="IEPG";

	register_client_attributes.prod_name = F_make(char,0,PROD_NAME);
	register_client_attributes.appl_name = F_make(char,0,APP_NAME);
	register_client_attributes.prodid = 0x01;
	register_client_attributes.applid = 0x10;
	register_client_attributes.expiration_date = 0x7fffffff;
	register_client_attributes.authorization_flags = 0x28cd8;
	register_client_attributes.file_usage = 0xffffffff;
	register_client_attributes.file_limits = 0xffffffff;

	XSTATUS stat = o_fs_register_client(&register_client_attributes, NULL);
}
#endif /* CTM_MW_OTV */
