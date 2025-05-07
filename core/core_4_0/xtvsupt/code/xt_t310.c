/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name         : XTV
 *  Task/Module Name: Crid Resolver
 *  File Name              : xt_t310.c
 *  Author                   : NDS
 *  Creation Date       :
 *
 *  Description         : Contains the definition of the XT-T310 interface.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.4  $$Author:   dharmendrap  $Aug13 2005 12:35:08  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <string.h>     /* memcpy, strlen, etc. */

/* General includes */
#include "type.h"
#include "xtvtypes.h"   /* common XTV types */
#include "ucos.h"       /* OS API's */

/* API includes */
#include "apitype.h"
#include "api_cmm.h"     /*Needed for crcommon.h"*/
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coretask.h"
#include "rtc.h"
#include "tv_core.h"
#include "xpush_types.h" /* Needed for crievent.h */
#include "cridres.h"
#include "crcommon.h"   /* Needed by crparser.h */
#include "crievent.h"   /* CRID interface events */
#include "crparser.h"   /* API's for checking CRID format */
#include "cridsrs.h"    /* Search Request store API */
#include "coredbg.h"

/* local constants, not macros */

/* local enumerations */

/* local structs / unions etc. */

/* local data created */

/* public function prototypes */
extern void ConvertXLocatorToDVB(const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref);

/* local function prototypes */

/* local macros */

/*
 * Definitions are in Xsignup.h, however currently including header files
 * causes compilation problems.
 */
#ifndef XSIGNUP_ILLEGAL_ROW
#define XSIGNUP_ILLEGAL_ROW (0)         /*illegal signup row*/
#endif

#ifndef XSIGNUP_ILLEGAL_ID
#define XSIGNUP_ILLEGAL_ID (0)          /*illegal signup id*/
#endif

/******************************************************************************
 * Public function definitions
 ******************************************************************************/


/*******************************************************************************
 * Following xt_t310 methods are implemented by XTV services
 *
 * Functions:
 *  PUBFUNC XSTATUS CRIDRES_CB_Initlized (_out_ XULONG *client_data_handle)
 *
 *  PUBFUNC XSTATUS CRIDRES_CB_ResultAvailable( _in _ XULONG client_data_handle,
 *                                              _in_ XCRIDRES_HANDLE handle )
 *
 *  PUBFUNC XSTATUS CRIDRES_CB_Query (  _in_ XULONG client_data_handle,
 *                                      _in_ XPUSH_CRID crid,
 *                                      _out_ XBOOL *is_stored )
 ******************************************************************************/


/*******************************************************************************
 *
 *  Function Name   : CRIDRES_Add
 *  Description     : add new crid to store
 *
 *  Parameters      : crid:crid to add
 *
 *  Changes         : N/A
 *
 *  Returns         : XSTATUS_OK if ok, otherwise an error
 *
 ******************************************************************************/
