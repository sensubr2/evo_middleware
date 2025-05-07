/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Porting header file
*  File Name           : mhc_port.c
*  Author              : Ramesh Babu P
*  Originated          : 31/10/2008
*
*  Description         : All MHC porting related functions are added here
*                        So to port MHC to any middle ware this file
*                        and mhc_port.h have to be changed
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>

/* posix file operations */
#ifdef MHC_FS_POSIX_SUPPORTED
#include <unistd.h>
#include <fcntl.h>
#endif /* MHC_FS_POSIX_SUPPORTED */

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apimhc.h"

/* Intermodule includes */
#include "xtvfsapi.h"

#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif

#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "sfm_api.h"
#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_utils.h"
#include "mhcmwif.h"
#include "bfs.h"

#if defined(ENABLE_ANDROID_SUPPORT) 
#include <sys/stat.h>
#endif 

#define MHC_DIAG_ID     (g_mhc_logging_id)
#define XTVFS_EOF_SEEK 1

/******************************************************************************
###############################################################################
#                  Local Defines                                            #
###############################################################################
******************************************************************************/

#ifdef XTVFS_EOF_SEEK

 /* Workaround */
#define PADDING_BLOCK_SIZE 512

#endif /* XTVFS_EOF_SEEK */

#ifdef SAM_API_SUPPORT
#define MHC_SAM_CLIENT  1
#endif

/******************************************************************************
###############################################################################
#                  Local Global variables & functions                         #
###############################################################################
******************************************************************************/
/* MHC callback functions */
static MHCX_SECTION_CALLBACK        f_section_callback_fnc  = NULL;
static MHCX_MEDIA_CONNECTION_UPDATE f_media_connection_info = NULL;
static MHCX_PMT_UPDATE              f_pmt_update_info       = NULL;
static uint32_t                     f_mhc_port_module_cycle_multiplier = MHC_PORT_INTERNAL_DEFAULT_MODULE_CYCLE_MULTIPLIER;

/* Function prototypes */
static void MHCMW_Section_Callback_localMapping (
                                   ULONG                         request_handle,
                                   MHC_SECTION_COLLECTION_STATUS section_status,
                                   ULONG                         user_tag,
                                   void*                         section_data,
                                   USHORT                         secton_length);

static void MHCMW_Xconn_Callback_LocalMapping (
                                    XCONNECTION     xconnection,
                                    XCONNTYPE       xconn_type,
                                    XCONNSTATE      new_state);

static void MHCMW_Pmtupdate_Callback_LocalMapping (
                                    XCONNECTION     xconnection,
                                    XCONNTYPE       xconn_type,
                                    USHORT          pmt_data_length,
                                    UBYTE *         pmt_data,
                                    UBYTE           pmt_version );
static MHC_API_STATUS MHCMW_XconcTypeConversion (
                            XCONNTYPE                   xconn_type,
                            MHC_MEDIA_CONN_TYPE *   mediaconntype );

static void MHCMW_OpenFilter_Section_Callback (
                                   ULONG                         request_handle,
                                   MHC_SECTION_COLLECTION_STATUS section_status,
                                   ULONG                         user_tag,
                                   void*                         section_data,
                                   USHORT                         secton_length);
                                   
static void MHCP_Open_Filter_Notify_SectionAcquired (MHC_INT_OPEN_FILTER_SECTION_INFO   *section_acquire_data);

#ifdef SAM_API_SUPPORT
static XTVFSSTATUS convertToXtvFsStatus(SAM_STATUS sam_status);
#endif

/******************************************************************************
###############################################################################
#                Local Functions                                              #
###############################################################################
******************************************************************************/

/******************************************************************************
*  Function Name : MHCMW_XconcTypeConversion
*****************************************************************************/
/*!
*  \brief          The xconnection type specified by middleware is different in
*                  terms of record,playback and null consumer, this is
*                  internally converted to mhc xconnection/media connection type.
*
*  \param[in]      xconn_type    - The xconnection type specified by middleware
*  \param[out]     mediaconntype - The xconnection type compatible with mhc.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Gives xconnection type in terms of mhc.
*
*****************************************************************************/
static MHC_API_STATUS MHCMW_XconcTypeConversion (
                            XCONNTYPE                   xconn_type,
                            MHC_MEDIA_CONN_TYPE *   mediaconntype )
{
    USHORT  mw_status = NOT_OK;

    MHC_LOG_FN_ENTRY("MHCMW_XconcTypeConversion");

    switch(xconn_type)
     {
         case XCONNTYPE_LIVE_VIEWING:
                 *mediaconntype = MHC_MEDIA_CONN_TYPE_LIVE;
                 break;

         /* live pause and scheduld Record type is same for mhc. */
         case XCONNTYPE_LIVE_PAUSE_RECORD:
         case XCONNTYPE_SCHEDULED_RECORD:
                 *mediaconntype = MHC_MEDIA_CONN_TYPE_RECORD;
                 break;

         /* playback and vod playback type is same for mhc. */
         case XCONNTYPE_PLAYBACK:
         case XCONNTYPE_VOD_PLAYBACK:
                 *mediaconntype = MHC_MEDIA_CONN_TYPE_PLAYBACK;
                 break;

         case XCONNTYPE_NULL_CONSUMER:
                 *mediaconntype = MHC_MEDIA_CONN_TYPE_SI;
                 break;

         /* Incase of error type. */
         default:
                 *mediaconntype = MHC_MEDIA_CONN_TYPE_START;
                 break;
     }

     if( MHC_MEDIA_CONN_TYPE_START != *mediaconntype )
     {
        mw_status = OK;
     }

     MHC_LOG_FN_EXITX(mw_status);
     return (mw_status);
}

/******************************************************************************
*  Function Name : MHCMW_Pmtupdate_Callback_LocalMapping
*****************************************************************************/
/*!
*  \brief          This function is called when PMT notification is received.
*                  PMT callback from middleware is of different parameters than
*                  mhc has requested for.The mhc required parameters are
*                  internally mapped and the destination callback funtion
*                  of mhc is called from this function.
*
*  \param[in]      xconnection - xconnection from middleware for which pmt
*                                notification is received
*  \param[in]      xconn_type  - xconnection type specified by middleware
*  \param[in]      pmt_data_length - Length of PMT deta being received
*  \param[in]      pmt_data - PMT data
*  \param[in]      pmt_version - pmt version received by pmt notofication
*
*  \return         None.
*
*  \pre            MHC has provided this callback to middleware for
*                  pmt notification.
*
*  \post           MHCP will call the required mhc pmt function.
*
*****************************************************************************/
static void MHCMW_Pmtupdate_Callback_LocalMapping (
                    XCONNECTION     xconnection,
                    XCONNTYPE       xconn_type,
                    USHORT          pmt_data_length,
                    UBYTE *         pmt_data,
                    UBYTE           pmt_version )
{
    MHC_API_STATUS           mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_MEDIA_CONN_TYPE      mediaxconntype;
    STATUS                   mw_status = NOT_OK;
    UBYTE                    mhc_pmt_version;
    MHC_API_MEDIA_CONNECTION mhc_media_xcon;

    MHC_LOG_FN_ENTRY("MHCMW_Pmtupdate_Callback_LocalMapping");

    /* to avoid pclint warning */
    mhc_status = mhc_status;

    mhc_media_xcon  = (MHC_API_MEDIA_CONNECTION) xconnection;
    mw_status  = (uint16_t)MHCMW_XconcTypeConversion(xconn_type, &mediaxconntype);
    mhc_pmt_version = pmt_version;

    if ( OK == mw_status )
    {
        mhc_status = f_pmt_update_info (
                            mhc_media_xcon,
                            mediaxconntype,
                            pmt_data_length,
                            pmt_data,
                            mhc_pmt_version );
    }
    else
    {
        MHC_LOG_ERROR(("hMC=0x%08X type: %u pmt_version: %u return mw_status: 0x%08X",
                       xconnection,
                       xconn_type,
                       pmt_version,
                       mw_status));
    }

    MHC_LOG_PARAMS(("hMC=0x%08X type: %u pmt_version: %u return mhc_status: 0x%08X mw_status: 0x%08X",
                    xconnection,
                    xconn_type,
                    pmt_version,
                    mhc_status,
                    mw_status));

    MHC_LOG_FN_EXITV();
}


