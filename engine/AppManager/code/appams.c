/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Booking Reminders
*  File Name           :  appams.c
*  Author              :  vinod
*  Originated          :
*
*  Description         :  Functions to deal with AMS feature
*                      :
******************************************************************************/


#include <string.h>
#if API >= 40
#include "xtvtypes.h"
#endif
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "hditype.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appams.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)   APPMGR_AMS_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif


#define ERROR_NONE					    (USHORT)(0)

static BOOLEAN iTV_AMS_ENABLE = FALSE;

static APPMGR_CALLBACK_FN  f_amsLogInteractveEvent = NULL;
static STATUS SignalAppUnloaded(USHORT errCode);

/* Flag for indicating whether the first top level HTML asset is pending for
   the current interactive application. This will be the case immediately
   after receiving a new start URL trigger. */


/* Flag for indicating whether an interactive application is currently running */
static BOOLEAN f_bAppRunning = FALSE;


/*******************************************************************************
 *
 *  Function Name : APPAMSRegisterCallback
 *
 *  Description   :
 *
 *
 *  Arguments     : callback - Callback function pointer for AMS logging
 *
 *
 *  Modifies      : f_amsLogInteractveEvent
 *
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPAMSRegisterCallback(APPMGR_CALLBACK_FN callback)
{
	STATUS status = OK;
    APPMGR_ENTRY_DBG(("APPAMSRegisterCallback"));
    if(callback == NULL)
    {
        APPMGR_DBG(("APPAMSRegisterCallback => callback function is NULL"));
    }
    f_amsLogInteractveEvent = callback;
    APPMGR_EXIT_DBG(("APPAMSRegisterCallback"));
	return status;
}

/*******************************************************************************
 *
 *  Function Name : APPMGRAMSLogAppTransitionData
 *
 *  Description   : Called by interactive engines to log application transition data.
 *
 *
 *  Arguments     : Data to be written.
 *
 *
 *  Modifies      : None.
 *
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPMGRAMSLogAppTransitionData(void *data)
{
	STATUS ret = FEATURE_NOT_SUPPORTED;
    APPMGR_ENTRY_DBG(("APPMGRAMSLogAppTransitionData"));
	if (f_amsLogInteractveEvent != NULL)
	{
		ret = f_amsLogInteractveEvent(APPMGR_CB_AMS_WRITE_APP_TRANSITION_LOG, data);
	}
    else
    {
        APPMGR_DBG(("APPMGRAMSLogAppTransitionData => callback function is NULL"));
    }
    APPMGR_DBG(("APPMGRAMSLogAppTransitionData returning status = %d", ret));
    APPMGR_EXIT_DBG(("APPMGRAMSLogAppTransitionData"));
	return ret;
}

/*******************************************************************************
 *
 *  Function Name : APPMGRAMSLogApplicationData
 *
 *  Description   : Called by interactive engines to log application data.
 *
 *
 *  Arguments     : Data to be written.
 *
 *
 *  Modifies      : None.
 *
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPMGRAMSLogApplicationData(void *data)
{
	STATUS ret = FEATURE_NOT_SUPPORTED;
    APPMGR_ENTRY_DBG(("APPMGRAMSLogApplicationData"));
	if (f_amsLogInteractveEvent != NULL)
	{
		ret = f_amsLogInteractveEvent(APPMGR_CB_AMS_WRITE_APPLICATION_LOG, data);
	}
    else
    {
        APPMGR_DBG(("APPMGRAMSLogApplicationData => callback function is NULL"));
    }
    APPMGR_DBG(("APPMGRAMSLogApplicationData returning status = %d", ret));
    APPMGR_EXIT_DBG(("APPMGRAMSLogApplicationData"));
	return ret;
}




/*****************************************************************************
*
* Function Name : APPAMS_SignalStartTrigger
* Description   : Signals that a new start URL trigger has been received. This
*                 event will be logged with the AMS engine.
*
* Arguments     : IN: bAttemptLoad - Flag that indicates whether an attempt to
*                                    load the application that is associated
*                                    with the trigger will be made.
*
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPAMS_SignalStartTrigger(BOOLEAN bAttemptLoad)
{
    STATUS rc;
    APPMGR_CB_LOGITVEVENT_DATA event;
    APPMGR_ENTRY_DBG(("APPAMS_SignalStartTrigger"));

    /* Setup a structure for logging the trigger event */
    memset(&event, 0, sizeof(APPMGR_CB_LOGITVEVENT_DATA));
    event.eventType = APPAMS_EVENT_APP_TRIGGER;

    rc = APPMGRAMSLogAppTransitionData(&event);
    APPMGR_DBG((" APPAMS_SignalStartTrigger => logging status = %d", rc));
    APPMGR_EXIT_DBG(("APPAMS_SignalStartTrigger"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APPAMS_SignalTopFrameLoaded
* Description   : Signals that a new top-level HTML page has been loaded for
*                 the current interactive application. If this immediately
*                 follows the signalling of a start URL trigger then an
*                 application loaded event will be logged with the AMS engine.
*
* Arguments     :
*
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPAMS_SignalApplicationStart(void)
{

    STATUS rc = OK;
	APPMGR_CB_LOGITVEVENT_DATA event;
    APPMGR_ENTRY_DBG(("APPAMS_SignalApplicationStart"));

	/* If we were already running a previous interactive application
	   then we need to signal an unloaded event for that application */
	if (f_bAppRunning)
	{
        APPMGR_DBG(("APPAMS_SignalApplicationStart => signalling unloading of previous application with errCode = %d", ERROR_NONE));
		SignalAppUnloaded(ERROR_NONE);
	}
	/* Otherwise flag that an interactive application is now running */
	else
	{
		f_bAppRunning = TRUE;
	}

	/* Setup a structure for logging the application loaded event */
	memset(&event, 0, sizeof(APPMGR_CB_LOGITVEVENT_DATA));
	event.eventType = APPAMS_EVENT_APP_LOADED;

	/* Log the event */
	rc = APPMGRAMSLogAppTransitionData(&event);

    APPMGR_DBG((" APPAMS_SignalApplicationStart => logging status = %d", rc));
    APPMGR_EXIT_DBG(("APPAMS_SignalApplicationStart"));
	return rc;
}

/*****************************************************************************
*
* Function Name : APPAMS_SignalShutdown
* Description   : Signals that the HTML Engine is about to shutdown. If an
*                 application is currently loaded then this will trigger the
*                 sending of an application unloaded event to the AMS engine.
*
* Arguments     : IN: errCode - The HTML Engine error code that is associated
*                               with the shutdown
* Modifies      : f_bAppRunning
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPAMS_SignalShutdown(USHORT errCode)
{
    STATUS rc = OK;
    APPMGR_ENTRY_DBG(("APPAMS_SignalShutdown"));

    /* An AMS application unloaded event should only be issued if a previous
       application loaded event was issued. Therefore don't log anything if we
       were not running an application. */
    if (f_bAppRunning)
    {
        /* Signal the unloaded event */
        APPMGR_DBG(("APPAMS_SignalShutdown => signalling unloading of current application with errCode = %d", errCode));
        rc = SignalAppUnloaded(errCode);

        /* Flag that the interactive application is no longer running */
        f_bAppRunning = FALSE;
    }
    else
    {
         APPMGR_DBG(("APPAMS_SignalShutdown => There were no previous applications"));
    }
    APPMGR_EXIT_DBG(("APPAMS_SignalShutdown"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APPAMS_SignalPrivateData
* Description   : Signals a request from the currently running interactive
*                 application to log private data.
*
* Arguments     : IN: data    - Pointer to private data to log
*                 IN: dataLen - Length of data provided
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPAMS_SignalPrivateData(UBYTE *data, USHORT dataLen)
{
    STATUS rc;
    APPMGR_CB_LOGITVEVENT_DATA event;
    APPMGR_ENTRY_DBG(("APPAMS_SignalPrivateData"));

    /* Setup a structure for logging the private data event */
    memset(&event, 0, sizeof(APPMGR_CB_LOGITVEVENT_DATA));

    event.eventType  = APPAMS_EVENT_APP_PRIVATE_DATA;
    event.data       = data;
    event.dataLength = dataLen;

    /* Log the event */
    rc = APPMGRAMSLogApplicationData(&event);
    APPMGR_DBG((" APPAMS_SignalPrivateData => logging status = %d", rc));
    APPMGR_EXIT_DBG(("APPAMS_SignalPrivateData"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APPAMS_SignalPrivateDataWithId
* Description   : Signals a request from the currently running interactive
*                 application to log private data.
*
* Arguments     : IN: appId   	 - the application id
*                 IN: providerId - the provider id
*      			: IN: data    	 - Pointer to private data to log
*                 IN: dataLen    - Length of data provided
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPAMS_SignalPrivateDataWithId(USHORT appId,USHORT providerId,UBYTE *data, USHORT dataLen)
{
    STATUS rc;
    APPMGR_CB_LOGITVEVENT_DATA event;
    APPMGR_ENTRY_DBG(("APPAMS_SignalPrivateDataWithId"));

    /* Setup a structure for logging the private data event */
    memset(&event, 0, sizeof(APPMGR_CB_LOGITVEVENT_DATA));

    event.appId			= appId;
    event.providerId	= providerId;
    event.eventType		= APPAMS_EVENT_APP_PRIVATE_DATA;
    event.data			= data;
    event.dataLength	= dataLen;

    /* Log the event */
    rc = APPMGRAMSLogApplicationData(&event);
    APPMGR_DBG((" APPAMS_SignalPrivateDataWithId => logging status = %d", rc));
    APPMGR_EXIT_DBG(("APPAMS_SignalPrivateDataWithId"));
    return rc;
}

/*****************************************************************************
*
* Function Name : SignalAppUnloaded
* Description   : Signals the unloading of the current application to the
*                 AMS engine
*
* Arguments     : IN: errCode - The error code that is associated
*                               with the unloading of the application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS SignalAppUnloaded(USHORT errCode)
{
    STATUS rc;
    APPMGR_CB_LOGITVEVENT_DATA event;
    UBYTE data[2];
    APPMGR_ENTRY_DBG(("SignalAppUnloaded"));

    /* Setup a structure for logging the application unloaded event */
    memset(&event, 0, sizeof(APPMGR_CB_LOGITVEVENT_DATA));

    data[0] = (UBYTE)(errCode >> 8);
    data[1] = (UBYTE)errCode;

    event.eventType  = APPAMS_EVENT_APP_UNLOADED;
    event.data       = data;
    event.dataLength = 2;

    /* Log the event */
    rc = APPMGRAMSLogAppTransitionData(&event);
    APPMGR_DBG((" SignalAppUnloaded => logging status = %d", rc));
    APPMGR_EXIT_DBG(("SignalAppUnloaded"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APPMGREnableTransitionLogging
*
* Description   : Signals the unloading of the current application to the
*                 AMS engine
*
* Arguments     : IN: errCode - The error code that is associated
*                               with the unloading of the application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPMGREnableTransitionLogging(BOOLEAN enabled)
{
    APPMGR_ENTRY_DBG(("APPMGREnableTransitionLogging"));
    APPMGR_DBG(("APPMGREnableTransitionLogging enabled = %d", enabled));
    iTV_AMS_ENABLE = enabled;
    APPMGR_EXIT_DBG(("APPMGREnableTransitionLogging"));
	return OK;
}

/*****************************************************************************
*
* Function Name : APPAMS_IsTransitionLoggingEnabled
*
* Description   : Signals the unloading of the current application to the
*                 AMS engine
*
* Arguments     : IN: errCode - The error code that is associated
*                               with the unloading of the application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS APPAMS_IsTransitionLoggingEnabled(BOOLEAN *enabled)
{
    APPMGR_ENTRY_DBG(("APPAMS_IsTransitionLoggingEnabled"));
    APPMGR_DBG(("APPAMS_IsTransitionLoggingEnabled enabled = %d", iTV_AMS_ENABLE));
    *enabled = iTV_AMS_ENABLE;
    APPMGR_EXIT_DBG(("APPAMS_IsTransitionLoggingEnabled"));
	return OK;
}

