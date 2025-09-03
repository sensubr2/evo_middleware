/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : Media Extender Navigator
 *  Task/Module Name    : Component Initialisation module
 *  File Name           : navigaotor_init.c
 *  Author              : Chandrashekar D kadlajji / T.Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This contains the implementation of the init methods of the
 *                              Navigator module.
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 */
/* ANSI includes */
#include <stdio.h>

/*General  Include */
/*#include "ucos.h"*/

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intramodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_port.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"

#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navt_port.h"
#include "navtools.h"
#include "navigator_ca.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726 */


/*! global variables*/

OS_EVENT *disc_sync_sem;

OS_EVENT *browse_sync_sem;

OS_EVENT *search_sync_sem;

/*CQ01461654*/
static NAVIGATOR_OPERATION_STATE f_navigator_state = NAV_STATE_INVALID;

/*!
 * function prototypes*/

NAV_API_STATUS Navigator_Init (void);

NAV_API_STATUS Navigator_UnInit(void);

/*!
 * extern functions*/

extern NAV_API_STATUS Navigator_TaskInit(void);

static void  NAV_DISCMGR_CreateSyncSem(void);

static void  NAV_BROWSEMGR_CreateSyncSem(void);

static void  NAV_SEARCHMGR_CreateSyncSem(void);

static NAV_BOOL g_navigator_init_flag = NAV_FALSE;


/*****************************************************************************
 *  Function Name : Navigator_Init
 ****************************************************************************/
/*!
 *  \brief     This function is used for the initialisation of the Navigator component.
 *               Navigator task, quees and semaphores are initialised here.
 *
 *  \param [in]       init_parmeters - input initial configuration parameters
 *
 *  \pre            Navigator component was not initialized.
 *
 *  \post           Navigator component is initialized and ready for use.
 *
 *****************************************************************************/
NAV_API_STATUS Navigator_Init (void)

{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("Navigator_Init");
    NAV_LOG_ENTRY();

    /*TODO : Init sequence of Navigator component needs to be updated*/
    if(NAV_FALSE == g_navigator_init_flag)
    {
        /*Create the discovery manager sync semaphore*/
        NAV_DISCMGR_CreateSyncSem();
        /*Create the browse manager sync semaphore*/
        NAV_BROWSEMGR_CreateSyncSem();
        /*Create the search manager sync semaphore*/
        NAV_SEARCHMGR_CreateSyncSem();

        /*Init the task and its settings */
        /* CQ1256712: Create a context for xml */
        if(NAV_STATUS_OK != NAV_XML_CreateContext())
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "NAV_XML_CreateContext failed"));
        }
        else
        {
            /*Init the task*/
            if(NAVT_STATUS_OK != NAVTOOLS_API_Init())
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"NAVTOOLS_API_Init failed"));
                (void)NAV_XML_ContextDestroy();
            }
            else if(NAV_STATUS_OK != Navigator_TaskInit())
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Navigator_TaskInit failed"));
                (void)NAV_XML_ContextDestroy();
            }
            else
            {/*Component is successfully initialized, update the init flag*/
             /* Initialising the CA module for device authentication */
                NAV_CA_InitUpnpCa();

                g_navigator_init_flag = NAV_TRUE;
                status = NAV_STATUS_OK;
            }
        }
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Navigator component initialized successfully[Status:%d]",status));
    }
    else
    {
        status = NAV_STATUS_OK;
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Navigator component is already initialized..."));
    }
    NAV_LOG_EXIT();

    return status;
}

/*****************************************************************************
 *  Function Name : Navigator_UnInit
 ****************************************************************************/
/*!
 *  \brief     This function is used for termination of navigator task.
 *
 *  \param [in]       init_parmeters - input initial configuration parameters
 *
 *  \pre            Navigator component was not initialized.
 *
 *  \post           Navigator component is initialized and ready for use.
 *
 *****************************************************************************/
NAV_API_STATUS Navigator_UnInit()
{

    /*delete the NAV semaphores */

    /*delete the NAV queue */

    /*delete the NAV task */

    (void)NAVTOOLS_API_UnInit();

    (void)NAV_CA_UnInitUpnpCa();

    (void)NAV_XML_ContextDestroy();

    return NAV_STATUS_OK;

}

/*****************************************************************************
 *  Function Name : NAV_DISCMGR_CreateSyncSem
 ****************************************************************************/
/*!
 *  \brief     This function is used for termination of navigator task.
 *
 *  \param [in]       init_parmeters - input initial configuration parameters
 *
 *  \pre            Navigator component was not initialized.
 *
 *  \post           Navigator component is initialized and ready for use.
 *
 *****************************************************************************/
static void  NAV_DISCMGR_CreateSyncSem(void)
{
    /*RC:better to start using all system util functions instead of os sem functions*/
    disc_sync_sem = OSSemCreate(1);
}

/*****************************************************************************
 *  Function Name : NAV_BROWSEMGR_CreateSyncSem
 ****************************************************************************/