PUBFUNC XSTATUS CRIDRES_Add( _in_ XPUSH_CRID crid,
                                                            _in_  XCRID_HANDLE crid_handle )
{
    STATUS retVal = XSTATUS_ERROR; /* General return, used even for OS_STATUS API's */
    CRI_PL_ADD_CRID addCrid;
    CR_SEARCH_TYPE cridType = CR_NOT_SET;
    XULONG crid_id = 0;

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "ENTRY CRID %s",crid.buf));

    /* Check that the interface can accept new CRIDS */
    if (CridSRSactive() == TRUE)
    {
        /* Check for an invalid handle */
        if ((crid_handle.id == XSIGNUP_ILLEGAL_ID) ||
           (crid_handle.row == XSIGNUP_ILLEGAL_ROW))
        {
            return E_CRIDRES_HANDLE_UNAVAILABLE;
        }

        /* Check that the CRID format is supported.*/
        if (CridParserCheckCrid((XCHAR *)&crid.buf[0]) != CR_OK)
        {
            retVal = E_CRIDRES_WRONG_FORMAT;
        }
        else
        {
            /* Check that the CRID does not already exist. */
            if (CridSRSexist( &crid_handle ) == TRUE)
            {
                retVal = XSTATUS_OK;
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "CRID ALREADY EXISTS:string %s",crid.buf));
            }
            else
            {
                /* Check that there is  space to store a new request. */
                if (CridSRSsize() >= MAX_UNIQUE_CRID_IDS)
                {
                    retVal = E_CRIDRES_FATAL_ERROR;
                }
                else
                {
                   /*
                    * Post new CRID to CRID_interface to store. Assuming that the
                    * CRID interface will always be able to store the information.
                    * Any failures in attempting to post the message to the interface
                    * task will result in an indication that the list is full being
                    * past back to the calling routine. Duplicated CRID's are handled
                    * by the interface task, and are ignored.
                    */

                    /*
                    * Extract the type of CRID
                    */
                    cridType = CridParserGetCridType((XCHAR *)&crid.buf[0]);

                    if(CR_S_CRID == cridType || CR_P_CRID == cridType)
                    {
                        /*Get the series id from crid string as a long variable*/
                        if(CR_OK == CridParserGetCridid((XCHAR *)crid.buf, &crid_id))
                        {
                            if (crid_id != INVALID_CRID)
                            {
                                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "Crid_Id returned is : %d",crid_id));

                                /* Post Information to interface Task */
                                addCrid.cridHandle.id = crid_handle.id;
                                addCrid.cridHandle.row = crid_handle.row;
                                addCrid.crid_id = crid_id;
                                addCrid.cridType = cridType;

                                retVal = OSQEasyPost(&addCrid,sizeof(CRI_PL_ADD_CRID),
                                                        CRI_EV_QUEUE, OSGetTaskID(),
                                                        CRI_TASK, CRI_EV_ADD_CRID);
                                if (retVal != OS_NO_ERR)
                                {
                                   retVal = E_CRIDRES_LIST_IS_FULL;
                                }
                                else
                                {
                                    /* Information was successfuly sent to the interface task. */
                                    retVal = XSTATUS_OK;
                                }
                            }
                            else
                            {
                                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "INVALID Crid_Id returned is : %d  so NOT ADDED",crid_id));
                                retVal = XSTATUS_ERROR;
                            }
                        }
                    }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                    else if(CR_CSER_CRID == cridType)
                    {
                       /*Get the series id from crid string as a long variable*/
                       if(CR_OK == CridParserGetCeCridInfo((XCHAR *)crid.buf, &addCrid))
                       {
                            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "Crid_Id returned is : %d\n",crid_id));

                            /* Post Information to interface Task */
                            addCrid.cridHandle.id = crid_handle.id;
                            addCrid.cridHandle.row = crid_handle.row;
                            addCrid.cridType = cridType;

                            retVal = OSQEasyPost(&addCrid,sizeof(CRI_PL_ADD_CRID),
                                                    CRI_EV_QUEUE, OSGetTaskID(),
                                                    CRI_TASK, CRI_EV_ADD_CRID);
                            if (retVal != OS_NO_ERR)
                            {
                               CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "PRIME::CRIDRES_Add=>Failed to post the message\n"));
                               retVal = E_CRIDRES_LIST_IS_FULL;
                            }
                            else
                            {
                                /* Information was successfuly sent to the interface task. */
                                retVal = XSTATUS_OK;
                            }
                       }
							  else
							  {
								CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Add", "PRIME:: CRIDRES_Add=> Failed to parse crid string\n"));
							  }
                    }
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

                }
            }
        }
    }

    return retVal;
}

/*******************************************************************************
 *
 *  Function Name   : CRIDRES_Delete
 *  Description     : delete new crid from store
 *
 *  Parameters      : crid to add
 *
 *  Changes         : N/A
 *
 *  Returns         : XSTATUS_OK if ok, otherwise an error
 *
 ******************************************************************************/
