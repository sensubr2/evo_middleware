/******************************************************************************
 *
 * rasp_smp.c -- Rasp High interface with SMP
 * 
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 
 ******************************************************************************/

#include <stdint.h>
#include <string.h>
#include <unistd.h>						/* size_t */
#include <stdbool.h>				    /* bool */
#include <pthread.h>					/* TODO: remove this when hack is removed */	
#include <stdio.h>						/* sprintf */
#include <string.h>						/* memset */

#include "rasp_mw.h"
#include "xporting.h"					/* create thread */
#include "Xmalloc.h"					/* mem alloc. and free */


//#include "CMA_types.h"
#include "IPC2.h"
#include "IPC_Codec.h"
	
#include "ITC.h"						/* TODO: remove this when hack is removed */
#include "NIP_types.h"
#include "iNIP_Sync.h"
#include "SMP_types.h"
#include "iSMP_DEVICE.h"			    /* TODO: Remove when ipc messages to ismp are sent from here */



/******************** TYPE DEFINITIONS ****************************************/


/*TODO: revise these params */
#define SMPSERVER_THREAD_PRIORITY				1
#define SMPSERVER_THREAD_STACK_SIZE				4096
#define SMPSERVER_QUEUE_SIZE					50

#define SMPSERVER_MAX_CLIENTS					10

#define NUM_INIT_STEPS							5

#define COMPONENT_NAME ((const char*)"RaspHigh")


static unsigned long thread_handle; /* handle of the ipc events handler	thread */

static IPC_COMPONENT_HANDLE rsph_ipc_handle; 
static IPC_COMPONENT_HANDLE nds_init_ipc_handle;
static IPC_COMPONENT_HANDLE ismp_ipc_handle;

static ITC_handle           rsph_itc_queue;

/*
	There are 5 steps to finish the init process.
	At each step, if the step has been successfully completed
	the array will be updated by 1 at the respective index step.
	If the array is full with 1s, a succeed init message will be 
	send to the rasp high.
*/
typedef enum
{
	RASP_MW_INIT = 0,
	HANDLER_THREAD,
	RUN_LEVEL_1,
	RUN_LEVEL_2,
	CONNECT_INTERFACES
}INIT_STEPS_INDEX;

static int      initStatusArray[NUM_INIT_STEPS];



/******************** LOCAL FUNCTION PROTOTYPES *******************************/


void IPCEventsHandlerThread(void* threadArgs);


static void *IPCMalloc(size_t size);

static void IPCFree (void *ptr);


static IPC_STATUS SetRunLevel(uint8_t *in_msg,
                              uint32_t in_msg_len,
                              uint8_t *out_msg,
                              uint32_t *out_msg_len,
                              IPC_CONNECTION_HANDLE *p_handle);


static IPC_STATUS NotifyOwnershipStatus(uint8_t *in_msg,
                                        uint32_t in_msg_len,
                                        IPC_CONNECTION_HANDLE *p_handle);

static int updateInitStatusArray(INIT_STEPS_INDEX index, int statusValue);


XSTATUS ConnectToNDSInit();


static void* ConnectInterfaces(void* arg);




/* IPC handlers */
IPC_SERVERMESSAGEHANDLER SMP_SERVER_HANDLERS_LIST[] =
{
    {NIP_ICONTROL_SET_RUN_LEVEL, SetRunLevel }
};


/* IPC DEVICE NOTIFY handlers */
IPC_CLIENTMESSAGEHANDLER SMP_SERVER_CALLBACK_LIST[] =
{
    { SMP_DEVICE_NOTIFY_OWNERSHIP_STATUS, NotifyOwnershipStatus},
};


/******************** GLOBAL FUNCTIONS ****************************************/


/******************************************************************************
 *
 * RaspMwInit -- 
 *
 * The Rasp High calls to this function at init time.
 * This function creates the thread which configures the IPC and which will
 * wait for messages during the record.
 * 
 * If this function manages all its stuff, it writes it in 
 * updateInitStatusArray.
 *
 * OUTPUTS
 *		returns				X_OK if successful,
 *							
 *	
 ******************************************************************************/
