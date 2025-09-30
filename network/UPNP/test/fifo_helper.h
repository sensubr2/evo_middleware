/*
 Copyright (c) NDS Limited 2010

 P R O P R I E T A R Y & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */


#ifndef FIFO_HELPER_H_
#define FIFO_HELPER_H_

#include "common_utils.h"
#include "pthread.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include <stdlib.h>
#ifndef WIN32_OLD
#include <unistd.h>
#endif
#include <string.h>

#include "upnp.h"
#include <signal.h>

#include "../test_init.h"
#include "common_utils.h"

/*UPNP Event to store in a fifo.*/
typedef struct _Upnp_FIFO_Event{
	Upnp_EventType EventType;
	void *Event;
	//void *cookie;
	struct _Upnp_FIFO_Event * Upnp_FIFO_Event_Next;
}Upnp_FIFO_Event;

typedef struct _Upnp_FIFO {
	Upnp_FIFO_Event *fifo_head;
	Upnp_FIFO_Event *fifo_tail;
	SYSTEMUTIL_THR_Mutex_t FIFOMutex;
}Upnp_FIFO;

 uint32_t process_fifo(Upnp_FIFO *fifo, Upnp_EventType ReqEventType, INOUT void *RetEvent, INOUT void *Cookie, int timeOut);
 uint32_t enqueue_UPNP_Event(Upnp_FIFO *fifo, Upnp_EventType EventType, const void *Event, const void *Cookie);
 void fillEventData(Upnp_FIFO_Event *fifoNode, Upnp_EventType EventType, const void *Event);
 void free_UPNP_fifo(Upnp_FIFO *fifo);
 //void emptyEventData(Upnp_FIFO_Event * Evt);
 void emptyEventData(Upnp_EventType EventType, void * Event);


#endif /* FIFO_HELPER_H_ */