PUBFUNC XSTATUS CRIDRES_Delete ( _in_ XCRID_HANDLE crid_handle )
{
    OS_STATUS osRetVal;
    XSTATUS retVal = XSTATUS_OK;
    CRI_PL_DELETE_CRID deleteCrid;

    /*
     * Check that the CRID to be deleted actual exist. If it exist then send
     * an indication that it should be deleted. Otherwise notify the caller
     * that the CRID does not exist.
     */
    if (CridSRSexist( &crid_handle ) == FALSE)
    {
        retVal = E_CRIDRES_NOT_IN_LIST;
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Delete", "NOT in LIST handle id [%d]  Row[%d]", crid_handle.id,crid_handle.row ));
    }
    else
    {

        /* Failures will be generated by the OS API. */
        deleteCrid.cridHandle.id = crid_handle.id;
        deleteCrid.cridHandle.row = crid_handle.row;

        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_Delete", "Deleting handle id [%d]  Row[%d]", crid_handle.id,crid_handle.row ));
        osRetVal = OSQEasyPost(&deleteCrid, sizeof(CRI_PL_DELETE_CRID),
                                CRI_EV_QUEUE,OSGetTaskID(), CRI_TASK,
                                CRI_EV_DELETE_CRID);

        /* Check that the message was successfully sent. */
        if (osRetVal != OS_NO_ERR)
        {
            retVal = E_CRIDRES_LIST_IS_FULL;
        }
    }
    return retVal;
}

/*******************************************************************************
 *
 *  Function Name   : CRIDRES_GetInfo
 *  Description     : get info connected to handle
 *
 *  Parameters      : handle to matching CRID information
 *                  : info to be returned
 *
 *  Changes         : N/A
 *
 *  Returns         : Matching CRID information
 *                  : XSTATUS_OK if ok, otherwise an error
 *
 ******************************************************************************/
PUBFUNC XSTATUS CRIDRES_GetInfo( _in_ XCRIDRES_HANDLE handle,
                                                                 _out_ XRESOLVE_INFO *info )
{
    if (CridSRSgetInfo( handle, info ) == NOT_OK)
    {
        return E_CRIDRES_HANDLE_UNAVAILABLE;
    }

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CRIDRES_GetInfo", "Handle: %u --> ucrid:%u", handle, info->result.ucrid_info.ucrid));
    return XSTATUS_OK;
}

/*******************************************************************************
 *
 *  Function Name   : CRIDRES_ReleaseHandle
 *  Description     : release handle
 *
 *  Parameters      : handle to released
 *
 *  Changes         : N/A
 *
 *  Returns         : XSTATUS_OK if ok, otherwise an error
 *
 ******************************************************************************/
PUBFUNC XSTATUS CRIDRES_ReleaseHandle (_in_ XCRIDRES_HANDLE handle )
{
    OS_STATUS osRetVal;
    CRI_PL_RELEASE_HNDL payload;

    payload.cridResultHndl = handle;


    osRetVal = OSQEasyPost(&payload, sizeof(CRI_PL_RELEASE_HNDL), CRI_EV_QUEUE,
                        OSGetTaskID(), CRI_TASK, CRI_EV_RELEASE_HNDL);

    /* Check that the message was successfully sent. */
    if (osRetVal != OS_NO_ERR)
    {
        return E_CRIDRES_LIST_IS_FULL;
    }

    return XSTATUS_OK;
}

/*******************************************************************************
 *
 *  Function Name   : CRIDRES_LocatorCancelled
 *  Description     : Reschedule search for a particular event for a specific
 *                  : CRID.
 *
 *  Parameters      : crid handle to match event against.
 *                  : event that should be looked for again.
 *
 *  Changes         : N/A
 *
 *  Returns         : XSTATUS_OK if ok, otherwise an error
 *
 ******************************************************************************/