/* CQ: 1289984 */
/*
 * After Destroying/Freeing the X-Connection, whole Core_Connection struct. getting
 * reseted so, XCGetXconnType will fails. So, xconn_type wont comes proper to the
 * MHC. Also, currently MHC not using xconn_type. So, removed the check
 */
/******************************************************************************
*  Function Name : MHCMW_Xconn_Callback_LocalMapping
*****************************************************************************/
/*!
*  \brief          This function is called when ever there is a change in the
*                  media connection state change. The xconnection callback
*                  function provided from middleware is different from the MHC
*                  request,this function does the internal mapping fincluding
*                  xconnection type and xconnection state.
*                  Finally destination callback of mhc is called.
*
*  \param[in]      xconnection - xconnection from middleware for which pmt
*                                notification is received
*  \param[in]      xconn_type  - MHC doesnt use this field at all and
*                                this field is deprecated
*  \param[in]      new_state   - xconnection state for the xconnection state
*                                change.

*  \return         None.
*
*  \pre            MHC has provided this callback to middleware for
*                  xconnection type change notification.
*
*  \post           MHCP will call the required MHC function.
*
*****************************************************************************/
static void MHCMW_Xconn_Callback_LocalMapping(
                                    XCONNECTION     xconnection,
                                    XCONNTYPE       xconn_type,
                                    XCONNSTATE      new_state)
{
    MHC_API_STATUS           mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_MEDIA_CONN_TYPE  mediaxconntype = MHC_MEDIA_CONN_TYPE_LIVE;
    MHC_MEDIA_CONN_STATE mediaconnstate;
    MHC_API_MEDIA_CONNECTION mediaxconn;

    MHC_LOG_FN_ENTRY("MHCMW_Xconn_Callback_LocalMapping");

    /* to avoid pclint warning */
    mhc_status = mhc_status;
    xconn_type = xconn_type;

    mediaxconn = (MHC_API_MEDIA_CONNECTION)xconnection;

    switch(new_state)
    {
        case XCONN_STATE_CREATED:
        case XCONN_STATE_OPENED:
        case XCONN_STATE_PREPARED:
        case XCONN_STATE_RUNNING:
        case XCONN_STATE_SERVICE_START:
                mediaconnstate = MHC_MEDIA_CONN_STATE_OK;
                break;

        case XCONN_STATE_SERVICE_STOP:
        case XCONN_STATE_STOPPED:
        case XCONN_STATE_FREED:
        case XCONN_STATE_CLOSED:
                mediaconnstate = MHC_MEDIA_CONN_STATE_NOT_OK;
                break;

        /* Incase of error state. */
        default:
                mediaconnstate = MHC_MEDIA_CONN_STATE_START;
                break;
    }

    mhc_status = f_media_connection_info(
                    mediaxconn,
                    mediaxconntype,
                    mediaconnstate);

    MHC_LOG_INFO(("hMC=0x%08X state: %u return mhc_status: 0x%08X",
                  xconnection, new_state, mhc_status));

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
*  Function Name : MHCMW_Section_Callback_localMapping
*****************************************************************************/
/*!
*  \brief          This function is called by middleware when the section data
*                  is received. This function maps the middleware parameter to
*                  mhc parameter and calls the required destination function of
*                  mhc to process the section data.
*
*  \param[in]      request_handle - handle returned by middleware
*  \param[in]      section_status - status of section sepcified by middleware
*  \param[in]      user_tag       - module handle provided by middleware
*  \param[in]      section_data   - section data given by middleware
*  \param[in]      section_length - section length
*
*  \return         None.
*
*  \pre            MHC has provided this callback to middleware for
*                  section acquiring section data.
*
*  \post            MHCP will call the MHC required function.
*
*****************************************************************************/
	static void MHCMW_Section_Callback_localMapping (
					ULONG							request_handle,
					MHC_SECTION_COLLECTION_STATUS	section_status,
					ULONG							user_tag,
					void *							section_data,
					USHORT							section_length)
	{
		MHC_API_STATUS			 mhc_status = MHC_API_STATUS_NOT_OK;
		MHC_SECTION_STATE		 mhc_section_status;
		MHC_API_TAG 			 section_handle;
		MHC_PL_SECTION_ACQUIRE	 section_acquire_data;
	
		MHC_LOG_FN_ENTRY("MHCMW_Section_Callback_localMapping");
	
		/* to avoid pclint warning */
		mhc_status = mhc_status;
	
		if(NULL != (TAG)request_handle)
		{
			switch (section_status)
			{
				case MHC_SECTION_ACQUIRED:
	
                    section_handle = (MHC_API_TAG)section_data;
		#ifdef ENABLE_LP64_SUPPORT
                    section_acquire_data.section_handle = (void*)section_handle;
                        section_acquire_data.user_tag = (uintptr_t)user_tag;
		#else			
                    section_acquire_data.user_tag = (uint32_t)user_tag;
                    section_acquire_data.section_handle = (uint32_t)section_handle;
		#endif
	
                    /* Post event to MHC queue, as we cannot call SFM from callback. */
                    mhc_status = MHC_PostEventToMHC(
                                        MHC_INT_EV_SECTION_ACQUIRE,
                                        &section_acquire_data,
                                        sizeof(MHC_PL_SECTION_ACQUIRE));
	
                    break;
	
                case MHC_SECTION_VERSION_UNCHANGED:
                    mhc_section_status = MHC_SECTION_STATE_VERSION_UNCHANGED;
                    mhc_status = MHC_API_STATUS_OK;
                    break;
	
				default:
					mhc_section_status = MHC_SECTION_STATE_START;
					break;
			}
		}
		else
		{
			MHC_LOG_ERROR(("MHCMW_Section_Callback_localMapping() failed"));
		}
	
		MHC_LOG_FN_EXITV();
	}

/******************************************************************************
###############################################################################
#                 Functions                                                   #
###############################################################################
******************************************************************************/

/******************************************************************************
*  Function Name : MHCP_RegisterCallback
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to register the
*                  callback fnuctions with the middleware to get the required
*                  notification.
*                  Currently we have two types of registrations as:
*                  1. PMT notification: This should be used when there is a
*                     new pmt data or pmt update happens for the media
*                     connection.
*                  2. Media connection state: This shall be called when ever
*                     there is a change in the media connection state change.
*
*  \param[in]      register_info - Registeration information as per
*                    "MHC_REGISTER_INFO".
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                      MHC_API_STATUS_OK - Request executed successfully.
*                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Given callback shall be registered with the middleware.
*
****************************************************************************/
MHC_API_STATUS MHCP_RegisterCallback (
                    MHC_REGISTER_INFO register_info )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    STATUS          mw_status = NOT_OK;

    MHC_LOG_FN_ENTRY("MHCP_RegisterCallback");

    switch (register_info.type)
    {
        case MHC_CALLBACK_TYPE_PMT_UPDATE:
            f_pmt_update_info = register_info.callback.pmt_update;
            mw_status = MHC_RegisterPMTCallback(
                           (MHC_PMT_UPDATE)MHCMW_Pmtupdate_Callback_LocalMapping);
            break;

        case MHC_CALLBACK_TYPE_MEDIA_CONNECTION_UPDATE:
            f_media_connection_info = register_info.callback.media_connection_update;

            mw_status = MHC_RegisterXconnCallback(
                            MHCMW_Xconn_Callback_LocalMapping );
            break;

        default:
            break;
    }

    if (OK != mw_status)
    {
        MHC_LOG_FATAL(("MHC_RegisterXYZCallback (register_info) failed for type: %u mw_status: 0x%08X",
                       register_info.type,
                       mw_status));
        return_status = MHC_API_STATUS_NOT_OK;
    }
    else
    {
        MHC_LOG_INFO(("CORE_RegisterCallback(register_info) success for type: %u", register_info.type));
        return_status = MHC_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* CQ: 855001 */
/******************************************************************************
*  Function Name : MHCP_Section_RequestAcquisition
*****************************************************************************/
/*!
*  \brief          This function shall place a request to acquire the MHC
*                  section with the given parameter. Middleware shall filter
*                  the section based on the given pid, table_id, app_id,
*                  module_id and version number using given media connection.
*                  There is callback function that needs to be called by
*                  middleware on receipt of requested section data.
*                  Once the request is successfully registered, middleware shall
*                  return a valid request handle that will be used for further
*                  communications.
*                  This is a synchronous call.
*
*  \param[out]     request_handle   - Once the request is successfully register
*                  by middleware, it shall return a valid handle to MHC.
*                  This will be used by MHC for future communication.
*                  This shall be an unique handle to each request.
*  \param[in]      sfm_req_module_handle - This is module handle (user data) that
*                  shall be provided to the MHC through callback function.
*  \param[in]      session_info - Pointer to the MHC Internal session
*                        structure
*  \param[in]      module_info  - Pointer to the MHC Internal module
*                        structure
*  \param[in]      table_id       - Table ID of MHC, it is fixed to be 0x9E as
*                                   per MHC  specification.
*  \param[in]      version_number - Version number of the section that is
*                  requested. If the value of this parameter is
*                  "MHC_INVALID_SECTION_VERSION_NUMBER" then middleware is
*                  expected to get any version data.
*  \param[in]      section_callback_fnc - Callback function to be called by
*                  middleware on acquisition of requested section.
*  \param[in]      positive_version_number - Specific Module version need to request
*                       for the duplicate module request, if previous duplicate module
*                       request for monitoring.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be registered with the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_RequestAcquisition (
                    MHC_API_TAG *               request_handle,
                    MHC_API_HANDLE              sfm_req_module_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    MHC_INT_MODULE_INFO *       module_info,
                    UBYTE                       table_id,
                    UBYTE                       version_number,
                    MHCX_SECTION_CALLBACK       section_callback_fnc,
                    uint8_t                     positive_version_number)
{
    MHC_API_STATUS                 return_status = MHC_API_STATUS_NOT_OK;
    MHC_SECTION_ACQUISITION_PARAMS acquisition_params;
    ULONG                          mw_request_handle = 0;
    uint32_t                       mw_status = NOT_OK;


    MHC_LOG_FN_ENTRY("MHCP_Section_RequestAcquisition");
    MHC_LOG_PARAMS(("sfm_req_module_hdl: 0x%08X hMC=0x%08X pid: 0x%08X Tableid: 0x%08X \
                    AppID: 0x%08X module_id: 0x%08X version: %u",
                    sfm_req_module_handle,
                    session_info->info.media_connection,
                    session_info->info.app_pid,
                    table_id,
                    session_info->info.app_id,
                    module_info->info.module_id,
                    version_number));

    /* To avoid PCLint warning */
    module_info             = module_info;
    positive_version_number = positive_version_number;

    memset(&acquisition_params, 0, sizeof(MHC_SECTION_ACQUISITION_PARAMS));

   if((!MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER))||
           (0 == module_info->info.module_id))        
    {        
        acquisition_params.open_filter_mode = MHC_OPEN_FILTER_MODE_NONE;
    }
    else
    {        
        acquisition_params.open_filter_mode = MHC_OPEN_FILTER_MODE_ALL_MODULES_EXCEPT_MODULE_0;                
    }
    acquisition_params.user_tag             = sfm_req_module_handle;
    acquisition_params.xconnection          = session_info->info.media_connection;
    acquisition_params.pid                  = session_info->info.app_pid;
    acquisition_params.table_id             = table_id;
    acquisition_params.application_id       = session_info->info.app_id;
    acquisition_params.module_id            = module_info->info.module_id;
    acquisition_params.version_number       = version_number;
    f_section_callback_fnc                  = section_callback_fnc;
    acquisition_params.mhc_section_listener = MHCMW_Section_Callback_localMapping;

    mw_status = MHC_EnableModuleAcquisition (
                        &acquisition_params,
                        &mw_request_handle );

    if ((OK != mw_status) && (SFM_API_STATUS_INVALID_MC_HANDLE != mw_status))
    {
        MHC_LOG_FATAL(("Section Request Acquisition failed return status: 0x%08X sfm_req_module_handle: 0x%08X",
                       mw_status,
                       sfm_req_module_handle));

        MHCP_Assert("MHCP_Section_RequestAcquisition() -->"
                    "(return_status != MHC_API_STATUS_OK)");
    }
    else if (SFM_API_STATUS_INVALID_MC_HANDLE == mw_status)
    {
         return_status = MHC_API_INVALID_MEDIA_CONNECTION;
    }
    else
    {
        *request_handle = (MHC_API_TAG)mw_request_handle;
        return_status = MHC_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_RequestAllModules
*****************************************************************************/
/*!
*  \brief          This function shall place a request to acquire the MHC
*                  section with the given parameter. Middleware shall filter
*                  the section based on the given pid, table_id, app_id,
*                  using given media connection.
*                  Once the request is successfully registered, middleware shall
*                  return a valid request handle that will be used for further
*                  communications.
*                  This is a synchronous call.
*
*  \param[out]     request_handle   - Once the request is successfully register
*                  by middleware, it shall return a valid handle to MHC.
*                  This will be used by MHC for future communication.
*                  This shall be an unique handle to each request.
*  \param[in]      sfm_req_module_handle - This is module handle (user data) that
*                  shall be provided to the MHC through callback function.
*  \param[in]      session_info - Pointer to the MHC Internal session
*                        structure
*  \param[in]      table_id       - Table ID of MHC, it is fixed to be 0x9E as
*                                   per MHC  specification.
*  \param[in]      section_callback_fnc - Callback function to be called by
*                  middleware on acquisition of requested section.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be registered with the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_RequestAllModules (
                    MHC_API_TAG *               request_handle,
                    MHC_API_HANDLE              sfm_req_module_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    UBYTE                       table_id,
                    MHCX_SECTION_CALLBACK       section_callback_fnc)
{
    MHC_API_STATUS                 return_status = MHC_API_STATUS_NOT_OK;
    MHC_SECTION_ACQUISITION_PARAMS acquisition_params;
    ULONG                          mw_request_handle = 0;
    uint32_t                       mw_status = NOT_OK;

    MHC_LOG_FN_ENTRY("MHCP_RequestAllModules");
    MHC_LOG_PARAMS(("sfm_req_module_hdl: 0x%08X hMC=0x%08X pid: 0x%08X Tableid: 0x%08X \
                    AppID: 0x%08X",
                    sfm_req_module_handle,
                    session_info->info.media_connection,
                    session_info->info.app_pid,
                    table_id,
                    session_info->info.app_id));


    /* To avoid PCLint warning */
    section_callback_fnc = section_callback_fnc;

    memset(&acquisition_params, 0, sizeof(MHC_SECTION_ACQUISITION_PARAMS));

    acquisition_params.user_tag             = session_info->handle;
    acquisition_params.xconnection          = session_info->info.media_connection;
    acquisition_params.pid                  = session_info->info.app_pid;
    acquisition_params.table_id             = table_id;
    acquisition_params.application_id       = session_info->info.app_id;
    acquisition_params.module_id            = 0;
    acquisition_params.version_number       = MHC_INVALID_VERSION_NUMBER;
    acquisition_params.mhc_section_listener = MHCMW_OpenFilter_Section_Callback;
    acquisition_params.open_filter_mode = MHC_OPEN_FILTER_MODE_ALL_MODULES;

    mw_status = MHC_EnableModuleAcquisition (
                        &acquisition_params,
                        &mw_request_handle );


    if ((OK != mw_status) && (SFM_API_STATUS_INVALID_MC_HANDLE != mw_status))
    {
        MHC_LOG_FATAL(("Section Request Acquisition failed return status: 0x%08X sfm_req_module_handle: 0x%08X",
                       mw_status,
                       sfm_req_module_handle));

        MHCP_Assert("MHCP_Section_RequestAcquisition() -->"
                    "(return_status != MHC_API_STATUS_OK)");
    }
    else if (SFM_API_STATUS_INVALID_MC_HANDLE == mw_status)
    {
         return_status = MHC_API_INVALID_MEDIA_CONNECTION;
    }
    else
    {
        *request_handle = (MHC_API_TAG)mw_request_handle;
        return_status = MHC_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCMW_OpenFilter_Section_Callback
*****************************************************************************/
/*!
*  \brief          This function is called by middleware when the section data
*                  is received - for open filter functionality. 
*                  This function maps the middleware parameter to
*                  mhc parameter and calls the required destination function of
*                  mhc to process the section data.
*
*  \param[in]      request_handle - handle returned by middleware
*  \param[in]      section_status - status of section sepcified by middleware
*  \param[in]      user_tag       - module handle provided by middleware
*  \param[in]      section_data   - section data given by middleware
*  \param[in]      section_length - section length
*
*  \return         None.
*
*  \pre            MHC has provided this callback to middleware for
*                  section acquiring section data.
*
*  \post            MHCP will call the MHC required function.
*
*****************************************************************************/
static void MHCMW_OpenFilter_Section_Callback (
                                   ULONG                         request_handle,
                                   MHC_SECTION_COLLECTION_STATUS section_status,
                                   ULONG                         user_tag,
                                   void*                         section_data,
                                   USHORT                    section_length)
{
    MHC_INT_OPEN_FILTER_SECTION_INFO   section_acquire_data;

    MHC_LOG_FN_ENTRY("MHCMW_OpenFilter_Section_Callback");

    if(NULL != (TAG)request_handle)
    {
        switch (section_status)
        {
            case MHC_SECTION_ACQUIRED:
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
                section_acquire_data.user_tag = (uintptr_t)user_tag; /* session_handle */
                section_acquire_data.section_handle = (void *)section_data;
#else
                section_acquire_data.user_tag = (uint32_t)user_tag; /* session_handle */
                section_acquire_data.section_handle = (uint32_t)section_data;
#endif
                MHCP_Open_Filter_Notify_SectionAcquired(&section_acquire_data);
                break;

            case MHC_SECTION_VERSION_UNCHANGED: /* Should not reach here as this is open filtering*/
            default:
                break;
        }
    }
    else
    {
        MHCP_FreeSectionMemory((MHC_API_TAG )section_acquire_data.section_handle);
        MHC_LOG_ERROR(("MHCMW_OpenFilter_Section_Callback() failed"));
    }

    MHC_LOG_FN_EXITV();
}

static void MHCP_Open_Filter_Notify_SectionAcquired (MHC_INT_OPEN_FILTER_SECTION_INFO   *section_acquire_data)
{
    MHC_API_STATUS           mhc_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHCMW_OpenFilter_Section_Callback");

        /* Notify about section acquired with section_handle */
        if ((mhc_status = MHC_CLIENT_NotifyListener(
                MHC_API_HANDLE_TYPE_SECTION,
                section_acquire_data->user_tag, /* session_handle */
                MHC_API_EVENT_SECTION_ACQUIRED,
                (MHC_API_TAG )section_acquire_data->section_handle)) != MHC_API_STATUS_OK)
       {
            MHCP_FreeSectionMemory((MHC_API_TAG )section_acquire_data->section_handle);

           MHC_LOG_FATAL(("MHCP_Open_Filter_Notify_SectionAcquired(): MHC_CLIENT_NotifyListener() is failed with ret_status=%x", mhc_status ));
       }

    MHC_LOG_FN_EXITV();

}


/* CQ: 855001 */
/******************************************************************************
*  Function Name : MHCP_Section_CancelAquisition
*****************************************************************************/
/*!
*  \brief          This function shall cancel the previous section request made
*                  by MHC. It shall provide request handle, module handle and
*                  media connection to middleware to identify the particular
*                  request. Once the cancel request is successfully executed,
*                  middleware shall not make any calls to using callback
*                  function registered during the section request.
*                  This is a synchronous call.
*
*  \param[in]      request_handle   - This a unique request handle returned from
*                  middleware during section acquisition.
*  \param[in]      module_handle    - This is module handle (user data) that is
*                  provided by MHC.
*  \param[in]      media_connection - Media connection for which the section
*                  request was made.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be cancelled by the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_CancelAquisition (
                    MHC_API_TAG                  request_handle,
                    MHC_API_HANDLE               module_handle,
                    MHC_API_MEDIA_CONNECTION     media_connection)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    STATUS          mw_status = NOT_OK;


    /*
     * NOTE: module_handle parameter is not used presently,can be used
     *       later if required.
     */
    MHC_LOG_FN_ENTRY("MHCP_Section_CancelAquisition");

    MHC_LOG_PARAMS(("hMC=0x%08X request_handle: 0x%08X module_handle: 0x%08X",
                    media_connection,
                    request_handle,
                    module_handle));

    /* To Avoid PC Lint Warning */
    module_handle = module_handle;

    mw_status = MHC_DisableModuleAcquisition (
                    (XCONNECTION)media_connection,
                    (ULONG)request_handle);

    if (OK != mw_status)
    {
        MHC_LOG_FATAL(("Section Cancel Acquisition failed return status: 0x%08X mw_status: 0x%08X",
                       return_status,
                       mw_status));

        MHCP_Assert("MHCP_Section_CancelAquisition() -->"
                    "(return_status != MHC_API_STATUS_OK)");
    }
    else
    {
        return_status = MHC_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_FreeSectionMemory
*****************************************************************************/
/*!
*  \brief          This function shall free the memory held by the given section
*                  handle. This section is provided by the middleware via
*                  section acquired callback function (provided during section
*                  acquisition request).Upon this call middleware can free the
*                  section memory. This call is made by MHC to indicate that the
*                  section data is stored in the respective storage location
*                  and is no longer required by MHC.
*                  This is a synchronous call.
*
*  \param[in]      section_handle - This a unique section handle returned from
*                  middleware via section callback.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC has processed the section data.
*
*  \post           Middleware will free the memory held by the given section
*                  handle.
*
*****************************************************************************/
MHC_API_STATUS MHCP_FreeSectionMemory (
                    MHC_API_TAG section_handle )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHCP_FreeSectionMemory");
    MHC_LOG_PARAMS(("section_handle: 0x%08X", section_handle));

    if(NULL != section_handle)
    {
        MHC_FreeSectionMemory(section_handle);
        return_status = MHC_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}
/******************************************************************************
*  Function Name : MHCP_Assert
*****************************************************************************/
/*!
*  \brief          This function with will be used by MHC to assert when MHC
*                  reaches an expected and non-recoverable condition. It has
*                  variable parameter list (just like printf in c) to specify
*                  the reason for assert along with data (if any).
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall log/print the reason before killing
*                      or asserting the system.
*
*  \param[in]      reason - Pointer to format string specifying the reason
*                  followed by the data.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            Unexpected and non-recoverable error occurred in MHC.
*
*  \post           System (STB) should halt..
*
*****************************************************************************/
MHC_API_STATUS MHCP_Assert (char *reason, ...)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    char          error_buffer[256];
    va_list        argptr;

    MHC_LOG_FN_ENTRY("MHCP_Assert");

#ifdef MHC_ASSERT_ENABLED
    /* Error message */
    va_start(argptr, reason);
    vsprintf(error_buffer, reason, argptr);
    va_end(argptr);

    MHC_LOG_FATAL(("ASSERT REASON: %s",error_buffer));

    OSTimeDly(20);
    assert(0);
#endif

    /*Should return not_ok if assert fails.*/
    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}


/******************************************************************************
*  Function Name : MHCP_File_Open
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to open the file with the
*                  given name and size. This provides the type of storage based
*                  on which middleware can make call to respective component to
*                  open a file. On success it shall return a valid file_handle
*                  for future operation on this file.
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall take care of supporting all file based
*                      on storage type.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_name - Null terminating string containing file
*                  name to be opened.
*  \param[in]      file_size - Maximum size of a file.
*  \param[out]     file_handle - An unique handle to the opened file.
*                  This will set on success.
*  \param[in]      extra_data - Reserved for future.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Requested file shall be opened.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Open (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    UBYTE *                         file_name,
                    MHC_API_MODULE_SIZE             file_size,
                    MHC_API_TAG *                   handle,
                    MHC_API_TAG                     extra_data )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_XTV_SUPPORTED
    XI64           pfilesize;
#ifdef SAM_API_SUPPORT
    XLONG          fp_handle;
#else
    xtvfsFile      fp_handle;
#endif  /* SAM_API_SUPPORT */
    XTVFSSTATUS    xtffs_return_status;
#endif  /* MHC_FS_XTV_SUPPORTED */
#ifdef MHC_FS_BFS_SUPPORTED
    BFS_FILE       *bfs_fp_handle;
#endif  /* MHC_FS_BFS_SUPPORTED */
#ifdef MHC_FS_POSIX_SUPPORTED
    int posix_fp_handle;
#endif /* MHC_FS_POSIX_SUPPORTED */

    MHC_LOG_FN_ENTRY("MHCP_File_Open");

    MHC_LOG_INFO(("Open file %s of size msb: %u lsb: %u",
                  file_name, file_size.msb, file_size.lsb));

    /* To Avoid PC Lint Warning */
    extra_data  = extra_data;
    file_size   = file_size;

    /* Check for file type */
    switch (type)
    {
#ifdef MHC_FS_XTV_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
            XI64SetLong (
                &pfilesize,
                (XLONG)file_size.msb,
                (XULONG)file_size.lsb );

#ifdef SAM_API_SUPPORT
            xtffs_return_status = convertToXtvFsStatus(SAM_Open(
                            MHC_SAM_CLIENT,
                            (XCHAR*) file_name,
                            (XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | \
                            XFS_MODE_CREATE | XFS_MODE_TRUNCATE),
                            &pfilesize,
                            &fp_handle ));
#else
            xtffs_return_status = XTVFS_Open(
                            (char*) file_name,
                            (XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | \
                            XFS_MODE_CREATE | XFS_MODE_TRUNCATE),
                            &pfilesize,
                            &fp_handle );

#endif
            if( XTVFS_SUCCEED == xtffs_return_status )
            {
                *handle = (MHC_API_TAG)fp_handle;
                return_status = MHC_API_STATUS_OK;

                MHC_LOG_INFO(("Open file %s,File open returned handle=0x%08X ",
                              file_name, *handle));
            }
            else
            {
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_FATAL(("File Open failed return status 0x%08X", xtffs_return_status));
            }
        }
        break;
#endif  /* MHC_FS_XTV_SUPPORTED */
#ifdef MHC_FS_BFS_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {

            bfs_fp_handle = BFS_API_Open((char *) file_name,
                                READWRITE_WRITE_FROM_EOF);

            if(NULL != bfs_fp_handle)
            {
                *handle = (MHC_API_TAG)bfs_fp_handle;
                return_status = MHC_API_STATUS_OK;

                MHC_LOG_INFO(("Open file %s, BFS_API_Open returned  handle: 0x%08X",
                              file_name, *handle));
            }
            else
            {
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_FATAL(("BFS_API_Open failed for %s file, return handle: 0x%08X",
                               file_name,
                               bfs_fp_handle));

            }
        }
        break;
#endif  /* MHC_FS_BFS_SUPPORTED */
#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
			 posix_fp_handle = open(
                                (const char *)file_name,
                                (int)((uint32_t)O_RDWR | (uint32_t)O_CREAT),
                                ((S_IWUSR|S_IRUSR)|(S_IWGRP|S_IRGRP)));
            if(posix_fp_handle < 0)
            {
                MHC_LOG_FATAL(("open failed return status: %d",posix_fp_handle));
                return_status = MHC_API_STATUS_NOT_OK;
            }
            else
            {
                *handle = (MHC_API_TAG)posix_fp_handle;
                return_status = MHC_API_STATUS_OK;
            }
        }
        break;
#endif  /* MHC_FS_POSIX_SUPPORTED */
        default:
            MHC_LOG_FATAL(("Module storage type %u not supported", type));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_File_Close
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to close the opened the
*                  file with the given file handle. This will be called by MHC
*                  once all the data is written to the file.
*                  This is a synchronous call.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_handle - An unique handle to the opened file.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened.
*
*  \post           Requested file shall be closed.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Close (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_XTV_SUPPORTED
    XTVFSSTATUS    xtffs_return_status;
#endif /* MHC_FS_XTV_SUPPORTED */
#ifdef MHC_FS_BFS_SUPPORTED
    int            bfs_return_status;
#endif /* MHC_FS_BFS_SUPPORTED */
#ifdef MHC_FS_POSIX_SUPPORTED
    int            posix_return_status;
#endif /* MHC_FS_POSIX_SUPPORTED */

    MHC_LOG_FN_ENTRY("MHCP_File_Close");

    MHC_LOG_INFO(("Close file 0x%08X of type %u", handle, type));

    switch(type)
    {
#ifdef MHC_FS_XTV_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
#ifdef SAM_API_SUPPORT
            xtffs_return_status = convertToXtvFsStatus(SAM_Close(
                                    MHC_SAM_CLIENT,
                                    (xtvfsFile)handle));
#else
            xtffs_return_status = XTVFS_Close(
                                    (xtvfsFile)handle);
#endif
            if (XTVFS_SUCCEED == xtffs_return_status)
            {
                return_status = MHC_API_STATUS_OK;
                MHC_LOG_INFO(("closed file successfully"));
            }
            else
            {
                MHC_LOG_FATAL(("File close failed status 0x%08X", xtffs_return_status));
                return_status = MHC_API_STATUS_NOT_OK;
            }
        }
        break;
#endif /* MHC_FS_XTV_SUPPORTED */
#ifdef MHC_FS_BFS_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
            bfs_return_status = BFS_API_Close((BFS_FILE *)handle);
            if(OK == bfs_return_status)
            {
                return_status = MHC_API_STATUS_OK;
                MHC_LOG_INFO(("closed file successfully"));
            }
            else
            {
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_FATAL(("BFS_API_Close failed status 0x%08X", bfs_return_status));
            }
        }
        break;
#endif /* MHC_FS_BFS_SUPPORTED */
#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
            posix_return_status = close((int)handle);
            if(posix_return_status == 0)
            {
                return_status = MHC_API_STATUS_OK;
                MHC_LOG_INFO(("closed file successfully"));
            }
            else
            {
                MHC_LOG_FATAL(("BFS_API_Close failed status 0x%08X", posix_return_status));
                return_status = MHC_API_STATUS_NOT_OK;
            }
        }
        break;
