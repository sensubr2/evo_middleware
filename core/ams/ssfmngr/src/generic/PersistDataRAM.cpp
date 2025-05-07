#include "PersistData.h"
#include "configParams.h"
#include "amsDebug.h"

#if MEDIA_TYPE_ != SSF_RAM
#error MEDIA_TYPE_ must be SSF_RAM !!!
#endif

AMS_DEBUG_DEFINE_FILE_INFO("PersistDataRAM.cpp");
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
void PersistData::SaveForwardTime(long time)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::SaveForwardTime");

	persistLastForwardTime_ = time;

	AMS_DEBUG_TRACE(("save last forward time =  :%d\n", persistLastForwardTime_));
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
long PersistData::ReadLastForwardTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::ReadLastForwardTime");
	

	AMS_DEBUG_TRACE(("read last forward time =  :%d\n", persistLastForwardTime_));
	return persistLastForwardTime_;
}

/****************************************************
*
****************************************************/
int PersistData::openPersistency()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::openPersistency");

	return 0;
}

/****************************************************
*
****************************************************/
void PersistData::readFile()
{
	return;
}

/****************************************************
*
****************************************************/
void PersistData::saveToFile()
{
}

