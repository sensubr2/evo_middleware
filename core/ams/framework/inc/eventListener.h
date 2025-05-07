#ifndef SSP_EVENT_LISTENER_H
#define SSP_EVENT_LISTENER_H

/*********************************************************
* Rc for OpenTV
*********************************************************/
#define SSP_SUCCEED	      	0
#define SSP_FAILURE         1
#define SSP_NOT_INITIALIZED 4

typedef int SSPStatus;

extern "C" {
	SSPStatus  SSP_Init (unsigned char priority);
	SSPStatus  SSP_Event(unsigned char source, short length, void *descriptor);
}
#endif