PUBFUNC XSTATUS CRIDRES_LocatorCancelled ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,  _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime )
{
    CRI_PL_RELEASE_EVNT payload;
    OS_STATUS osRetVal = OS_NO_ERR;
    XSTATUS xstatus = XSTATUS_OK;
    DVB_EVENT_REF dvb_event_ref;

    /* Check for an invalid handle */
    if ((crid_handle.id == XSIGNUP_ILLEGAL_ID) ||
        (crid_handle.row == XSIGNUP_ILLEGAL_ROW))
    {
        xstatus = E_CRIDRES_HANDLE_UNAVAILABLE;
    }
    else if ((event == NULL) || (startTime == NULL))
    {
        xstatus = E_CRIDRES_WRONG_FORMAT;
    }
    else if (CridSRSexist( &crid_handle ) == FALSE)
    {
        /* Handle pass does not exist */
        xstatus = E_CRIDRES_HANDLE_UNAVAILABLE;
    }
    else
    {
        /* Copy across all relevant fields */
        payload.cridHandle.id = crid_handle.id;
        payload.cridHandle.row = crid_handle.row;
        payload.eventData.ucrid = ucrid;
        ConvertXLocatorToDVB(event,&dvb_event_ref);
        payload.eventData.service_id = dvb_event_ref.service_id;
        payload.eventData.event_id = dvb_event_ref.event_id;
        payload.eventData.original_network_id = dvb_event_ref.original_network_id;
        payload.eventData.transport_stream_id = dvb_event_ref.transport_stream_id;
        payload.eventData.start_time.time   = startTime->time;
        payload.eventData.start_time.milli  = startTime->milli;
        payload.eventData.duration          = 0; /* Don't have duration available here,
                                                    but it doesn't really matter */

        osRetVal = OSQEasyPost(&payload, sizeof(CRI_PL_RELEASE_EVNT), CRI_EV_QUEUE,
                                OSGetTaskID(), CRI_TASK, CRI_EV_RELEASE_EVNT);

        /* Check that the message was successfully sent. */
        if (osRetVal != OS_NO_ERR)
        {
            xstatus = E_CRIDRES_LIST_IS_FULL;
        }
    }

    return xstatus;
}


/*******************************************************************************
 *
 *  Function Name   : CRIDRES_LocatorDelete
 *  Description     : Dlete the event from Match Store to make CRID search enable to report the same event again to XTV
 *
 *  Parameters      : crid handle to match event against.
 *                  : event that should be looked for again.
 *
 *  Changes         : N/A
 *
 *  Returns         : XSTATUS_OK if ok, otherwise an error
 *
 ******************************************************************************/
PUBFUNC XSTATUS CRIDRES_LocatorDelete ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,  _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime )
{
    CRI_PL_RELEASE_EVNT payload;
    OS_STATUS osRetVal = OS_NO_ERR;
    XSTATUS xstatus = XSTATUS_OK;
    DVB_EVENT_REF dvb_event_ref = {0,};

    /* Check for an invalid handle */
    if ((crid_handle.id == XSIGNUP_ILLEGAL_ID) ||
        (crid_handle.row == XSIGNUP_ILLEGAL_ROW))
    {
        xstatus = E_CRIDRES_HANDLE_UNAVAILABLE;
    }
    else if ((event == NULL) || (startTime == NULL))
    {
        xstatus = E_CRIDRES_WRONG_FORMAT;
    }
    else if (CridSRSexist( &crid_handle ) == FALSE)
    {
        /* Handle pass does not exist */
        xstatus = E_CRIDRES_HANDLE_UNAVAILABLE;
    }
    else
    {
        /* Copy across all relevant fields */
        payload.cridHandle.id = crid_handle.id;
        payload.cridHandle.row = crid_handle.row;
        payload.eventData.ucrid = ucrid;
        ConvertXLocatorToDVB(event,&dvb_event_ref);
        payload.eventData.service_id = dvb_event_ref.service_id;
        payload.eventData.event_id = dvb_event_ref.event_id;
        payload.eventData.original_network_id = dvb_event_ref.original_network_id;
        payload.eventData.transport_stream_id = dvb_event_ref.transport_stream_id;
        payload.eventData.start_time.time   = startTime->time;
        payload.eventData.start_time.milli  = startTime->milli;
        payload.eventData.duration          = 0; /* Don't have duration available here,
                                                    but it doesn't really matter */

        osRetVal = OSQEasyPost(&payload, sizeof(CRI_PL_RELEASE_EVNT), CRI_EV_QUEUE,
                                OSGetTaskID(), CRI_TASK, CRI_EV_DELETE_EVNT);

        /* Check that the message was successfully sent. */
        if (osRetVal != OS_NO_ERR)
        {
            xstatus = E_CRIDRES_LIST_IS_FULL;
        }
    }

    return xstatus;
}

