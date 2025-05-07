#ifndef _SSP_H
#define _SSP_H

/*********************************************************
* Rc for OpenTV
*********************************************************/
//#define SSP_SUCCEED	      	0
//#define SSP_FAILURE         1
//#define SSP_NOT_INITIALIZED 4
typedef enum SSP_SUCCESS{
	SSP_SUCCEED = 0,
	SSP_FAILURE,
	SSP_WRONG_PARAM, 
	SSP_QUEUE_FULL, 
	SSP_NOT_INITIALIZED
} SSPStatus;



#ifndef AMSTRAD
typedef void (*pvr_monitor_fct) (char* barb_msg);
#endif


/*********************************************************
* Functions 
*********************************************************/
SSPStatus  SSP_Init(unsigned char priority);
SSPStatus  SSP_Event(unsigned char source, short length, void *descriptor);

char *SSP_GetVersion();

void Barb_Init(char priority);
void pvr_barb_driver_register (pvr_monitor_fct report);

#endif  
