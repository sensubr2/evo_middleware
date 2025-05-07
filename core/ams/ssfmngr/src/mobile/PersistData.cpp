#include <SsfMngr/PersistData.h>
#include "configParams.h"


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
	persistFileName_ = name;
}

/****************************************************
*
****************************************************/
long PersistData::ReadFileName()
{
	return persistFileName_;
}

/****************************************************
*
****************************************************/
int PersistData::openPersistency()
{
	return 0;
}