#endif /* MHC_FS_POSIX_SUPPORTED */
        default:
            MHC_LOG_FATAL(("Module storage type %u not supported", type));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_File_Seek
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to seek with in the opened
*                  file at the required location. This is a synchronous call.
*
*                  Note:
*                  MHC shall take care not to seek beyond the file size
*                      specified during the open call.
*                  Offset shall always be from beginning of the file.
*
*  \param[in]     storage_type - Type of storage as per
*                 "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]     file_handle - An unique handle to the opened file.
*  \param[in]     offset - An offset within the file starting from the
*                 beginning of the file
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened..
*
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Seek (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle,
                    MHC_API_MODULE_SIZE             offset )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_XTV_SUPPORTED

#ifdef XTVFS_EOF_SEEK
/* Workaround */
    XI64        pfile_offset;
    XI64        pnewOffset;
    XI64        zero;
    ULONG       bytesToAllocate;
    XULONG      newOffsetLow;
    XLONG       newOffsetHigh;
    uint32_t    bytesToWrite = PADDING_BLOCK_SIZE;
    XTVFSSTATUS xtvfsStatus;
    UBYTE       padding[PADDING_BLOCK_SIZE];
#else
    XI64            file_offset;
    XI64            new_offset;
    XTVFSSTATUS     xtvfs_return_status;
