#include <framework/inc/notifier.h>



/****************************************************
*
****************************************************/
void Notifier::AddObserver(Observer *obsrv)
{
	ObservList_[observNum_++] = obsrv;
}

/****************************************************
*
****************************************************/
void Notifier::SendToObservers(unsigned short message){

	for (int i = 0 ; i < observNum_; i++)
		ObservList_[i]->ProcessNotification(message);
}


/****************************************************
*
****************************************************/
void Notifier::SendToObservers(unsigned short tag, void* message){

	for (int i = 0 ; i < observNum_; i++)
		ObservList_[i]->ProcessNotification(tag, message);
}
