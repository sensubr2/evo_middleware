#include "stateBase.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("stateBase.cpp");
/******************************************************
*
******************************************************/
void StateBase::PrintName() 
{
	AMS_DEBUG_DEFINE_FUNC_INFO("StateBase::PrintName()");

	AMS_DEBUG_TRACE(("State: [%s]\n",name_));
}

#ifdef AMS_DEBUG
void StateBase::PrintName(const char* event)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("StateBase::PrintName(const char*)");

	AMS_DEBUG_TRACE(("State: [%s], event: [%s]\n", name_, event));
}
#else
void StateBase::PrintName(const char* ){}
#endif