#endif /* XTVFS_EOF_SEEK */
#endif /* MHC_FS_XTV_SUPPORTED */
#ifdef MHC_FS_BFS_SUPPORTED
    int             bfs_return_status;
#endif /* MHC_FS_BFS_SUPPORTED */
#ifdef MHC_FS_POSIX_SUPPORTED
    int             posix_return_status;
#endif /* MHC_FS_POSIX_SUPPORTED */

    MHC_LOG_FN_ENTRY("MHCP_File_Seek");

    MHC_LOG_INFO(("seek file 0x%08X of type %u offset.lsb %u offset.msb %u",
                  handle, type, offset.lsb, offset.msb));

    switch(type)
    {
#ifdef MHC_FS_XTV_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {

#ifdef XTVFS_EOF_SEEK

            XI64SetLong(&pfile_offset, 0,(XULONG)offset.lsb );

#ifdef SAM_API_SUPPORT
            xtvfsStatus = convertToXtvFsStatus(SAM_Seek(MHC_SAM_CLIENT,
                                        (xtvfsFile)handle,
                                        &pfile_offset,
                                        SAM_SEEK_MODE_SET,
                                        &pnewOffset));
#else
            xtvfsStatus = XTVFS_Seek((xtvfsFile)handle,
                                        &pfile_offset,
                                        XFS_SEEK_MODE_SET,
                                        &pnewOffset);
#endif
            /* There's a bug in XTVFS whereby a seek on a new file does not
             * return EOF,but the seek still fails. The giveaway is that the
             * new offset is not updated.*/
            if ((xtvfsStatus == XTVFS_SUCCEED) && (!XI64Equal(&pnewOffset,&pfile_offset)))
            {
                /* Force it to EOF */
                xtvfsStatus = XTVFS_E_EOF;
            }

            if (xtvfsStatus == XTVFS_SUCCEED)
            {
                return_status = MHC_API_STATUS_OK;
            }
            else if (xtvfsStatus == XTVFS_E_EOF)
            {
                /* Seek to EOF */
                XI64SetLong(&zero, 0,0u);
#ifdef SAM_API_SUPPORT
                if (convertToXtvFsStatus(SAM_Seek(MHC_SAM_CLIENT,
                                (XLONG)handle, &zero,
                                SAM_SEEK_MODE_END, &pnewOffset)) == XTVFS_SUCCEED)
#else
                if (XTVFS_Seek((xtvfsFile)handle, &zero,
                                XFS_SEEK_MODE_END, &pnewOffset) == XTVFS_SUCCEED)
#endif
                {
                    memset(padding, 0, sizeof(padding));
                    XI64GetLong(&pnewOffset, &newOffsetHigh, &newOffsetLow);
                    bytesToAllocate = offset.lsb - newOffsetLow;

                    /* allocate the missing bytes after EOF */
                    return_status = MHC_API_STATUS_OK;
                    while ((bytesToAllocate > 0) && (return_status == MHC_API_STATUS_OK))
                    {
                        if (bytesToAllocate < PADDING_BLOCK_SIZE)
                        {
                            bytesToWrite = bytesToAllocate;
                        }
                        return_status = MHCP_File_Write(
                                                    type,
                                                    handle,
                                                    padding,
                                                    bytesToWrite,
                                                    NULL);

                        bytesToAllocate -= bytesToWrite;
                    }
                }
            }
#else
            XI64SetLong(&file_offset, (XLONG)offset.msb, (XULONG)offset.lsb);

#ifdef SAM_API_SUPPORT
            xtvfs_return_status = convertToXtvFsStatus(SAM_Seek (MHC_SAM_CLIENT,
                                        (XLONG)handle,
                                        &file_offset,
                                        SAM_SEEK_MODE_SET,
                                        &new_offset ));
#else
            xtvfs_return_status = XTVFS_Seek (
                                        (xtvfsFile)handle,
                                        &file_offset,
                                        XFS_SEEK_MODE_SET,
                                        &new_offset );

#endif
            if (XTVFS_SUCCEED == xtvfs_return_status)
            {
                if(XI64Equal (&new_offset,&file_offset))
                {
                    return_status = MHC_API_STATUS_OK;
                }
            }
            if(return_status != MHC_API_STATUS_OK)
            {
                MHC_LOG_FATAL(("XTVFS File seek failed return_status 0x%08X", xtvfs_return_status));
            }
#endif /* XTVFS_EOF_SEEK */
        }
        break;
