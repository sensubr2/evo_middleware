/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_test_common_interface.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This function Test Common Interface Fuctions.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "device.h"
#include "hdifront.h"
#include "hdidemux.h"

/*General  Include */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "systemutil_xml.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "apiofs.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"

/* MDM External Includes */
#include "content_util.h"
/*lint -e760 */
#include "deviceman.h"
#include "x37_common.h"
#include "x37_client.h"
#include "x37_deviceman.h"
#include "sam.h"

/*lint +e760 */

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_log.h"
#include "mdm_mda_http.h"
#include "mdm_tnl_cm_client.h"

#include "mdm_test_internal.h"
#include "semaphore.h"

#undef USE_POSIX_CLOCK

static OS_EVENT * test_sem_mdm =NULL;

static uint32_t        g_event_status; /* event event */

uint32_t        g_listner_event_status; /* Listener event event */

extern OS_EVENT* g_mdm_cunit_sem;

extern void CoreDebug(const char *msg_str, ...);
extern void OSTimeDly(USHORT ticks);


/*------------------------------------------------------------------------
 *
 * common functions
 * -----------------------------------------------------------------------
 */




 /******************************************************************************
  *  Function Name : MDM_Get_Updated_Event
  *****************************************************************************/
  /*!
  *  \brief       To get the event received from MDM
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MDM_Get_Updated_Event(uint32_t * event_status)
{
    UBYTE err;

    OSSemPend(g_mdm_cunit_sem, OS_NO_TIMEOUT, &err);

    printf("\nGET UPDATE g_listner_event_status: 0x%X\n\n",g_listner_event_status);

    *event_status = g_event_status;
    g_event_status = 0;

    OSSemPost(g_mdm_cunit_sem);

}

 /******************************************************************************
  *  Function Name : MDM_Set_Updated_Event
  *****************************************************************************/
  /*!
  *  \brief       To set the event received from MDM,which can be used across functions.
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MDM_Set_Updated_Event(uint32_t event_status)
{
    UBYTE err;

    OSSemPend(g_mdm_cunit_sem, OS_NO_TIMEOUT, &err);

    printf("\nSET UPDATE g_listner_event_status: 0x%X\n\n",g_listner_event_status);

    g_event_status = event_status;

    OSSemPost(g_mdm_cunit_sem);

}


/******************************************************************************
*  Function Name : MDM_Get_listner_Event
*****************************************************************************/
/*!
*  \brief       To get the event received from MDM
*
*  \param[in]
*
*  \return
*****************************************************************************/
void MDM_Get_listner_Event(uint32_t * event_status)
{
    UBYTE err;

    OSSemPend(g_mdm_cunit_sem, OS_NO_TIMEOUT, &err);

    printf("\nGET LIST MDM_Get_listner_Event: g_listner_event_status: 0x%X\n\n",g_listner_event_status);

    *event_status = g_listner_event_status;
    g_listner_event_status = 0;
    printf("\nGET LIST MDM_Get_listner_Event: g_listner_event_status: 0x%X\n\n",g_listner_event_status);

    OSSemPost(g_mdm_cunit_sem);

}

 /******************************************************************************
  *  Function Name : MDM_Set_listner_Event
  *****************************************************************************/
  /*!
  *  \brief       To set the event received from MDM,which can be used across functions.
  *
  *  \param[in]
  *
  *  \return
  *****************************************************************************/
void MDM_Set_listner_Event(uint32_t event_status)
{
    UBYTE err;

    OSSemPend(g_mdm_cunit_sem, OS_NO_TIMEOUT, &err);

    g_listner_event_status = event_status;

    printf("\nSET LIST g_listner_event_status: 0x%X\n\n",g_listner_event_status);

    OSSemPost(g_mdm_cunit_sem);

}



/******************************************************************************
 *    Function Name : SEM_LOCK(1000);
 *****************************************************************************/
 /*!
 *    \brief         Pend on semaphore untill the event is recieved or timeout specified by the user.
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
API_MDM_STATUS SEM_LOCK(USHORT timeout_in_milliseconds)
{
    API_MDM_STATUS  return_status = API_MDM_STATUS_OK;
    USHORT          timeout = timeout_in_milliseconds / 10;
    UBYTE           err;

    CoreDebug("SEM_LOCK: Entered");
    if (NULL == test_sem_mdm)
    {
        printf("SEM_LOCK:OSSemCreate\n");
        test_sem_mdm = OSSemCreate(0);
    }
    if (0 == timeout) timeout = 1;
    CoreDebug("SEM_LOCK: Waiting for semaphore for %d ms", timeout_in_milliseconds);

    printf("SEM_LOCK:OSSemPend\n");
    OSSemPend(test_sem_mdm, timeout, &err);
    if ((UBYTE)-1 == err)
    {
        return_status = API_MDM_STATUS_NOT_OK;
    }
    //CoreDebug("SEM_LOCK: Exit with status: 0x%08x", return_status);

    return return_status;
}


/******************************************************************************
 *    Function Name : SEM_UNLOCK
 *****************************************************************************/
 /*!
 *    \brief        Post  for the semaphore pended.
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
void SEM_UNLOCK(void)
{
    //CoreDebug("SEM_UNLOCK: Entered");
    if (NULL == test_sem_mdm)
    {
//        printf("SEM_UNLOCK:OSSemCreate\n");
//        test_sem_mdm = OSSemCreate(0);
    }
    if (NULL != test_sem_mdm)
    {
        printf("SEM_UNLOCK:OSSemPost\n");
        OSSemPost(test_sem_mdm);

        test_sem_mdm = NULL;
    }

    //CoreDebug("SEM_UNLOCK: Exit");
}

/******************************************************************************
 *    Function Name : Test_MDM_Scenario_Listener
 *****************************************************************************/
 /*!
 *    \brief        Common listener for all the testcase
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
void Test_MDM_Scenario_Listener(uint32_t event)
{
    CoreDebug("Test_MDM_Scenario_Listener Event 0x%08X", event);

    switch (event)
    {
        case MDM_INT_EV_TOC_DOWNLOAD_COMPLETE:
        {
            MDM_Set_Updated_Event(event);
            SEM_UNLOCK();
        }
        break;

        case MDM_INT_EV_HOUSEKEEP_TOC_DOWNLOAD_COMPLETE:
        {
            MDM_Set_Updated_Event(event);
            SEM_UNLOCK();
        }
        break;

        case MDM_INT_EV_DELETE_TNL_CACHE:
        {
            MDM_Set_Updated_Event(event);
            SEM_UNLOCK();
        }
        break;

        default:
            CoreDebug("Invalid Handle Type From MDM" );
        break;
    }
}