XSTATUS RaspMwInit()
{
	int i;
    XSTATUS    xStatus = X_OK;
	
	
	MwRaspPrint(RHI_DEBUG_MSG,0,
				    "RaspMwInit: SMP server init !");
    
	for(i = 0; i < NUM_INIT_STEPS ; i++)
	{
        initStatusArray[i] = 0;
	} 

    /* Create Thread */
	if (X_NDS_OS_CreateProcess (
                        "SMPSERVER IPC EVENTS LISTENER THREAD",
                        IPCEventsHandlerThread,
                        SMPSERVER_THREAD_PRIORITY,
                        SMPSERVER_THREAD_STACK_SIZE,
                        SMPSERVER_QUEUE_SIZE,
                        1, /* dummy size - queue will not be used */
                        &thread_handle) != X_NDS_OS_STATUS_OK)
	{
		xStatus = X_ERROR;

		MwRaspPrint(RHI_ERROR_MSG,0,
				    "RaspMwInit: Can't create SMP server thread !");
		
	}		
	else
	{
	/* update the init status array with the success value. */
	updateInitStatusArray(RASP_MW_INIT, 1);
	}
    return(xStatus);
}


/******************************************************************************
 *
 * IPCEventsHandlerThread -- 
 *
 * This is the thread which is created by the init function. It configures the 
 * IPC and listen for messages during recording.
 * 
 * If this function manages all its init stuff, it writes it in 
 * updateInitStatusArray.
 *
 * OUTPUTS
 *        none.
 *							
 *	
 ******************************************************************************/
void IPCEventsHandlerThread(void* args)
{
	
		
	IPC_STATUS			  ipc_stat = IPC_OK;
    IPC_INTERFACE_HANDLE  interface_handle;    /* handle to our interface - not actually used */

	
	MwRaspPrint(RHI_DEBUG_MSG,0,"IPCEventsHandlerThread is starting !");



    /* Init IPC */
    if((ipc_stat = IPC_Init(COMPONENT_NAME, &rsph_ipc_handle)) != IPC_OK)
    {
        MwRaspPrint(RHI_ERROR_MSG,0,
				    "IPCEventsHandlerThread: IPC initialization failed !");

		MwRaspNotify(0, INIT_FAILED);

		return;
    }
    else
	{ 
		/* Set IPC memory functions */ 
		if ((ipc_stat = IPC_SetMemoryFunctions(rsph_ipc_handle, IPCMalloc, IPCFree)) != IPC_OK)
		{
			 MwRaspPrint(RHI_ERROR_MSG,0,
						"IPCEventsHandlerThread: IPC memory functions setting failed !");

			MwRaspNotify(0, INIT_FAILED);

			return;
		}

		else
		{

			ipc_stat = IPC_RegisterInterface(rsph_ipc_handle, 
											 NIP_ICONTROL_INTERFACE_NAME,
											 1,
											 SMP_SERVER_HANDLERS_LIST,
											 IPC_ES_LOCAL,
											 &interface_handle);

			if (ipc_stat != IPC_OK)
			{

				MwRaspPrint(RHI_ERROR_MSG,0,
							"IPCEventsHandlerThread: IPC_RegisterInterface failed !");

				MwRaspNotify(0, INIT_FAILED);

				return;

			}

			else
			{

				if((ipc_stat = IPC_Prepare(rsph_ipc_handle, IPC_MULTITHREAD)) != IPC_OK)
				{
					
					MwRaspPrint(RHI_ERROR_MSG,0,
								"IPCEventsHandlerThread: IPC_Prepare failed !");

					MwRaspNotify(0, INIT_FAILED);

					return;							
				}

				else
				{

					if ((ipc_stat= ITC_CreateEventQueue(&rsph_itc_queue, rsph_ipc_handle)) != IPC_OK)
					{
        
						MwRaspPrint(RHI_ERROR_MSG,0,
									"IPCEventsHandlerThread: ITC_CreateEventQueue failed !");

						MwRaspNotify(0, INIT_FAILED);

						return;						
					}

					else
					{
						if(ConnectToNDSInit() != X_OK)
						{
							MwRaspPrint(RHI_ERROR_MSG,0,
									"IPCEventsHandlerThread: ConnectToNDSInit() failed !");

							MwRaspNotify(0, INIT_FAILED);

							return;
						}
						else
						{
							/* update the init status array with the success value. */
							updateInitStatusArray(HANDLER_THREAD, 1);
							
							IPC_ProcessQueueForever(rsph_ipc_handle);
						}
					}
				}
			}
		}
	}
}