#endif /* MHC_FS_XTV_SUPPORTED */

#ifdef MHC_FS_BFS_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
           bfs_return_status = BFS_API_Seek(handle,
                                              offset.lsb,
                                              SEEK_FROM_FILE_BEGIN);
           if(OK == bfs_return_status)
           {
               return_status = MHC_API_STATUS_OK;
           }
           else
           {
               MHC_LOG_FATAL(("BFS File seek failed return_status 0x%08X", bfs_return_status));
           }

        }
        break;
#endif /* MHC_FS_BFS_SUPPORTED */

#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
           posix_return_status = (int)lseek(
                                    (int)handle,
                                    (off_t)offset.lsb,
                                    SEEK_SET);
           if(posix_return_status < 0)
           {
               MHC_LOG_FATAL(("POSIX File seek failed return_status 0x%08X", posix_return_status));
           }
           else
           {
               return_status = MHC_API_STATUS_OK;
           }

        }
        break;
#endif /* MHC_FS_POSIX_SUPPORTED */

        default:
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_FATAL(("Module storage type %u not supported", type));
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_File_Write
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to write the required
*                  data to the opened file. This is a synchronous call.
*
*                  Note:
*                  This call shall write the data from current position
*                      in the file.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_handle - An unique handle to the opened file.
*  \param[in]      buffer - Buffer containing the data to be written.
*  \param[in]      number_of_bytes - Number of bytes to be written.
*  \param[in]      extra_data - Reserved for future.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened.
*
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Write (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle,
                    uint8_t *                       buffer,
                    uint32_t                        number_of_bytes,
                    MHC_API_TAG                     extra_data )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
