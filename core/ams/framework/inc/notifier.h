#ifndef NOTIFIER_OBJECT_H
#define NOTIFIER_OBJECT_H

#include <framework/inc/observer.h>

typedef enum{
	NO_NOTIFICATION = 0,
	ADD_PANEL,
	REMOVE_PANEL,
	CHANGE_PANEL,
	CHANGE_EVENT_CLASS,
	OPEN_FILE,
	CLOSE_FILE,
	OPEN_EXISTING_FILE,
	OPEN_FILE_WITHOUT_HEADER,
	CHANGE_FORWARD_PARAMS,
	DATA_READY_TO_SEND,
	INIT_PVR
}AmsNotification;

class Notifier
{
public:
	Notifier(): observNum_(0){}
	void AddObserver(Observer *obsrv);
	void SendToObservers(unsigned short message);
	void SendToObservers(unsigned short tag, void* message);
	
private:
	Observer *ObservList_[10];
	int observNum_;

};

#endif

