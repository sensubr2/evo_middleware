#include <amsportinglayer/inc/System.h>
#include <framework/inc/eventProcessor.h>
#include <framework/inc/compactor.h>



/****************************************************
*
****************************************************/
EventProcessor::EventProcessor():defaultCompactor(0),compIdx_(0)
{
	AMS_Memset(compactors_, 0, MAX_COMPACTORS);
}

/****************************************************
*
****************************************************/
void EventProcessor::AddCompactor(Compactor *c)
{
	defaultCompactor = c;
	compactors_[compIdx_++] = c;
}

/****************************************************
*
****************************************************/
void EventProcessor::ProcessEvent(const char *descriptor)
{
	for (int i = 0; i < compIdx_; i ++){
		compactors_[i]->SetTimeStamp();
		compactors_[i]->Send(descriptor);
	}
}