#if defined(MHC_FS_XTV_SUPPORTED) || defined(MHC_FS_BFS_SUPPORTED) || defined(MHC_FS_POSIX_SUPPORTED)
#ifdef SAM_API_SUPPORT
    SAM_STATUS  sam_status;
    long          num_bytes_written;
#else    
    int          num_bytes_written;
#endif  /* SAM_API_SUPPORT */
#endif

    MHC_LOG_FN_ENTRY("MHCP_File_Write");
    MHC_LOG_INFO(("Write file 0x%08X of type %u num of bytes %u",
                  handle,type,number_of_bytes));

    /* To Avoid PC Lint Warning */
    extra_data      = extra_data;

    switch(type)
    {
#ifdef MHC_FS_XTV_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
#ifdef SAM_API_SUPPORT
            sam_status = SAM_Write(
                                    MHC_SAM_CLIENT,
                                    (XLONG)handle,
                                    (XCHAR *) buffer,
                                    (int) number_of_bytes,
                                    (XLONG *) &num_bytes_written);
            if ((sam_status == SAM_OK) && (num_bytes_written != -1) && (num_bytes_written == (long)number_of_bytes))
            {
                return_status = MHC_API_STATUS_OK;
            }
            else
            {
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_FATAL(("Writing to file failed num_bytes_written: %u", num_bytes_written));
            }
#else
            num_bytes_written = XTVFS_Write(
                                    (xtvfsFile)handle,
                                    (char *) buffer,
                                    (int) number_of_bytes,
                                    (XTVFS_Trans) (-1));

            if (num_bytes_written != -1 && num_bytes_written == (int)number_of_bytes)
            {
                return_status = MHC_API_STATUS_OK;
            }
            else
            {
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_FATAL(("Writing to file failed num_bytes_written: %u", num_bytes_written));
            }
#endif
        }
        break;
