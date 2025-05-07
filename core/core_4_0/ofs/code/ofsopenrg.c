/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OFSOpenRG.c
*  Author              :    Sandesh S
*  Originated          :
*
*  Description         :    OFS write function
*
******************************************************************************/
/* ANSI includes */


/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apirtc.h"

#include "coredbg.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
#include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"

#ifndef CORE_OPEN_RG_DEACTIVATE_URL
#define OPEN_RG_DEACTIVATE_URL  "http://192.168.0.1/evolution?command=deactivate"
#else
#define OPEN_RG_DEACTIVATE_URL  CORE_OPEN_RG_DEACTIVATE_URL
#endif

#ifndef CORE_OPEN_RG_DEACTIVATION_TIME_OUT
#define OPEN_RG_TIME_OUT                (2500) /*in millisecs*/
#else
#define OPEN_RG_TIME_OUT				(CORE_OPEN_RG_DEACTIVATION_TIME_OUT) /* should be in millisecs */
#endif


/*Store the openRG callback status*/
typedef struct openRG_cb_status
{
    BOOLEAN validity; /*validity TRUE - indicates the status is valid */
    STATUS status;    /*status OK - indicates OFS open was successful */
}OPENRG_CB_STATUS;

/*Semaphore to pend until ofs result arrives*/
extern OS_EVENT *g_ofsopenrg_sem;

/*Maintain the openRG callback status*/
static OPENRG_CB_STATUS openRG_callback_status;


/*Local functions*/
static STATUS OFSOpenRGSetTimeoutProperty(ULONG timeout, OBJ_TAG object_tag);
static void OfsOpenRGCB(ULONG event,
                          void *payload,
                          UBYTE payload_size);
static void OfsSetStatus(STATUS status);
static void OfsSetStatusValidity(BOOLEAN validity);
static void OfsGetStatus(STATUS *status);
static void OfsGetStatusValidity(BOOLEAN *validity);


/****************************************************************************
 *
 *  Function Name : OfsDeactivateOpenRG
 *  Description   : This function deactivates openRG
 *
 *  Parameters   : None
 *  Changes       :
 *  Returns       : STATUS OK if successful
 *
 ******************************************************************************/
STATUS OfsDeactivateOpenRG (void)
{
    STATUS  status = NOT_OK;
    UBYTE   *url = (UBYTE*)OPEN_RG_DEACTIVATE_URL, *mode = (UBYTE*)"r", err = 0;
    OBJ_TAG object_tag = OFS_INVALID_OBJ_TAG ; /* All OFS object tags begin with 0xF5 */
    ULONG   timeout = OPEN_RG_TIME_OUT;
    BOOLEAN status_validity = FALSE;

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsDeactivateOpenRG",
            "Entry "));

    /* Reset the openRG result status and validity, before getting new ofs result */
    OfsSetStatus(NOT_OK);
    OfsSetStatusValidity(FALSE);

    do
    {
        /* register ofs client */
        status = OfsRegisterClient(OfsOpenRGCB);
        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "OfsDeactivateOpenRG",
                    "ERROR - OfsRegisterClient() failed!!! status=%d",status));
            break;
        }

        /* create ofs object tag */
        status = OFSCreateObjectTag(&object_tag, OfsOpenRGCB);
        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "OfsDeactivateOpenRG",
                    "ERROR - OFSCreateObjectTag() failed!!! status=%d",status));
            break;
        }

        /* set ofs ofs timeout property */
        status = OFSOpenRGSetTimeoutProperty(timeout, object_tag);
        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "OfsDeactivateOpenRG",
                    "ERROR - OFSOpenRGSetTimeoutProperty() status=%d",status));
            break;
        }

        /* open ofs object */
        status = OFSOpenObjectEx(url, mode, 0, object_tag, OfsOpenRGCB);
        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "OfsDeactivateOpenRG",
                    "ERROR - OFSOpenObjectEx() failed!!! status=%d",status));
            break;
        }

        /* pend on semaphore g_ofsopenrg_sem. OSSemPost is called in callback OfsOpenRGCB */
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "OfsDeactivateOpenRG",
                    "Pending for semaphore g_ofsopenrg_sem..."));

            /*Sem pend for ofs result*/
        OSSemPend(g_ofsopenrg_sem, OS_NO_TIMEOUT, &err);

    }while(0);

    /* close the ofs object */
    if(OFS_INVALID_OBJ_TAG != object_tag)
    {
        if (OK != (status = OFSClose(object_tag)))
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "OfsDeactivateOpenRG",
                    "ERROR - OFSClose()",status));
        }
    }

    /* fetch the openRG ofs result status */
    OfsGetStatusValidity(&status_validity);
    if(TRUE == status_validity)
    {
        OfsGetStatus(&status);
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "OfsDeactivateOpenRG",
                "status = %d (OK=%d, NOT_OK=%d)",status,OK,NOT_OK));
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsDeactivateOpenRG",
            "Exit status = %d",status));

    return status;
}