/******************************************************************************
 *
 * ConnectToNDSInit -- 
 *
 * Called by the IPCEventsHandlerThread thread to connect to NDS init interface. 
 *
 * OUTPUTS
 *		returns				X_OK if successful,
 *							
 *	
 ******************************************************************************/

XSTATUS ConnectToNDSInit()
{
	
    IPC_STATUS ipc_stat;


	MwRaspPrint(RHI_DEBUG_MSG,0,"ConnectToNDSInit.");



	/* connect to NDSInit interface */
    ipc_stat = iSync_IPCConnect(rsph_ipc_handle, NIP_PROCESS_NAME, &nds_init_ipc_handle);

    if (ipc_stat != IPC_OK)
    {
		MwRaspPrint(RHI_ERROR_MSG,0,
				"ConnectToNDSInit: Cannot connect to NDS Init!");

		return(X_ERROR);

    }

	MwRaspPrint(RHI_DEBUG_MSG,0,"ConnectToNDSInit: Connected to NDS_Init Sync interface");


	/* Inform NDS-Init we are at the initialised stage */
	if (iSync_notifyRunLevel(nds_init_ipc_handle, NDS_ISYNCRUNLEVEL_INITIALISED) != NDSINITOK)
	{

		MwRaspPrint(RHI_ERROR_MSG,0,
				"ConnectToNDSInit: Failed to notify NDS Init that we are initialised!");

		return(X_ERROR);
	}
	
	MwRaspPrint(RHI_DEBUG_MSG,0,"ConnectToNDSInit: Notified NDS Init that we are initialized");

	return(X_OK);
}

/******************************************************************************
 *
 * NotifyOwnershipStatus -- 
 *
 * Callback function from which we get the answer to a request as 
 * request ownership. 
 *
 * OUTPUTS
 *		returns				IPC_OK if successful, failure otherwise.
 *							
 *	
 ******************************************************************************/
static IPC_STATUS NotifyOwnershipStatus(uint8_t *in_msg,
                                        uint32_t in_msg_len,
                                        IPC_CONNECTION_HANDLE *p_handle)
{

	IPC_STATUS   ipcStat = IPC_OK;
	
	MwRaspPrint(RHI_DEBUG_MSG,0,"NotifyOwnershipStatus");
	
	
    uint32_t qualifier;
    SMP_DEVICE_TYPE device_type;
    SMP_DEVICE_OWNERSHIP_STATUS owner_status;
    uint8_t total_num_devices; /* Number of devices requested or available */
    uint8_t num_devices_described;
    uint8_t num_parent_devices_requested;
    uint8_t device_id;
	uint8_t demux_id;
	

    /* read the params from the message */
	UB_Decode_uint32(&in_msg, &qualifier);
    UB_Decode_uint32(&in_msg, (uint32_t*)&owner_status);
    UB_Decode_uint32(&in_msg, (uint32_t*)&device_type);
    UB_Decode_uint8(&in_msg, &total_num_devices);
    UB_Decode_uint8(&in_msg, &num_devices_described);
	UB_Decode_uint8(&in_msg, &num_parent_devices_requested);
	/************** 
	   XDEBUG_ASSERT(num_parent_devices_requested == 1);
	********************/
    UB_Decode_uint8(&in_msg, &demux_id);
	
	if (num_devices_described != 1)
    {
		MwRaspPrint(RHI_ERROR_MSG,qualifier,"NotifyOwnershipStatus: number of described devices should be 1 (%u)!",
				num_devices_described);

		MwRaspReqOwnership (qualifier,-1, -1);

		ipcStat = IPC_NOT_OK;
	}
	else
	{
		UB_Decode_uint8(&in_msg, &device_id);
				
		if(device_type != SMP_DEVICE_DEMUX_RASP)
		{
			MwRaspPrint(RHI_ERROR_MSG,qualifier,"NotifyOwnershipStatus: wrong device type  (%u)!",
				device_type);

			MwRaspReqOwnership (qualifier, -1, -1);

			ipcStat = IPC_NOT_OK;
		}

		/* check if ownership granted or denied */
		else
		{
			if(owner_status == SMP_DEVICE_OWNERSHIP_GRANTED)
			{
				MwRaspPrint(RHI_DEBUG_MSG,qualifier,"NotifyOwnershipStatus: got ownership on the device :%u!",
				device_type);

				MwRaspReqOwnership (qualifier, DEVICE_DEMUX_RASP, device_id);
			}
			else
			{
				MwRaspPrint(RHI_ERROR_MSG,qualifier,"NotifyOwnershipStatus: Didn't get ownership on the device :%u!",
				device_type);

				MwRaspReqOwnership (qualifier, -1, -1);

				ipcStat = IPC_NOT_OK;

			}
		}
	}
		
    return(ipcStat);
}


