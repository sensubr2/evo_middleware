
/*****************************************************************************
*  Copyright (c) 2017       : CISCO (CVTIPL)
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Module file
*  File Name           : mhc_module_all.c
*
*  Description         : All module interfaces are defined here
*
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdint.h>

/* CMCF/system includes */
#include <stdbool.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "xstd.h"
#include "memman_api.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_utils.h"
#include "sfm_api.h"

#define MHC_DIAG_ID                     (g_mhc_logging_id)


/******************************************************************************
 *  Function Name : MHC_MODULE_OpenAllModules
 *****************************************************************************/
 /*!
 *  \brief          This interface shall place a request to acquire and open
 *                  a module with the given parameters. It will return
 *                  a valid module handle on success.
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  pointer for the memory module. The module will be in
 *                  open state once acquired.
 *                  If the module is timed out, module information shall
 *                  be deleted from MHC and a notification shall be sent
 *                  to client via listener.
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_ACQUIRED" or
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT" events to the client
 *                  via listener.
 *
 *                  Note: Client should have a valid listener assigned before
 *                  making this call.
 *
 *  \param[in]      module_info - Pointer to a structure containing module
 *                  information through API.
 *  \param[in]      session_handle - Handle to a session given by MHC
 *  \param[in/out]  module_handle - Handle to a module given by MHC
 *                  on success.
 *  \param[in]      initial_flag - Initial flag to set MHC_MODULE_FLAG_INTERNAL for
 *                                  AC & RC.
 *  \param[in]      ac_version -  AC version which need to be stored in the module
 *                                structure(For other than RC & AC).
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_OpenAllModules (MHC_API_HANDLE          session_handle)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_REQUEST_ALL_MODULES  event_payload;

    MHC_LOG_FN_ENTRY("MHC_MODULE_OpenAllModules");

    event_payload.session_handle = session_handle;
    MHC_PostEventToMHC (
                        MHC_INT_EV_MODULE_REQUEST_ALL_MODULES,
                        &event_payload,
                        sizeof(MHC_PL_REQUEST_ALL_MODULES) );

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionOpenAllModules
 *****************************************************************************/
 /*!
  *  \brief          Place a request to collect all the modules for the given session_handle
 *
 *
 *  \param[in]      MHC_PL_REQUEST_ALL_MODULES payload with session_handle
 *
 *  \return         MHC_API_STATUS_OK if the request is success
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_ActionOpenAllModules (
                        const MHC_PL_REQUEST_ALL_MODULES * payload )
{

    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;
    MHC_API_TAG                request_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionOpenAllModules");


   do
   {
         /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( payload->session_handle,
                                                   MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        return_status = MHCP_RequestAllModules (
                                &request_handle,
                                SFM_API_REQUEST_HANDLE_INVALID,
                                session_info,
                                MHC_TABLE_ID,
                                NULL);  /*Callback is NULL - because MHC does not process any section; just pass that to client; */

        if(MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("Section Request got failed Session hdl: 0x%08X", payload->session_handle));
            break;
        }

        session_info->request_handle = request_handle;
   }while(FALSE);


    MHC_LOG_FN_EXITX(return_status);
    return (return_status);

}

/******************************************************************************
 *  Function Name : MHC_MODULE_SuspendModuleRequest
 *****************************************************************************/
 /*!
 *  \brief          Suspends module request of a given session.
 *
 *
 *  \param[in]      session_info - session whose modules are to
 *                  be suspended
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_SuspendModuleRequest (
                        MHC_INT_SESSION_INFO * session_info)
{
	MHC_API_STATUS return_status = MHC_API_STATUS_OK;

	MHC_LOG_FN_ENTRY("MHC_MODULE_SuspendModuleRequest");

	if (MHC_API_INVALID_HANDLE != session_info->request_handle)
	{
		return_status = MHCP_Section_CancelAquisition(
		session_info->request_handle,
		SFM_API_REQUEST_HANDLE_INVALID,
		session_info->info.media_connection);

		if (MHC_API_STATUS_OK != return_status)
		{
			MHC_LOG_ERROR(("MHCP_Section_CancelAquisition() failed for request_handle: %ld",
			session_info->request_handle));
			return_status = MHC_API_STATUS_NOT_OK;
		}
		else
		{
			session_info->request_handle = MHC_API_INVALID_HANDLE;
		}
	}

	return return_status;
}


