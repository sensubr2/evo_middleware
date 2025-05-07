#ifndef BARB_EVENT_PROCESSOR_H
#define BARB_EVENT_PROCESSOR_H




class BarbEP : public EventProcessor 
{
public:
	BarbEP();
	virtual void   ProcessEvent   (const char *descriptor);
	virtual void   ProcessNotification(unsigned short message);
	
private:
	
};

#endif