/******************************************************************************
 *
 * SetRunLevel -- 
 *
 * Called at init time. It has been defined by the call IPC_RegisterInterface.
 *
 * OUTPUTS
 *		returns				IPC_OK if successful, failure otherwise.
 *							
 *	
 ******************************************************************************/

static IPC_STATUS SetRunLevel(uint8_t *in_msg,
                              uint32_t in_msg_len,
                              uint8_t *out_msg,
                              uint32_t *out_msg_len,
                              IPC_CONNECTION_HANDLE *p_handle)
{
	
	IPC_STATUS		ipcStat = IPC_OK;

	unsigned long	connect_thread;
    uint8_t			new_run_level;

	MwRaspPrint(RHI_DEBUG_MSG,0,"SetRunLevel.");
	
    UB_Decode_uint8(&in_msg, &new_run_level);

    switch (new_run_level)
    {
        case NDS_ICONTROLRUNLEVEL_CONNECT:

			MwRaspPrint(RHI_DEBUG_MSG,0,"SetRunLevel: Connecting to SMP interfaces.");
			
            if ((pthread_create(&connect_thread, NULL, ConnectInterfaces, NULL)) != 0)
            {
                pthread_detach(connect_thread);
            
				ipcStat = IPC_NOT_OK;

				MwRaspPrint(RHI_ERROR_MSG,0,
							"SetRunLevel: Can't create SMP server thread !");

				MwRaspNotify(0, INIT_FAILED);
    		}
			else
			{
				/* update the init status array with the success value. */
				updateInitStatusArray(RUN_LEVEL_1, 1);
			}
            break;

        case NDS_ICONTROLRUNLEVEL_ACTIVE:
			MwRaspPrint(RHI_DEBUG_MSG,0,"Activating.");
            /*
				Inform NDS-Init we are at the active stage.
				Since all our threads have already been created, and are
				waiting on messages we need do nothing here.
            */
            if (iSync_notifyRunLevel(nds_init_ipc_handle, NDS_ISYNCRUNLEVEL_ACTIVE) != NDSINITOK)
            {
				ipcStat = IPC_NOT_OK;

				MwRaspPrint(RHI_ERROR_MSG,0,
							"SetRunLevel: Error when notifying run level !");

				MwRaspNotify(0, INIT_FAILED);
			}
			else
			{
				/* update the init status array with the success value. */
				updateInitStatusArray(RUN_LEVEL_2, 1);
			}
            break;

        default:
			
			ipcStat = IPC_NOT_OK;

			MwRaspPrint(RHI_ERROR_MSG,0,
							"SetRunLevel: Unknown run level !");
			
            break;
    }

    return(ipcStat);
}


/******************************************************************************
 *
 * ConnectInterfaces -- 
 *
 * This thread is created in the function SetRunLevel when the message 
 * NDS_ICONTROLRUNLEVEL_CONNECT arrives.
 * This thread is necessary because of a bug in the iSMP device which enters in
 * deadlock when calling it from the same context.
 *
 * OUTPUTS
 *		none.
 *							
 *	
 ******************************************************************************/
