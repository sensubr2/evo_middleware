#include <Framework\outBuffer.h>
#include <Framework\amsEvents.h>
#include <Live\liveEP.h>
#include <Config\config.h>
#include <Live\liveCompactor.h>
#include "ams.h"
#include "amsdebug.h"
#include "configParams.h"
#include "amsQueue.h"




#define STACK_SIZE      4096
#define MAX_QUEUE_SIZE  30
#define SYSTEM_EVENT    500

static opentv_pid_t gAmsPid = 0; 
char *_what_string = "@(#)" "AMS Engine 1.4.2.202 release library for Sky NZ";
Config *gConfig;
/*********************************************************
* npCallback
*********************************************************/
void npCallback(int client_id, NP_ITEM_ACTION *nt)
{
	int cond = SYSTEM_EVENT ;
	int arg1 = NP_PARAM;
	int arg2 = nt->name;

	AMS_Debug((" AMS: in npCallback NP_PARAM arrived name is %x\n", arg2 ));
	
	AMS_PutInQueue(cond, arg1, arg2);
}

/*********************************************************
* Insert system events to the queue
*********************************************************/
void InsertSystemEvent(char tag)
{
   int cond = SYSTEM_EVENT;
   int arg1 = tag;

   if (tag == LIVE_TIMERTICK){
	   cond = tag;;
	   arg1 = 0;
   }
  
   AMS_PutInQueue(cond, arg1, 0);
}

/******************************************************
* 
******************************************************/
unsigned char getStreamType(int sType)
{
	if (sType == 1) return 'V';
	if (sType == 2) return 'A';
	if (sType == 4) return 'D';

	return 0;
}

/******************************************************
* 
******************************************************/
char* BuildDescriptor(AMSEvent *ev)
{
	static unsigned char sDescriptor[20];
	unsigned long  pipeTag   = 0;
	unsigned char  length    = 0 ;
    ns_service_t service;

	OutBufferBe b(sDescriptor);
	AMS_Debug(("AMS: Event Condition = %d arg1 = %d arg2 = %d\n",ev->cond, ev->arg1, ev->arg2 ));
	switch(ev->cond){
		case 1:
		//	o_dvb_name_current_service_get_ids(&service);
			AMS_Debug(("AMS: onid = %d, tsid = %d, svcid = %d\n", service.onid, service.tsid, service.svcid ));
			b << (unsigned char)PROGRAM_OPEN << length << pipeTag
				<< service.onid  << (short)(ev->arg1) << (short)(ev->arg2);
			break;
		case 4:
			b << (unsigned char)STREAM_CLOSE << length << pipeTag
				<<  getStreamType(ev->arg1) << (long)(ev->arg2);
			break;
		case 5:
			b << (unsigned char)STREAM_OPEN << length << pipeTag
				<<  getStreamType(ev->arg1) << (long)(ev->arg2);
			break;
	    case LIVE_TIMERTICK:
			b << (unsigned char)LIVE_TIMERTICK;
			break;
		case 7:
			if (ev->arg1 == 1)
		       b << (unsigned char)STANDBY_IN << length << pipeTag << (char)(ev->arg1);
			if (ev->arg1 == 0)
				b << (unsigned char)STANDBY_OUT << length << pipeTag << (char)(ev->arg1);
			break;
		case SYSTEM_EVENT:
			b << (unsigned char)ev->arg1 << pipeTag << (long)ev->arg2;
			break;
			
	}
	
  return (char*)sDescriptor;
}

/******************************************************
* 
******************************************************/
void AMS_TaskHandler(void *v)
{
	Config  config;
	gConfig = &config;
//	Display display(gConfig);
//	LiveCompactor comp;
//	LiveEP live(&display, &comp);
	AMSEvent event;

	//NPRegisterNativeClient((int)CLIENT_ID, npCallback, IVGSSF, PANEL_ID_NP, MIN_DURATION_NP);	
   
  	while(1) {
		//user_queue_wait_data(&event);
		AMS_Debug(("AMS: out of the queue, event type = %x\n", event.cond));
	/*	if (event.cond == SYSTEM_EVENT)
		  gConfig->ProcessEvent(BuildDescriptor(&event));
		else
		  display.ProcessEvent(BuildDescriptor(&event));*/
	}
}

/******************************************************
* 
******************************************************/
int AMS_Init(unsigned char priority)
{
	//gAmsPid = system_process_create(AMS_TaskHandler, NULL, priority, STACK_SIZE, MAX_QUEUE_SIZE, sizeof(AMSEvent));
	AMS_Debug(("AMS ::AMS_Init g_pid = %x, Version = %s\n", gAmsPid, _what_string));
	if (gAmsPid) {
		return 0;
	}
	AMS_Debug(("AMS::AMS init return error gAmsPid = 0\n"));
    return 1;  
}

/******************************************************
* 
******************************************************/
void AMS_PutInQueue(int cond, int arg1, int arg2)
{
	AMSEvent event;
	event.cond = cond;
	event.arg1 = arg1;
	event.arg2 = arg2;

	if(o_date_get() < 0xFFFF)
        return; /* waiting to the Timer start */
	
//	if(system_queue_put_data(gAmsPid, sizeof(AMSEvent) , &event) != 0)
	AMS_Debug(( "AMS::AMS_Event. failed writing to queue\n"));
}
