#include <SsfMngr/PersistData.h>
#include "configParams.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("PersistData.cpp");
long PersistData::persistFileName_ = 1;
/****************************************************
*
****************************************************/
PersistData::PersistData():persistentHandle_(0)
{}

/****************************************************
*
****************************************************/
void PersistData::SaveFileName(long name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::SaveFileName");

	persistFileName_ = name;
}

/****************************************************
*
****************************************************/
long PersistData::ReadFileName()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::ReadFileName");

	return persistFileName_;
}

/****************************************************
*
****************************************************/
int PersistData::openPersistency()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::openPersistency");

	return 0;
}