static void* ConnectInterfaces(void* arg)
{
	
	MwRaspPrint(RHI_DEBUG_MSG,0,"ConnectInterfaces.");


    int8_t  url[IPC_MAX_URL_LEN];

    sprintf((char *)url,"ipc://%s/%s/%s","localhost", SMP_PROCESS_NAME, iSMP_DEVICE_INTERFACE_NAME);

    if (IPC_OK != IPC_Connect(rsph_ipc_handle,
                              (const char*)url,
                              1,
                              SMP_SERVER_CALLBACK_LIST,
                              &ismp_ipc_handle,
                              IPC_INDEFINITE_TIMEOUT))
    {
        MwRaspPrint(RHI_ERROR_MSG,0,"ConnectInterfaces: Failed to connect to iSMP_DEVICE interface!");

		MwRaspNotify(0, INIT_FAILED);		
    }
    else
    {
		MwRaspPrint(RHI_DEBUG_MSG,0,"ConnectInterfaces: Sending NDS_ISYNCRUNLEVEL_CONNECTED!");
		
        if (iSync_notifyRunLevel(nds_init_ipc_handle, NDS_ISYNCRUNLEVEL_CONNECTED) != NDSINITOK)
        {
            MwRaspPrint(RHI_ERROR_MSG,0,"ConnectInterfaces: Error when setting the run level");

			MwRaspNotify(0, INIT_FAILED);
		}
		else
		{
			/* update the init status array with the success value. */
			updateInitStatusArray(CONNECT_INTERFACES, 1);
		}
    }

    return NULL;
}

/******************************************************************************
 *
 * updateInitStatusArray -- 
 *
 * This function gets the status of the init at each step and when all the steps
 * succeed, it calls the notify function to the Rasp high to inform the init 
 * succeed.
 *
 * OUTPUTS
 *		return 1 if succeed.
 *							
 *	
 ******************************************************************************/
static int updateInitStatusArray(INIT_STEPS_INDEX index, int statusValue)
{
	int i;
	int countSteps = 0;
	
	if (initStatusArray[index] != 0 )
	{
		return(1);
	}
	initStatusArray[index] = statusValue;

	for(i = 0; i < NUM_INIT_STEPS; i++)
	{
		if (initStatusArray[i])
		{
			countSteps ++;
		}
	}
	if (countSteps == 5)
	{
		MwRaspNotify(0, INIT_SUCCEED);
	}

	return(1);
}
/******************************************************************************
 *
 * IPCMalloc -- 
 *
 * Memory allocation function sets for IPC. Use Xmalloc.
 *
 * OUTPUTS
 *		return       pointer on the allocated part of memory. 
 *							
 *	
 ******************************************************************************/
/* private malloc/free functions for use by IPC */
static void *IPCMalloc(size_t size)
{

	void *ptr;

    /* defined in Xmalloc.h */
	ptr = (void*)malloc (size);

    return (ptr);
    
}

/******************************************************************************
 *
 * IPCFree -- 
 *
 * Free an allocated part of memory. 
 *
 * OUTPUTS
 *		none. 
 *							
 *	
 ******************************************************************************/
static void IPCFree (void *ptr)
{

	/* defined in Xmalloc.h */
	free ((__malloc_ptr_t)ptr);

    return;
}


/******************************************************************************
 *
 * RaspMwGetDeviceOwnership -- 
 *
 * Called by the Rasp high to request ownership of a specific device (up to now
 * it's rasp device only).
 *
 * OUTPUTS
 *		X_OK  if succeed. Otherwise, call to the callback of the Rasp high
 *      to notify on the failure 
 *							
 *	
 ******************************************************************************/
XSTATUS RaspMwGetDeviceOwnership (XCONNECTION			connectionHandle,
								  int                   device,
								  XULONG                deviceId)
{
	
	SMP_DEVICE_TYPE deviceType;

	if(device != DEVICE_DEMUX_RASP)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceOwnership: unexpected device type: %u",
					device);

		MwRaspReqOwnership (connectionHandle, -1, -1);

	}
	else
	{
		deviceType = SMP_DEVICE_DEMUX_RASP;

		if (iSMP_DEVICE_RequestOwnership(&ismp_ipc_handle,
                                               (uint32_t)connectionHandle,
											   connectionHandle,
                                               1,
                                               deviceType) != SMP_OK)
		{
			MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceOwnership: iSMP_DEVICE_RequestOwnership failed");

			MwRaspReqOwnership (connectionHandle, -1, -1);

		}
	}
	

	return X_OK;
}