/****************************************************************************
 *
 *  Function Name : OFSOpenRGSetTimeoutProperty
 *  Description   : This function sets the timeout property of ofs
 *
 *  Parameters   : timeout - Timeout in millisecs
 *                      object_tag -Reference to the object
 *  Changes       :
 *  Returns       : STATUS OK if successful
 *
 ******************************************************************************/
static STATUS OFSOpenRGSetTimeoutProperty(ULONG timeout, OBJ_TAG object_tag)
{
    OFS_OBJ_PROPERTY obj_property;
    STATUS status = NOT_OK;

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OFSOpenRGSetTimeoutProperty",
            "Entry - object_tag=0x%X",object_tag));

    /* We are interested only in timeout property */
    obj_property.type = OFS_OBJECT_TIMEOUT;

    /* Set timeout here. OFSSetObjectProperty takes timeout value in millisecs. param timeout is in millisecs */
    obj_property.property.obj_timeout.timeout = timeout;

    status = OFSSetObjectProperty(object_tag, &obj_property);

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OFSOpenRGSetTimeoutProperty",
            "Exit status = %d",status));

    return status;
}


/****************************************************************************
 *
 *  Function Name : OfsOpenRGCB
 *  Description   : This function is a callback registered by openRG with ofs.
 *                      As of now, it is being used by OfsDeactivateOpenRG().
 *                      The call back shall post the semaphore which is pending in OfsDeactivateOpenRG()
 *
 *  Parameters   : event - event sent by ofs (EV_OFS_OBJECT_ACQUIRED /
 *                                 EV_OFS_OBJECT_NOT_ACQUIRED)
 *                      payload - ofs response payload
 *                      payload_size - size of payload structure, based on the event type
 *  Changes       : Sets openRG_callback_status.validity and openRG_callback_status.status
 *                        based on event
 *  Returns       : None
 *
 ******************************************************************************/
static void OfsOpenRGCB(ULONG event, void *payload, UBYTE payload_size)
{
    STATUS status = NOT_OK ;

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsOpenRGCB",
            "Entry - event = %d",event));

    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
        {
			/* EV_OFS_OBJECT_ACQUIRED event is received only in case of HTTP 200 OK */
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "OfsOpenRGCB",
                    "EV_OFS_OBJECT_ACQUIRED"));

            /* Set status to OK, as the ofs result was successful */
            status = OK;
            break;
        }

        case EV_OFS_OBJECT_NOT_ACQUIRED:
        {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "OfsOpenRGCB",
                    "EV_OFS_OBJECT_NOT_ACQUIRED"));

            /* Set status to NOT_OK, as the ofs result was a failure */
            status = NOT_OK;
            break;
        }

        default:
            /* unknown event, ignore - status will be NOT_OK */
            break;
    }

    /* Set status in openRG_callback_status */
    OfsSetStatus(status);
    /*Make the status valid to access*/
    OfsSetStatusValidity(TRUE);

    /* The intention is to call OSSemPost() in either of the following cases:
           1. When response arrives within the timeout set by OfsDeactivateOpenRG (OR)
           2. When response doesn't arrive within the timeout */
    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsOpenRGCB",
            "Posting the semaphore g_ofsopenrg_sem"));
    OSSemPost(g_ofsopenrg_sem);

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsOpenRGCB",
            "Exit"));
}


/****************************************************************************
 *
 *  Function Name : OfsSetStatus
 *  Description   : This function sets the openRG_callback_status.status to OK or NOT_OK
 *
 *  Parameters   : status - status value OK or NOT_OK
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void OfsSetStatus(STATUS status)
{
    openRG_callback_status.status = status;
    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsSetStatus",
            "openRG_callback_status.status=%d",openRG_callback_status.status));
}


/****************************************************************************
 *
 *  Function Name : OfsSetStatusValidity
 *  Description   : This function sets the openRG_callback_status.validity to TRUE or FALSE
 *
 *  Parameters   : validity - BOOLEAN value TRUE or FALSE
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void OfsSetStatusValidity(BOOLEAN validity)
{
    openRG_callback_status.validity = validity;
    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsSetStatusValidity",
            "openRG_callback_status.validity=%d",openRG_callback_status.validity));
}

/****************************************************************************
 *
 *  Function Name : OfsGetStatus
 *  Description   : This function gets the openRG_callback_status.status value
 *
 *  Out - param   : status - The returned status value OK or NOT_OK
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void OfsGetStatus(STATUS *status)
{
    *status = openRG_callback_status.status;
    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsGetStatus",
            "openRG_callback_status.status=%d",*status));
}


/****************************************************************************
 *
 *  Function Name : OfsGetStatusValidity
 *  Description   : This function fetches the openRG_callback_status.validity value
 *
 *  Out - param   : validity - The returned validity value TRUE or FALSE
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void OfsGetStatusValidity(BOOLEAN *validity)
{
    *validity = openRG_callback_status.validity;
    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "OfsGetStatusValidity",
            "openRG_callback_status.validity=%d",*validity));
}