#endif /* MHC_FS_XTV_SUPPORTED */
#ifdef MHC_FS_BFS_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
             num_bytes_written = BFS_API_Write((UBYTE *) buffer,
                                               (int)number_of_bytes,
                                               (BFS_FILE *)handle);
             if(num_bytes_written != 0 && num_bytes_written == (int)number_of_bytes)
             {
                 return_status = MHC_API_STATUS_OK;
             }
             else
             {
                 return_status = MHC_API_STATUS_NOT_OK;
                 MHC_LOG_FATAL(("Writing to file failed num_bytes_written: %u", num_bytes_written));
             }
        }
        break;
#endif /* MHC_FS_BFS_SUPPORTED */
#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
             num_bytes_written = (int)write(
                                    (int)handle,
                                    (UBYTE *) buffer,
                                    number_of_bytes);
             if(num_bytes_written != 0 && num_bytes_written == (int)number_of_bytes)
             {
                 return_status = MHC_API_STATUS_OK;
             }
             else
             {
                 return_status = MHC_API_STATUS_NOT_OK;
                 MHC_LOG_FATAL(("Writing to file failed num_bytes_written: %u", num_bytes_written));
             }
        }
        break;
#endif /* MHC_FS_POSIX_SUPPORTED */
        default:
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_FATAL(("Module storage type %u not supported", type));
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}


/* CQ2386339  */
/******************************************************************************
*  Function Name : MHCP_MODULE_ActionSectionAcquired
*****************************************************************************/
/*!
*  \brief          This function shall be called after receiving the section
*                  from SFM to process further and will call the
*                  registered callback to process the section acquired.
*
*  \param[in]      MHC_PL_SECTION_ACQUIRE * section_details
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre
*  \post           None.
*
*****************************************************************************/

