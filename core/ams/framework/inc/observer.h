#ifndef OBSERVER_OBJECT_H
#define OBSERVER_OBJECT_H


class Observer
{
public:
	Observer(){}
	virtual void ProcessNotification(unsigned short );
	virtual void ProcessNotification(unsigned short, void* );
};


#endif