/*!
 *  \brief     This function is used for termination of navigator task.
 *
 *  \param [in]       init_parmeters - input initial configuration parameters
 *
 *  \pre            Navigator component was not initialized.
 *
 *  \post           Navigator component is initialized and ready for use.
 *
 *****************************************************************************/
static void  NAV_BROWSEMGR_CreateSyncSem(void)
{
    browse_sync_sem = OSSemCreate(1);
}


/*****************************************************************************
 *  Function Name : NAV_SEARCHMGR_CreateSyncSem
 ****************************************************************************/
/*!
 *  \brief     This function is used for termination of navigator task.
 *
 *  \param [in]       init_parmeters - input initial configuration parameters
 *
 *  \pre            Navigator component was not initialized.
 *
 *  \post           Navigator component is initialized and ready for use.
 *
 *****************************************************************************/
static void  NAV_SEARCHMGR_CreateSyncSem(void)
{
    search_sync_sem = OSSemCreate(1);
}

/*****************************************************************************
 *  Function Name : NAV_IsNavigationAllowed
 ****************************************************************************/
/*!
 *  \brief     This function verifies whether low-level stack layers are initialized
 *             or not and then returns corresponding status value to the caller.
 *
 *             Ref: Caller uses this information and decides to either initiate
 *                  with Navigator Operations or stop initiation.
 *                  Possible Operations are:
 *                      Discovery, Browse, Search and Playlist Search
 *
 *  \param [in]  None
 *
 *  \return     NAV_TRUE:  Navigator Operations are allowed
 *              NAV_FALSE: Navigator Operations are not allowed
 *
 *****************************************************************************/
NAV_BOOL NAV_IsNavigationAllowed(void)
{/*CQ01461654*/
    return NAV_IsNavigatorRunning();
}

/*****************************************************************************
 *  Function Name : NAV_IsClientRegistered
 ****************************************************************************/
/*!
 *  \brief
 *
 *  \param [in]
 *
 *  \return
 *
 *
 *****************************************************************************/
NAV_BOOL NAV_IsClientRegistered(NAV_PARTIAL_DEVICE_INFO *pdevice_info)
{
    NAV_BOOL ret_status = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_IsClientRegistered");

    if(0 != pdevice_info->upnp_wrap_client_handle)
        ret_status = NAV_TRUE;
    else
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"ControlPoint is not registered"));

    return ret_status;
}

/*****************************************************************************
 *  Function Name : NAV_GetDiscoverySyncSemaphore
 ****************************************************************************/
/*!
 *  \brief
 *
 *  \param [in]
 *
 *  \return
 *
 *
 *****************************************************************************/
OS_EVENT * NAV_GetDiscoverySyncSemaphore(void)
{
    return disc_sync_sem;
}

/*****************************************************************************
 *  Function Name : NAV_GetBrowseActionSyncSemaphore
 ****************************************************************************/
/*!
 *  \brief
 *
 *  \param [in]
 *
 *  \return
 *
 *
 *****************************************************************************/
OS_EVENT * NAV_GetBrowseActionSyncSemaphore(void)
{
    return browse_sync_sem;
}

/*****************************************************************************
 *  Function Name : NAV_GetSearchActionSyncSemaphore
 ****************************************************************************/
/*!
 *  \brief
 *
 *  \param [in]
 *
 *  \return
 *
 *
 *****************************************************************************/
OS_EVENT * NAV_GetSearchActionSyncSemaphore(void)
{
    return search_sync_sem;
}


/*****************************************************************************
 *  Function Name : NAV_UpdateNavigatorState
 ****************************************************************************/
/*!
 *  \brief
 *
 *****************************************************************************/
void NAV_UpdateNavigatorState(NAVIGATOR_OPERATION_STATE new_state)
{/*CQ01461654*/
    NAV_LOG_DECLARE_FUNCTION("NAV_UpdateNavigatorState");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Updating Navigator state [From:%d to To:%d]",
                        f_navigator_state, new_state));

    f_navigator_state = new_state;
}

/*****************************************************************************
 *  Function Name : NAV_GetNavigatorState
 ****************************************************************************/
/*!
 *  \brief
 *
 *****************************************************************************/
NAVIGATOR_OPERATION_STATE NAV_GetNavigatorState(void)
{
    return f_navigator_state;
}

/*****************************************************************************
 *  Function Name : NAV_IsNavigatorRunning
 ****************************************************************************/
/*!
 *  \brief
 *
 *****************************************************************************/
NAV_BOOL NAV_IsNavigatorRunning(void)
{
    NAV_BOOL ret_val = NAV_FALSE;
    NAV_LOG_DECLARE_FUNCTION("NAV_IsNavigatorRunning");

    if(NAV_STATE_RUNNING == NAV_GetNavigatorState())
    {
        ret_val = NAV_TRUE;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Navigator Services are not configured [current state:%d]",
                         NAV_GetNavigatorState()));
    }
    return ret_val;
}

