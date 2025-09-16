#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE



#include <string.h>
#include "ndsos.hpp"
#include "config.h"

#include "Queue.hpp"
#include "MsgProcessor.hpp"
#include "Task.hpp"
#include "Event.hpp"

#include <string.h>

using namespace NDS_NS;

/*===========================================================================*/
Task::Task(char* name)
: handle_(UNDEF_ULONG), status_(TASK_NOT_INITIALIZED) {
	/* TBD: use strncpy */
	strcpy(name_, name);
	queue_.setTask(this);
}

/*===========================================================================*/
bool Task::init() {
	if (TASK_NOT_INITIALIZED != status_) return false;

	status_ = TASK_INITIALIZED;
	return true;
}

/*===========================================================================*/
bool Task::run(NDSOS::MAINFUNCTION main, int priority, unsigned long stackSize) {
	if (TASK_INITIALIZED != status_) return false;

	/* TBD: ensure main function is aware that it needs to wait until queue is ready. */
	if (NDSOS::createProcess(name_, main, priority, stackSize,
		Queue::QUEUE_SIZE, Queue::MAX_MSG_LENGTH_SIZE, &handle_)) return false;

	status_ = TASK_RUNNING;
	return true;
}