/******************************************************************************
 *
 * RaspMwReleaseDevice -- 
 *
 * Called by the Rasp high to release an ownership of a specific device (up to now
 * it's rasp device only).
 *
 * OUTPUTS
 *		X_OK  if succeed. 
 *      X_ERROR ,Otherwise. 
 *							
 *	
 ******************************************************************************/
XSTATUS RaspMwReleaseDevice (XCONNECTION                 connectionHandle,
							 int                         device,
							 XULONG                      deviceId)
{
	
	uint8_t   device_id;
	device_id = (uint8_t)deviceId;

	if(device != DEVICE_DEMUX_RASP)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwReleaseDevice: unexpected device type: %d",
					device);

		return(X_ERROR);	
	}
	else
	{		
		
		if(iSMP_DEVICE_ReleaseOwnership(&ismp_ipc_handle,
											(uint32_t)connectionHandle,
											1,
											&device_id) != SMP_OK)
		{
		
			MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwReleaseDevice: iSMP_DEVICE_ReleaseOwnership failed !");

			return(X_ERROR);
		}
		else
		{
			MwRaspPrint(RHI_DEBUG_MSG,connectionHandle,
				    "RaspMwReleaseDevice: iSMP_DEVICE_ReleaseOwnership succeeded !");

		}

	}

	return(X_OK);

}

/******************************************************************************
 *
 * RaspMwGetDeviceInfo -- 
 *
 * Called by the Rasp high to get details (name and/or id) of a specific device.
 *
 * OUTPUTS
 *      if succeed: 
 *			pDeviceId   -> the device ID
 *			pDeviceName -> the device name.
 *			X_OK.  
 *      X_ERROR ,Otherwise. 
 *							
 *	
 ******************************************************************************/
XSTATUS RaspMwGetDeviceInfo      (XCONNECTION			connectionHandle,
								  int                   device,
								  XULONG                *pdeviceId,
								  char                  *pdeviceName)
{
	
	uint8_t           demux_id;
	uint8_t           device_id;

	char              device_name[50];
	char			  strID[5];
	char              strName[10];  

	SMP_DEVICE_TYPE		device_type;	

	if(device == DEVICE_DEMUX_RASP)
	{
		device_type = SMP_DEVICE_DEMUX_RASP;
		strcpy(strName,"rasp");
	}

	else if(device == DEVICE_DEMUX_REMUX)
	{
		device_type = SMP_DEVICE_DEMUX_REMUX;
		strcpy(strName,"remux");
	}

	else
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceInfo: unexpected device type: %d",
					device);

		return(X_ERROR);
	}
	

	
	if(iSMP_DEVICE_ResolveID(&ismp_ipc_handle,
                                 connectionHandle,
                                 SMP_DEVICE_DEMUX,
                                 &demux_id) != SMP_OK)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceInfo: iSMP_DEVICE_ResolveID failed to get the demux ID !");
		return(X_ERROR);
	}

	if(iSMP_DEVICE_ResolveID(&ismp_ipc_handle,
                                 connectionHandle,
                                 device_type,
                                 &device_id) != SMP_OK)
	{
		MwRaspPrint(RHI_ERROR_MSG,connectionHandle,
				    "RaspMwGetDeviceInfo: iSMP_DEVICE_ResolveID failed to get the device(%u) ID !",device_id);
		return(X_ERROR);
	}

	*pdeviceId = device_id;

	strcpy(device_name,"/dev/nds/demux");
	sprintf(strID,"%d", demux_id);


	strcat(device_name,strID);

	strcat(device_name,strName);

	sprintf(strID,"%d", device_id);
	strcat(device_name,strID);


	strcpy(pdeviceName,device_name);
	
	MwRaspPrint(RHI_DEBUG_MSG,connectionHandle,
				"RaspMwGetDeviceInfo: XMW_CONN_GetDeviceInfo succeeded !");
	
	return(X_OK);
	
}