MHC_API_STATUS MHCP_MODULE_ActionSectionAcquired (
                    MHC_PL_SECTION_ACQUIRE * section_details )
{

    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_TAG             mhc_request_handle;
    MHC_API_HANDLE          module_handle;
    MHC_SECTION_STATE       mhc_section_status;
    MHC_API_TAG             section_handle;
    UBYTE *                 mhc_section_data;
    uint16_t                bits_processed = 0;	
    USHORT                  section_len=0;

    MHC_LOG_FN_ENTRY("MHCP_MODULE_ActionSectionAcquired");

    mhc_section_status = MHC_SECTION_STATE_ACQUIRED;

    mhc_request_handle = (MHC_API_TAG)(section_details->user_tag);/* user_tag is the same as mhc_request_handle*/
    module_handle      = (MHC_API_HANDLE)(section_details->user_tag);
    section_handle     = (MHC_API_TAG)(section_details->section_handle);
    mhc_section_data   = (UBYTE *)(section_details->section_handle); /* section_handle is the same as section_data as data is already filled in by mw.*/

	
    /* Procesing section data to get section length */    
    bits_processed += (MHC_BITS_TABLE_ID  +
                           MHC_BITS_SECTION_SYNTAX_IND +
                           MHC_BITS_RESERVED_3 );

    section_len = MHC_RetrieveThreeNibblesFromData(mhc_section_data, &bits_processed);

    return_status = f_section_callback_fnc(
                            mhc_request_handle,
                            module_handle,
                            mhc_section_status,
                            section_handle,
                            mhc_section_data,
                            section_len);

    if (MHC_API_STATUS_OK != return_status)
    {
        MHC_LOG_WARN(("section call back failed"));
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/* This is temporary structure, till we have support from CMC-F */
#ifdef MHC_ADD_CLOCK_TIME_SUPPORT
uint32_t MHCP_ClockTimeGetMilliSeconds(void)
{
    return (OSTimeGet() * 10);
}
#endif


/* CQ: 855001 */
/******************************************************************************
 *  Function Name : MHCP_SetModuleTimer
 *****************************************************************************/
 /*!
 *   \brief         This function check the timeout value which need to be set.
 *                  If module timeout & section timeout is Zero, mhc wont set any
 *                  timeout.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the information of the module request
 *                        handle with which alarm handle as to set.
 *  \param[in]      session_flag - External Session flag used to check whether
 *                                 Open filter flag set/reset.
 *                                 Not used Currently for Evolution
 *
 *  \return
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SetModuleTimer (
                    MHC_INT_MODULE_INFO *   module_info,
                    uint32_t                session_flag)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    ULONG           time_out = 0;

    MHC_LOG_FN_ENTRY("MHCP_SetModuleTimer");

    /* To Avoid PC Lint Warning */
    session_flag = session_flag;

    do
    {
        /* ULive01139852 */
        /*
         * Sometimes for monitoring module MHC_MODULE_FLAG_ACQUIRED flag gets
         * reset result in timeout. Scenario as follows,
         *  1. When module get acquired, module flags set to the MHC_MODULE_FLAG_ACQUIRED
         *  2. Then after for Monitoring purpose MHC won't set any timer.
         *  3. If after version change of the module, when MHC gets sections
         *     MHC reset the flag MHC_MODULE_FLAG_ACQUIRED.
         *  4. While acquiring the module if MC loss/signal loss,
         *      MHC suspend the session with modules.
         *  5. When MHC get proper MC mhc resume the module, but before resume
         *     HE do one more update for that particular module, MHC get timeout.
         */
        if (!((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED)) ||
              (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
              (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
              (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC)) ||
              (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE))))
        {
            if (module_info->info.total_timeout_in_ms != 0)
            {
                time_out = (module_info->info.total_timeout_in_ms * f_mhc_port_module_cycle_multiplier) +
                           (module_info->info.section_timeout_in_ms * 3);
            }
            else
            {
                MHC_LOG_WARN(("Infinite timeout is set for module handle 0x%08X", module_info->handle));
                break;
            }

            /* set alarm for the given module*/
            if(MHC_API_STATUS_OK == MHC_SFM_SYSTEMALARM_set(
                                                    module_info,
                                                    time_out))
            {
                MHC_LOG_INFO(("Output: time_out: %u alram handle= 0x%08X",
                              time_out,
                              module_info->alarm_handle));
            }
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* CQ 1005497 */
/******************************************************************************
*  Function Name : MHCP_Section_RequestCancelSuccess
*****************************************************************************/
/*!
*  \brief          stub for evolution MW - (dummy function)
*
*  \param[in]      sfm_req - pointer to MHCP_SFM_REQUEST but no action required
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                   MHC_API_STATUS_OK - Request executed successfully.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_RequestCancelSuccess (void*  sfm_req)
{
    /*
     * In CMF-F, cancel request success should be implmented first.
     * Then this FUSION related function will be commen for both porting layers.
     */

    /* To Avoid PC Lint Warning */
    sfm_req = sfm_req;

    return MHC_API_STATUS_OK;
}

/******************************************************************************
 *  Function Name : MHCP_SFM_CreateSession
 *****************************************************************************/
 /*!
 *   \brief         stub for evolution MW - (dummy function)
 *                  This function creats SFM session.
 *
 *  \param[in]      media_connection
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SFM_CreateSession (uint32_t media_connection)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    static uint32_t sfm_session_handle = 1U;

    MHC_LOG_FN_ENTRY("MHCP_SFM_CreateSession");

    /*
     * In case of evolution, there is no valid sfm session. But to keep
     * compatibility the relevant field need to be maintained with
     * unique data aprt from zero
     */

    /* set MHC to remind this handle & MC */
    return_status =  MHC_SFM_SetSFMSessionHandle(
                        media_connection,
                        sfm_session_handle);

    /* increament every time to generate unique value */
    ++sfm_session_handle;

    /* handle invalid value while wrap around happens */
    if ( MHC_API_INVALID_HANDLE == sfm_session_handle )
    {
        sfm_session_handle = 1U;
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}


/******************************************************************************
 *  Function Name : MHCP_SFM_DestroySession
 *****************************************************************************/
 /*!
 *   \brief         For Evolution MW - (dummy function)
 *                  This function destroys SFM session.
 *
 *                  For Evolution, there is no SFM session to delete.
 *                  Just it need to reset its own reference.
 *
 *  \param[in]      sfm_session_handle - handle to the sfm session
 *                              that needs to be deleted
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SFM_DestroySession (uint32_t sfm_session_handle)
{
    MHC_PL_SESSION_SFM_DESTROYED   payload;
    MHC_API_STATUS                 return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHCP_SFM_DestroySession");

    /*
     * In Evolution no SFM session concept and nothing to delete
     * But, the only action item here is to destroy MHC itnernal
     * SFM session object. Do it here it self.
     */
    payload.sfm_session_handle = sfm_session_handle;

    return_status = MHC_SFM_SessionDestroyedSuccess(&payload);

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/** @link MHCP_SetModuleCycleMultiplier() MHCP_SetModuleCycleMultiplier() @endlink */
void MHCP_SetModuleCycleMultiplier(uint32_t module_cycle_multiplier)
{
    MHC_LOG_FN_ENTRY("MHCP_SetModuleCycleMultiplier");

    MHC_LOG_INFO(("Module cycle multiplier: %u", module_cycle_multiplier));
    f_mhc_port_module_cycle_multiplier = module_cycle_multiplier;

    MHC_LOG_FN_EXITV();
}

/** @link MHCP_IsMediaConnectionValid() MHCP_IsMediaConnectionValid() @endlink */
bool MHCP_IsMediaConnectionValid(MHC_API_MEDIA_CONNECTION h_mc)
{
    h_mc = h_mc;

    /*
     * MHC requests will be made by client only when a
     * valid media connection is available. So, no need to check for validity.
     */
    return true;
}

/******************************************************************************
 *  Function Name : MHC_API_Free_Section_Memory
 *****************************************************************************/
 /*!
 *  \brief          This interface will free the section memory passed to the open_filter clients
 *
 *
 *  \param[in]      section_data - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_INVALID_PARAMETER - invalid parameter
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *
 *  \post           The given memory will be freed 
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_FreeSectionMemory (
                      MHC_API_TAG section_data )

{
    MHC_API_STATUS         return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_API_Free_Section_Memory");

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!section_data)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Null parameter"));
            break;
        }

        return_status = MHCP_FreeSectionMemory ( section_data);

    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

#ifdef SAM_API_SUPPORT
static XTVFSSTATUS convertToXtvFsStatus(SAM_STATUS sam_status)
{
    switch(sam_status)
    {
        case SAM_OK:                    return XTVFS_SUCCEED; break;
        case SAM_INVALID_PARAMETERS:    return XTVFS_E_ARGUMENT; break;
        case SAM_INVALID_HANDLE:        return XTVFS_E_HANDLE; break;
        case SAM_BOF:                   return XTVFS_E_BOF; break;
        case SAM_NOENT:                 return XTVFS_E_NOENT; break;
        case SAM_EOF:                   return XTVFS_E_EOF; break;
        case SAM_NO_MEMORY:             return XTVFS_E_NO_MEM; break;
        case SAM_INVALID_ACCESS:        return XTVFS_E_ACCESS; break;
        case SAM_ALREADY_EXIST:         return XTVFS_E_EXIST; break;
        case SAM_INVALID:               return XTVFS_E_INVAL; break;
        case SAM_MFILE:                 return XTVFS_E_MFILE; break;
        case SAM_NO_SPACE:              return XTVFS_E_NOSPC; break;
        case SAM_ERROR_SHARE:           return XTVFS_E_SHARE; break;
        case SAM_INVALID_DEVICE:        return XTVFS_E_DEVICE; break;
        case SAM_BAD_DIR:               return XTVFS_E_BADDIR; break;
        case SAM_HW_ERROR:              return XTVFS_E_HARDWARE; break;
        case SAM_PARTITION_ERROR:       return XTVFS_E_PARTITION; break;
        case SAM_DATA_LOST:             return XTVFS_DATA_LOST; break;
        case SAM_DISK_FORMATTED:        return XTVFS_FORMATED; break;
        case SAM_INSUFFICIENT_POWER:    return XTVFS_E_POWER; break;
        case SAM_ZOMBIE_ERROR:          return XTVFS_E_ZOMBIE; break;
        default:
            return XTVFS_ERROR; 
            break;
    }
}
#endif
