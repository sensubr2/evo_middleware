/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#include <string.h>
#include <stdlib.h>

#include "systemobject.h"
#include "systemobject_eoci.h" /* end of content information */
//#include "systemobject_capi.h" /* protection type information */
#include "systemlocator.h"
#include "system_common.h"
#include "systemobject_sci.h"
#include "systemobject_esi.h"

#include "mcm_common.h"
#include "mcm_mediaconn.h"
#include "sysinit_api.h"


#include "msm.h"
#include "msm_common.h"
#include "msm_deviceman.h"
#include "msm_ipc.h"
#include "msm_mfs.h"
#include "msm_util.h"
//#include "xdebug.h"
#include "porting.h"
#include "xi64_conversion.h"
#include "xtvtypes.h"

//#include "dispatcher_init.h"
#include "ms.h"
#include "ms_deviceman.h"
#include "meta_prp.h"

/*for msm_init use */
#include "msm_control.h"
//#include "msm_init.h"

/* for msm_sp */
#include "msm_sp.h"
#include "ms_sp.h"

/* For API with PFM */
#include "msm_pfm.h"

/* for API with MFS*/
#include "msm_mfs.h"
#include "mfs_init.h"
#include "mfs_common.h"
#include "mfs_low.h"

/* for MSM Splicer API */
#include "msm_splicer.h"

/* for MPSI object (- start streaming  MPSI) */
#include "systemobject_mssi.h"
#include "systemobject_esi.h"
/* for edge fsm tracking of get and set position internal and external callbacks*/
//#include "ms_client_tracker.h"

/* for timespec data structure, in use for milestones debug */
#include <time.h>

#include "msm_deviceman_int.h"
#include "msm_ipc_int.h"
#include "msm_control_common.h"

/* The MSM_ACQ deviceman for the UpdateMediaSelection */
//#include "msm_acq_deviceman.h"
#include "msm_acq.h"
#include "ms.h"

/* HDI includes */
#include "type.h"
#include "tv_core.h"
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apiplay.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "apihdtv.h"
#include "apigui.h"
#include "apixdbg.h"

#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "comp_info.h"
#include "sienq.h"
#include "si_nq.h"

#include "carng_range.h"
#include "carng_vgv.h"
/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_TO_IVP_WRAPPER_FILE_ID, "fusion_to_ivp_wrapper.c");

#define GOTO  /*lint -e(801) */goto

//static MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER ActivityResponseListener = NULL;

MSNFY_State Fusion_MS_Notify_State = NULL;
MSNFY_PrivateData MS_Notify_PMTData = NULL;
MSNFY_Speed Fusion_MS_Notify_Speed = NULL;
MSNFY_Position Fusion_MS_Notify_Position = NULL;
MSNFY_EOF Fusion_MS_Notify_Eof = NULL;
MSNFY_ConfigComponent Fusion_MS_Notify_Config_component = NULL;
MSNFY_ControlComponent Fusion_MS_NotifyControlComponent = NULL;


/*donot see the need to hav an array to store the status against the xconn since we assume that only
one connection will be active at a time*/
static MSM_DEVICEMAN_STATUS f_prepare_status_open_index_files;
static MSM_INDEXER_HANDLE pmt_index_handle = MSM_INDEXER_ILLEGAL_HANDLE;
static SYSTEMLOCATOR_Handle source_locator = NULL;

SYSTEMOBJECT_HANDLE pmt_systemobject_handle = SYSTEMOBJECT_HANDLE_INVALID;

/**/
static ULONG f_carng_context_handle;
static ULONG f_carng_session_handle;
static bool is_carange_config_done = false;

#define SIM_MPEG_ST_INVALID_STREAM              (0x00U)
#define SIM_MPEG_ST_MPEG_1_VIDEO                (0x01U)
#define SIM_MPEG_ST_MPEG_2_VIDEO                (0x02U)
#define SIM_MPEG_ST_MPEG_1_AUDIO                (0x03U)
#define SIM_MPEG_ST_MPEG_2_AUDIO                (0x04U)
#define SIM_MPEG_ST_PRIVATE_SECTIONS            (0x05U)
#define SIM_MPEG_ST_STREAM_PRIVATE_DATA         (0x06U)
#define SIM_MPEG_ST_DSMCC_DATA                  (0x0BU)
#define SIM_MPEG_ST_MPEG_2_AUDIO_AAC            (0x0FU)
#define SIM_MPEG_ST_MPEG_4_VIDEO                (0x10U)
#define SIM_MPEG_ST_MPEG_4_AUDIO                (0x11U)
#define SIM_MPEG_ST_MPEG_4_VIDEO_AVC            (0x1BU)
#define SIM_MPEG_ST_PRIVATE_USER_RANGE_START    (0x80U)
/**
 * @defgroup SIM_MPEG_NUMBERS_PRIV_STREAM_TYPES SIM MPEG Private Stream Type Allocations
 *
 * These numbers are defined within the range of private MPEG stream types.
 *
 * @{
 */

#define SIM_MPEG_ST_SCTE_54_MPEG_2_VIDEO        (0x80U) /**< SCTE(ATSC) MPEG-2 Video. */
#define SIM_MPEG_ST_ATSC_A52_AC_3_AUDIO         (0x81U) /**< ATSC AC-3 Audio. */

#define SIM_MPEG_ST_SCTE_35_PRIVATE_SECTIONS    (0x86U)
#define SIM_MPEG_ST_BDL_COMPONENTS              (0x90U)

#if defined (METADATA_SI_DVB_MH_UPDATE_CAROUSEL) || (defined (METADATA_SI_IP_CMDC) && !defined(METADATA_SI_XSI_SSR))
#define SIM_MPEG_ST_USER_PRIVATE_IOT            (0xCAU)
#endif  /* METADATA_SI_DVB_MH_UPDATE_CAROUSEL OR (METADATA_SI_IP_CMDC AND NOT METADATA_SI_XSI_SSR) */

#define SIM_MPEG_ST_BGDL_IMAGE_CAROUSEL         (0xE0U)

#define SIM_MPEG_ST_SYNC_DATA_422               (0xF0U)
#define SIM_MPEG_ST_ASYNC_DATA_232              (0xF1U)

#define SIM_TPID_INVALID    (0x00001FFFU)   /**< Invalid TPID. */
#define SIM_INVALID_PMT_TPID             ((uint32_t) 0u)
#define SIM_MPEG_PMT_COMPONENT_ID_MASK_ES_TPID    (0x00001FFFU)
#define SIM_MPEG_PMT_MAKE_ES_COMPONENT_ID(tpid, sysobject_stream_type) (((tpid)&SIM_MPEG_PMT_COMPONENT_ID_MASK_ES_TPID) | ((sysobject_stream_type)<<16))
#define NOT_PRESENT                      (0xFFFF)

SYSTEM_STATUS FUSION_Create_PMT_Object(const uint8_t       *p_section_data,
                                       SYSTEMOBJECT_HANDLE *p_h_sci_mso);


static SYSTEM_STATUS Fusion_Wrapper_RegisterForPMTNotification(MCM_MEDIACONN_HANDLE h_media_connection);



SYSTEM_STATUS FUSION_MSO_CreateESI(uint32_t         component_id,
                             uint32_t               stream_type,
                             uint32_t               es_tpid,
                             SYSTEMOBJECT_HANDLE    h_parent_sci_mso,
                             SYSTEMOBJECT_HANDLE   *p_h_mso);

SYSTEM_STATUS FUSION_MSO_CreateSCI(uint32_t               prog_id,
                             uint32_t               pcr_tpid,
                             uint32_t               service_status,
                             void                  *ext_info,
                             SYSTEMOBJECT_HANDLE   *p_h_mso);

/*done*/
/*===========================================================================*/
/**
 * @brief: initializes the required libraries for Fusion component
 * @params[in] newstate
 * @params[in] handle    -
 *
 * @return status if required libraries ar eproperly initialized.
 */
/*===========================================================================*/
static SYSTEM_STATUS initLibraries(void)
{
    MSM_STATUS status = MSM_STATUS_NOT_OK;

    XDEBUG_DEFINE_FUNC_INFO("initLibraries");

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
    {
        XDEBUG_ERR1_0("memman api init failed\n");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMOBJECT_Init()))
    {
        XDEBUG_ERR1_0("systemobject init failed\n");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Init()))
    {
        XDEBUG_ERR1_0("systemlocator init failed\n");
    }
    else
    {
        XDEBUG_TRACE1_0("Init Libraries Done");
        status = MSM_STATUS_OK;
    }

    return status;
}


/*===========================================================================*/
/**
 * @brief Notifies each of the libraries we are no longer using them.
 *
 * This function should be called at the SHUTDOWN stage of system init.
 *
 * @return MSM_STATUS_OK on success and MSM_STATUS_NOT_OK on error.
 */
/*===========================================================================*/
static SYSTEM_STATUS terminateLibraries(void)
{
	MSM_STATUS status = MSM_STATUS_NOT_OK;

	XDEBUG_DEFINE_FUNC_INFO("terminateLibraries");

	/* Terminate the libraries in reverse order to the initialisation. */

	if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Term()))
	{
		XDEBUG_ERR1_0("SYSTEMLOCATOR_Term failed");
	}
	else if (!SYSTEM_STATUS_IS_OK(SYSTEMOBJECT_Term()))
	{
		XDEBUG_ERR1_0("SYSTEMOBJECT_Term failed");
	}
	else if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Term()))
	{
		XDEBUG_ERR1_0("MEMMAN_API_Term failed");
	}
	else
	{
		XDEBUG_TRACE1_0("Term Libraries Done");
		status = MSM_STATUS_OK;
	}

    return status;
}


/*===========================================================================*/
/**
 * @brief
 * @params[in] newstate
 * @params[in] handle    -
 *
 * @return none.
 */
/*===========================================================================*/
void Fusion_Playback_Init()
{
    MSM_STATUS status = MSM_STATUS_OK;
	SYSTEM_STATUS	sysStatus = MSM_STATUS_OK;

	XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_Init");

    /* allocating the memory pool */
    sysStatus = MSMUTL_Init();

	if (!SYSTEM_STATUS_IS_OK(initLibraries()))
	{
		XDEBUG_ERR1_0("MSM failed to initLibraries");
		status = MSM_STATUS_NOT_OK;
	}

    /*MFS initialize*/
    /*handle currently provided as NULL*/
    sysStatus = MFS_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, NULL);
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_ERR1_0("MSM failed to Prepare MFS");
        terminateLibraries();
		status = MSM_STATUS_NOT_OK;
    }

    sysStatus = MDI_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, NULL);

	if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_ERR1_0("MSM failed to Prepare MDI");
        terminateLibraries();
		status = MSM_STATUS_NOT_OK;
    }

    sysStatus = MS_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, NULL);

	if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_ERR1_0("MSM failed to prepare MS");
        terminateLibraries();
		status = MSM_STATUS_NOT_OK;
    }
    else
    {
        XDEBUG_TRACE1_0("[MILESTONE] 1 : Fusion playback Done initialization");
    }
}

void Fusion_Playback_Active()
{
	SYSTEM_STATUS	sysStatus = MSM_STATUS_OK;

	XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_Active");

    sysStatus = MFS_RunLevelRequest(SYSINIT_RunLevelRequestActive, NULL);

    sysStatus = MDI_RunLevelRequest(SYSINIT_RunLevelRequestActive, NULL);
    sysStatus = MS_RunLevelRequest(SYSINIT_RunLevelRequestActive, NULL);


}

void Fusion_Playback_PVRReady()
{
    MSM_STATUS status = MSM_STATUS_OK;

	XDEBUG_DEFINE_FUNC_INFO("MSM_Run");

    VGCARange_RunLevelRequest(SYSINIT_RunLevelRequestInitialise);
    VGCARange_RunLevelRequest(SYSINIT_RunLevelRequestPrepare);

    MFS_RunLevelRequest(SYSINIT_RunLevelRequestPVR, NULL);

    MDI_RunLevelRequest(SYSINIT_RunLevelRequestPVR, NULL);
    MS_RunLevelRequest(SYSINIT_RunLevelRequestPVR, NULL);
    VGCARange_RunLevelRequest(SYSINIT_RunLevelRequestPVR);

}



static MSM_STATUS Fusion_Playback_ShutDown()
{
	MSM_STATUS status = MSM_STATUS_OK;

	XDEBUG_DEFINE_FUNC_INFO("MSM_ShutDown");

    if (!SYSTEM_STATUS_IS_OK(terminateLibraries()))
    {
        XDEBUG_ERR1_0("MSM failed to terminateLibraries");
        status = MSM_STATUS_NOT_OK;
    }
    MFS_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, NULL);
    MDI_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, NULL);
    MS_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, NULL);

	return status;
}


/*===========================================================================*/
/**
 * @brief Dispatcher MS activity response listener.
 *
 * MS calls the function when activity is completed. The function sends message
 *
 * to the main task that will call the MCM listner function to update about
 *
 * the completed activity
 *
 * @return void.
 */
/*===========================================================================*/
static void DevicemanMSActivityResponseListener(MCM_MEDIACONN_HANDLE h_media_connection,
						 MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
						 MSM_DEVICEMAN_Activity activity,
						 MSM_DEVICEMAN_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("DevicemanMSActivityResponseListener");

    SYSTEM_STATUS statusMDI       = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS statusMS       = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS sys_status = MSM_DEVICEMAN_STATUS_ERROR;
    MS_STATUS notify_status;

    XDEBUG_TRACE1_1("raise up activity type = %d ",
            activity_type);

    if (Fusion_MS_Notify_State != NULL)
    {
        XDEBUG_TRACE1_4("MSM Raising notification for "
            "hMC=0x%x, activity=%#x, activity_type=%#x, status=%#x ",
                h_media_connection,
                activity,
                activity_type,
                status);

        switch (activity_type)
        {
            case MCM_MEDIACONN_ACTIVITY_TYPE_BASE:

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    XDEBUG_TRACE1_0("Going to otify ITEM_OPENED to SHIM ");

                    Fusion_MS_Notify_State(h_media_connection,
                             MS_STATUS_OK,
                             MS_ITEM_OPENED);

                }
                else
                {
                    /* MS_DEVICEMAN_Open() is called after MDI_DEVICEMAN_Open() is success. So if MS returns failure,
                    we must make sure to close the MDI */

                    statusMDI = MDI_DEVICEMAN_Close(h_media_connection);
                    XDEBUG_TRACE1_1("MDI_DEVICEMAN_Close() returned status= 0x%x",
                        statusMDI);

                    if (!SYSTEM_STATUS_IS_OK(statusMDI))
                    {
                        XDEBUG_ERR1_1("MDI_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);
                    }
                    XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR  to SHIM; expectation was  ITEM_OPENED");

                    Fusion_MS_Notify_State(h_media_connection,
                             MS_STATUS_ERROR,
                             MS_ITEM_ERROR);
                }
                break;

            case MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE:
                if((activity == MSM_MC_ACT_OPEN_INDEX_FILES) || (activity == MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT))
                {
                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        if(activity == MSM_MC_ACT_OPEN_INDEX_FILES)
                        {
                            //wait for the response from open chunk input; then only the state will
                            //be considered as prepared; till then store the value in the static variable
                            f_prepare_status_open_index_files = status;

                            XDEBUG_ERR1_0("open index files is success; wait for status from open chunk input device");
                        }
                        else if(activity == MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT)
                        {
                            /*open index files is success and open chunk input is success*/
                            if(SYSTEM_STATUS_IS_OK(f_prepare_status_open_index_files))
                            {
                                XDEBUG_TRACE1_0("Going to notify MS_ITEM_PREPARED  to SHIM");

                                Fusion_MS_Notify_State(h_media_connection,
                                         MS_STATUS_OK,
                                         MS_ITEM_PREPARED);

                                sys_status = Fusion_Wrapper_RegisterForPMTNotification(h_media_connection);

                                XDEBUG_TRACE1_2("RegisterForPMTNotification  hMC=0x%x  status%d",
                                                  h_media_connection, status);

                                if(!SYSTEM_STATUS_IS_OK(sys_status))
                                {
                                    XDEBUG_ERR1_1("This is Fatal; could not register for PMT notification on xconn[%d]", h_media_connection);
                                }

                            }
                            /*open index files is failure and open chunk input is success*/
                            else
                            {
                                XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR expected was MS_ITEM_PREPARED  to SHIM");
                                Fusion_MS_Notify_State(h_media_connection,
                                         MS_STATUS_ERROR,
                                         MS_ITEM_ERROR);
                            }
                        }
                        else
                        {
                             XDEBUG_ERR1_2("Invalid activity[%d] reported on xconn[%d]", activity, h_media_connection);
                        }

                    }
                    else
                    {
                        /*open index has returned failure; still wait for the status from configure chunk input
                        till then store the value in the static variable*/
                        if(activity == MSM_MC_ACT_OPEN_INDEX_FILES)
                        {
                            f_prepare_status_open_index_files = status;

                            XDEBUG_ERR1_0("open index files is failure; wait for status from open chunk input device");
                        }
                        else if(activity == MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT)
                        {
                            /*two cases*/
                            /*open index files is success and open chunk input is failure*/
                            /*open index files is failure and open chunk input is failure*/
                            XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR expected was MS_ITEM_PREPARED  to SHIM");
                            Fusion_MS_Notify_State(h_media_connection,
                                     MS_STATUS_ERROR,
                                     MS_ITEM_ERROR);
                        }

                    }
                }
                break;

                case MCM_MEDIACONN_ACTIVITY_TYPE_RUN:
                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        XDEBUG_TRACE1_0("Going to notify MS_ITEM_RUNNING to SHIM");
                        Fusion_MS_Notify_State(h_media_connection,
                                 MS_STATUS_OK,
                                 5);
                    }
                    else
                    {
                        XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR to SHIM expected: MS_ITEM_RUNNING");
                        Fusion_MS_Notify_State(h_media_connection,
                             MS_STATUS_ERROR,
                             MS_ITEM_ERROR);

                    }
            break;

            case MCM_MEDIACONN_ACTIVITY_TYPE_STOP:
                if (SYSTEM_STATUS_IS_OK(status))
                {
                    XDEBUG_TRACE1_0("Going to notify MS_ITEM_STOPPED to SHIM");
                    Fusion_MS_Notify_State(h_media_connection,
                             MS_STATUS_OK,
                             6);
                }
                else
                {
                    XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR to SHIM expected: MS_ITEM_RUNNING");
                    Fusion_MS_Notify_State(h_media_connection,
                         MS_STATUS_ERROR,
                         MS_ITEM_ERROR);
                }
            break;

            case MCM_MEDIACONN_ACTIVITY_TYPE_FREE:
                if (SYSTEM_STATUS_IS_OK(status ))
                {
                    if(activity == MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT)
                    {
                        //wait for the response from open chunk input; then only the state will
                        //be considered as prepared; till then store the value in the static variable
                        f_prepare_status_open_index_files = status;

                        XDEBUG_ERR1_0("Freeing of open chunk input device is success; wait for status from freeing of open index files ");
                    }
                    else if(activity == MSM_MC_ACT_OPEN_INDEX_FILES)
                    {
                        /*open index files is success and open chunk input is success*/
                        if(SYSTEM_STATUS_IS_OK(f_prepare_status_open_index_files))
                        {
                            statusMS = MS_DEVICEMAN_Close(h_media_connection);

                            XDEBUG_TRACE1_2("MS_DEVICEMAN_Close for hMC=0x%x returned status=0x%x",h_media_connection,statusMS);

                            if(SYSTEM_STATUS_IS_OK(statusMS))
                            {
                                XDEBUG_TRACE1_0("Going to notify MS_ITEM_CLOSED  to SHIM");

                                Fusion_MS_Notify_State(h_media_connection,
                                         MS_STATUS_OK,
                                         MS_ITEM_CLOSED);
                            }
                            else
                            {
                                XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR expected was MS_ITEM_CLOSED  to SHIM");

                                Fusion_MS_Notify_State(h_media_connection,
                                         MS_STATUS_ERROR,
                                         MS_ITEM_ERROR);
                            }

                        }
                        /*open index files is failure and open chunk input is success*/
                        else
                        {
                            XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR expected was MS_ITEM_CLOSED  to SHIM");
                            Fusion_MS_Notify_State(h_media_connection,
                                     MS_STATUS_ERROR,
                                     MS_ITEM_ERROR);
                        }
                    }
                }
                else
                {
                    /*open index has returned failure; still wait for the status from configure chunk input
                    till then store the value in the static variable*/
                    if(activity == MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT)
                    {
                        f_prepare_status_open_index_files = status;

                        XDEBUG_ERR1_0("Freeing of open chunk input device is failure; wait for status from freeing of open index files ");
                    }
                    else if(activity == MSM_MC_ACT_OPEN_INDEX_FILES)
                    {
                        /*two cases*/
                        /*open index files is success and open chunk input is failure*/
                        /*open index files is failure and open chunk input is failure*/
                        XDEBUG_TRACE1_0("Going to notify MS_ITEM_ERROR expected was MS_ITEM_CLOSED  to SHIM");
                        Fusion_MS_Notify_State(h_media_connection,
                                 MS_STATUS_ERROR,
                                 MS_ITEM_ERROR);
                    }
                }
            break;
#if 0
            default:
                /* We don't get async events for other responses... error time! */
                DIAG_LOG_ERROR(g_mcm_diag_handle, ("Async reponse for unknown activity type (%d) received from DM %d !!",
                    activity_type, (GET_DEVICEMAN_INDEX(device_manager)+1U)));
            break;
#endif
        }
    }

    return;
}




/*===========================================================================*/
/**
 * @brief Dispatcher MDI activity response listner.
 *
 * MDI calls the function when activity is completed. The function sends message
 *
 * to the main task that will call the MCM listner function to update about
 *
 * the completed activity
 *
 * @return void.
 */
/*===========================================================================*/
static void DevicemanMDIActivityResponseListener(MCM_MEDIACONN_HANDLE h_media_connection,
						  MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
						  MSM_DEVICEMAN_Activity activity,
						  MSM_DEVICEMAN_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("DevicemanMDIActivityResponseListener");

    XDEBUG_TRACE1_4("MSM Raising notification for "
        "hMC=0x%x, activity=%#x, activity_type=%#x, status=%#x ",
        h_media_connection,
        activity,
        activity_type,
        status);

#if 0
    MSM_STATUS			msm_status = MSM_STATUS_OK;
    MSM_DISPATCHER_MSG	message;
	MSM_DEVICEMAN_ACTIVE_CONNECTION    *pActive_connections = NULL;

    XDEBUG_DEFINE_FUNC_INFO("DevicemanMDIActivityResponseListener");

	if(		(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_RUN)
		||	(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_STOP)
		||  (activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE))
	{
		msm_status = getActiveConContext(h_media_connection, &pActive_connections);
		if(!SYSTEM_STATUS_IS_OK(msm_status))
		{
			XDEBUG_ERR1_1("getActiveConContext: didn't find an allocated context "
						  "for hMC=0x%x ",
			 			  h_media_connection);

			status = MSM_DEVICEMAN_STATUS_ERROR;
		}
	}

	/* Continue to run the MS_DEVICEMAN_Run,
	     ONLY if MDI_DEVICEMAN_Run was succeeded */
    if (	(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_RUN)
		 && (SYSTEM_STATUS_IS_OK(status)))
    {
		/* In run state, MS should be called only after MDI was completed */
	sendMSDevicemanRun(h_media_connection, &pActive_connections->param_bag);
    }
    else if((activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE)&&
       (SYSTEM_STATUS_IS_OK(status)) &&
       (activity == MSM_MC_ACT_OPEN_INDEX_FILES))
    {
	    /*
	      Call the MS to prepare with activity OPEN_INDEX_FILES
	      only after MDI was called and returned with this activity
	    */
	    sendMSDevicemanPrepare(h_media_connection,
			           activity,
			           &pActive_connections->param_bag);
    }
    else
    {
	message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
	message.message_data.notify_deviceman.h_media_connection = h_media_connection;
	message.message_data.notify_deviceman.activity_type		 = activity_type;
	message.message_data.notify_deviceman.activity			 = activity;
	message.message_data.notify_deviceman.status			 = status;

		if(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_STOP)
		{
			/* Check if an error occurs during
				1. MS_DEVICEMAN_Stop callback
				2. MS_DEVICEMAN_Run failure - caused MDI_DEVICEMAN_Stop to be called
			    In those cases, we need to returns their status codes to the MCM via the callback
			*/
			if((pActive_connections != NULL)
				&& !SYSTEM_STATUS_IS_OK(pActive_connections->status))
			{
				message.message_data.notify_deviceman.activity_type	= pActive_connections->activity_type;
				message.message_data.notify_deviceman.activity		= pActive_connections->activity;
				message.message_data.notify_deviceman.status		= pActive_connections->status;
			}
		}
		if(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE)
		{
			pActive_connections->is_mdi_prepared = XTRUE;
		}
		if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
		{
			XDEBUG_ERR1_4("DevicemanMDIActivityResponseListener hMC=0x%x activity type %d "
						  " activity %d status %d failed to send message to dispatcher task ",
				  		   h_media_connection,
				  		   activity_type,
				  		   activity,
				  		   status);
		}
    }
#endif
    return;
}

/*===========================================================================*/
/**
 * @brief Dispatcher MS activity response listener.
 *
 * MS calls the function when activity is completed. The function sends message
 *
 * to the main task that will call the MCM listner function to update about
 *
 * the completed activity
 *
 * @return void.
 */
/*===========================================================================*/

static void DevicemanMSListenerMso(MCM_MEDIACONN_HANDLE h_media_connection,
                                            SYSTEMOBJECT_TYPE mso_type,
                                            SYSTEM_STATUS mso_status,
                                            SYSTEMOBJECT_HANDLE mso_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("DevicemanMSListenerMso");

    SYSTEM_STATUS statusMDI       = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS sys_status = MSM_DEVICEMAN_STATUS_ERROR;
    MS_STATUS notify_status;
    XBOOL eof;
    uint32_t is_edge_of_content;

    XDEBUG_TRACE1_1("raise up mso_status = %d ",
            mso_status);

    if (Fusion_MS_Notify_Eof != NULL)
    {
        XDEBUG_TRACE1_1("MSM Raising notification for "
            "hMC=0x%x",
                h_media_connection);
        SYSTEMOBJECT_GetInteger(mso_handle,SYSTEMOBJECT_EOCI_PROPID_I_TYPE,&is_edge_of_content);
        if(is_edge_of_content == SYSTEMOBJECT_EOCI_END_OF_CONTENT)
        {
            eof = true;
        }

        Fusion_MS_Notify_Eof(h_media_connection,eof);

    }

    return;
}




void fusion_wrapper_speed_listener(
    MCM_MEDIACONN_HANDLE  h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    int32_t               speed)
{
    XDEBUG_DEFINE_FUNC_INFO("fusion_wrapper_speed_listener");

    if(Fusion_MS_Notify_Speed)
    {
        Fusion_MS_Notify_Speed(h_media_connection,
            (nfy_reason == MSM_SP_NFY_REASON_UPDATE)?XTRUE:XFALSE,
            SYSTEM_STATUS_IS_OK(status)?MS_STATUS_OK:MS_STATUS_ERROR,
            (XLONG)speed);
    }
    else
    {
        XDEBUG_TRACE1_0("Speed listener from SHIM is not registered");
    }
}

void fusion_wrapper_position_listener(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON       nfy_reason,
    MSM_SP_STATUS           status,
    xint64_t               position_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("fusion_wrapper_position_listener");
    MSM_POSITION position;

    XDEBUG_TRACE1_3("hMC=0x%x source_locator=0x%x is source_locator null:%d",h_media_connection,source_locator,(source_locator==NULL));

    XDEBUG_TRACE1_3("hMC=0x%x nfy_reason[%d] status=0x%x",h_media_connection,nfy_reason, status);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(Fusion_MS_Notify_Position)
        {
            XDEBUG_TRACE1_1("position=%d",(XULONG)position_in_milli);

            if(SYSTEM_STATUS_IS_OK(status) && (source_locator!=NULL) && (nfy_reason==MSM_SP_NFY_REASON_QUERY))
            {
                position.abs_position_msec = position_in_milli;

                status = MSM_MFS_VFile_Convert(source_locator,
                                               MSM_UNIT_ABS_POSITION,
                                               MSM_REF_POINT_VSTART,
                                               MSM_UNIT_V_OFFSET,
                                               MSM_REF_POINT_VSTART,
                                               &position);

                XDEBUG_TRACE1_1("vfile offset position=%d",(XULONG)position.vfile_offset_msec.offset);

                Fusion_MS_Notify_Position(h_media_connection,
                    (nfy_reason == MSM_SP_NFY_REASON_UPDATE)?XTRUE:XFALSE,
                    SYSTEM_STATUS_IS_OK(status)?MS_STATUS_OK:MS_STATUS_ERROR,
                    (XULONG)position.vfile_offset_msec.offset);
            }
            else if(nfy_reason==MSM_SP_NFY_REASON_UPDATE)
            {
                Fusion_MS_Notify_Position(h_media_connection,
                        (nfy_reason == MSM_SP_NFY_REASON_UPDATE)?XTRUE:XFALSE,
                        SYSTEM_STATUS_IS_OK(status)?MS_STATUS_OK:MS_STATUS_ERROR,
                        (XULONG)position_in_milli);
            }
        }
    else
    {
        XDEBUG_TRACE1_0("Position listener from SHIM is not registered");
    }
    }
}



/*===========================================================================*/
MS_STATUS Fusion_Playback_RegisterSpeedListener(MSNFY_Speed speed_listener)
{

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterSpeedListener");

    //MS_SP_RegisterSpeedListener(speed_listener)

    if (Fusion_MS_Notify_Speed == NULL)
    {
        Fusion_MS_Notify_Speed = speed_listener;

        MS_SP_RegisterSpeedListener(fusion_wrapper_speed_listener);
    }
	else
	{
		/* Registration was already done - return error */
		XDEBUG_ERR1_0("Fusion_Playback_RegisterSpeedListener failed, registration already done");
		ms_status = MS_STATUS_ERROR;
	}
    return ms_status;
}


MS_STATUS Fusion_Playback_RegisterPositionListener(MSNFY_Position position_listener)
{

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterPositionListener");


    if (Fusion_MS_Notify_Position == NULL)
    {
        Fusion_MS_Notify_Position = position_listener;

        MS_SP_RegisterPositionListener(fusion_wrapper_position_listener);
    }
	else
	{
		/* Registration was already done - return error */
		XDEBUG_ERR1_0("Fusion_Playback_RegisterPositionListener failed, registration already done");
		ms_status = MS_STATUS_ERROR;
	}

    return ms_status;

}


MS_STATUS Fusion_Playback_RegisterConfigComponentListener(MSNFY_ConfigComponent func)
{
    SYSTEM_STATUS status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterConfigComponentListener");

    status = MS_DEVICEMAN_RegisterNfyConfigComponent(func);
    return (SYSTEM_STATUS_IS_OK(status))?MS_STATUS_OK:MS_STATUS_ERROR;
}


MS_STATUS Fusion_Playback_RegisterControlComponentListener(MSNFY_ControlComponent control_component_listener)
{

    SYSTEM_STATUS status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterControlComponentListener");

    status = MS_DEVICEMAN_RegisterNfyControlComponent(control_component_listener);
    return (SYSTEM_STATUS_IS_OK(status))?MS_STATUS_OK:MS_STATUS_ERROR;
}

/*===========================================================================*/
MS_STATUS Fusion_Playback_RegisterPMTListener(MSNFY_PrivateData pmt_listener)
{

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterPMTListener");

    if (MS_Notify_PMTData == NULL)
    {
        MS_Notify_PMTData = pmt_listener;
    }
	else
	{
		/* Registration was already done - return error */
		XDEBUG_ERR1_0("Fusion_Playback_RegisterPMTListener failed, registration already done");
		ms_status = MS_STATUS_ERROR;
	}

    return ms_status;

}


/*===========================================================================*/
MS_STATUS Fusion_Playback_RegisterActivityResponseListener(MSNFY_State listener)
{

    MSM_STATUS status = MSM_DEVICEMAN_STATUS_OK;
    MS_STATUS ms_status = MS_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterActivityResponseListener");

    XDEBUG_TRACE1_1("Fusion_MS_Notify_State [%x]", Fusion_MS_Notify_State);

	if (Fusion_MS_Notify_State == NULL)
	{
		/* Registration was not done */

		Fusion_MS_Notify_State = listener;

		/* calling the relevant sub-components */
		if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_RegisterActivityResponseListener(
					 DevicemanMSActivityResponseListener)))
		{
			XDEBUG_ERR1_0("MS_DEVICEMAN_RegisterActivityResponseListener failed");
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if (status == MSM_DEVICEMAN_STATUS_OK)
		{
			if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_RegisterActivityResponseListener(
							 DevicemanMDIActivityResponseListener)))
			{
				XDEBUG_ERR1_0("MDI_DEVICEMAN_RegisterActivityResponseListener failed");
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
		}
	}
	else
	{
		/* Registration was already done - return error */
		XDEBUG_ERR1_0("Fusion_Playback_RegisterActivityResponseListener failed, registration already done");
		status = MSM_DEVICEMAN_STATUS_ERROR;
	}


    if(status == MSM_DEVICEMAN_STATUS_OK)
    {
        ms_status = MS_STATUS_OK;
    }

    return ms_status;
}

/*===========================================================================*/
MS_STATUS Fusion_Playback_RegisterListenerMso(MSNFY_EOF listener)
{

    MSM_STATUS status = MSM_DEVICEMAN_STATUS_OK;
    MS_STATUS ms_status = MS_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_RegisterListenerMso");

    XDEBUG_TRACE1_1("Fusion_MS_Notify_Eof [%x]", Fusion_MS_Notify_Eof);

	if (Fusion_MS_Notify_Eof == NULL)
	{
		/* Registration was not done */

		Fusion_MS_Notify_Eof = listener;

		/* calling the relevant sub-components */
		if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_RegisterListenerMso(
					 DevicemanMSListenerMso)))
		{
			XDEBUG_ERR1_0("MS_DEVICEMAN_RegisterActivityResponseListener failed");
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if (status == MSM_DEVICEMAN_STATUS_OK)
		{
			if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_RegisterListenerMso(
							 DevicemanMDIActivityResponseListener)))
			{
				XDEBUG_ERR1_0("MDI_DEVICEMAN_RegisterActivityResponseListener failed");
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
		}
	}
	else
	{
		/* Registration was already done - return error */
		XDEBUG_ERR1_0("Fusion_Playback_RegisterActivityResponseListener failed, registration already done");
		status = MSM_DEVICEMAN_STATUS_ERROR;
	}


    if(status == MSM_DEVICEMAN_STATUS_OK)
    {
        ms_status = MS_STATUS_OK;
    }

    return ms_status;
}


SYSTEM_STATUS MSM_DEVICEMAN_UnRegisterActivityResponseListener(
    MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{

    MSM_STATUS status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_UnRegisterActivityResponseListener");
#if 0
    if (MsmAcquireDispatcherSem() == MSM_STATUS_OK)
    {
		if (ActivityResponseListener != NULL)
		{
			/* Registration was done */

			/* calling the relevant sub-components */
			if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_UnRegisterActivityResponseListener(
						 DevicemanMSActivityResponseListener)))
			{
				XDEBUG_ERR1_0("MS_DEVICEMAN_UnRegisterActivityResponseListener failed");
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}

			if (status == MSM_DEVICEMAN_STATUS_OK)
				{
				if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_UnRegisterActivityResponseListener(
								 DevicemanMDIActivityResponseListener)))
				{
					XDEBUG_ERR1_0("MDI_DEVICEMAN_UnRegisterActivityResponseListener failed");
					status = MSM_DEVICEMAN_STATUS_ERROR;
				}
			}

			ActivityResponseListener = NULL;
		}
		else
		{
			/* Registration was not done - return error */

			XDEBUG_ERR1_0("MSM_DEVICEMAN_UnRegisterActivityResponseListener failed, registration was not done");
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if (MsmReleaseDispatcherSem() != MSM_STATUS_OK)
		{
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}
    }
    else
    {
		status = MSM_DEVICEMAN_STATUS_ERROR;
    }
#endif
    return status;
}

#define SIM_INDEX_NAME_FOR_LEGACY_PLAYBACK  "xmdSrvGroup/xmdPmtVariable"
#define SIM_INDEX_NAME_FOR_SCI              "SIM_SCI_INDEX"  //for new recordings


//megha: donot need below function once we know what is legacy recordings and new recordings and the difference
/** @link SIM_PI_SERVICE_LEGACY_RECORDING_GetSciIndexerName() SIM_PI_SERVICE_LEGACY_RECORDING_GetSciIndexerName() @endlink */
uint8_t* SIM_PI_SERVICE_LEGACY_RECORDING_GetSciIndexerName(MCM_MEDIACONN_HANDLE h_media_connection)
{
    SYSTEM_STATUS             status;
    uint8_t                  *p_indexer_name = (uint8_t *)SIM_INDEX_NAME_FOR_SCI;
    bool                      is_legacy = false;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Open");

    status = MSM_INDEXER_IsLegacyRecording(h_media_connection, &is_legacy);
    if (status != MSM_INDEXER_STATUS_OK)
    {
        XDEBUG_ERR1_1("MSM_INDEXER_IsLegacyRecording() call failed[%x]", status);
    }
    else
    {
        if (true == is_legacy)
        {
            p_indexer_name = (uint8_t*)SIM_INDEX_NAME_FOR_LEGACY_PLAYBACK;
        }
    }
    return p_indexer_name;
}

static XLONG XI64Hi(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return high;
}

static XULONG XI64Low(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return low;
}

void fusion_wrapper_CARange_Config_Done(MCM_MEDIACONN_HANDLE h_media_connection)
{
    SYSTEM_STATUS statusMS        = MSM_DEVICEMAN_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("fusion_wrapper_CARange_Config_Done");

    XDEBUG_TRACE1_0("The total configuration of CARANGE is over; can safely go for calling item config component\n");

    is_carange_config_done = true;

    //destinaiton locator is not required for playback connection; can pass nULL;
    statusMS = MS_DEVICEMAN_Prepare(h_media_connection,
               MSM_MC_ACT_BUFFER_STREAM,
               NULL);

    if (!SYSTEM_STATUS_IS_OK(statusMS))
    {
        XDEBUG_ERR1_3("MS_DEVICEMAN_Prepare  MSM_MC_ACT_BUFFER_STREAMhMC=0x%x "
              "media connection type %d failed, Status code %#x ",
              h_media_connection,
              MCM_MEDIACONN_TYPE_PLAYBACK,
              statusMS);

    }
}

static void fusion_wrapper_PMTAssignmentListener(MSM_INDEXER_HANDLE       index_handle,
                                                         MSM_INDEXER_ASSIGNMENT   assignment,
                                                         MSM_INDEXER_USER_COOKIE  cookie)
{
    int i = 0;

    SYSTEMOBJECT_HANDLE  systemobject_h      = SYSTEMOBJECT_HANDLE_INVALID;
    UBYTE pidindx = 0;
    SYSTEMOBJECT_HANDLE MsoClonedObjectHandle1,MsoClonedObjectHandle2;
    SYSTEM_STATUS tmp_status = SYSTEMOBJECT_STATUS_NOT_OK;

    XDEBUG_DEFINE_FUNC_INFO("fusion_wrapper_PMTAssignmentListener");

    XDEBUG_TRACE1_2("fusion_wrapper_PMTAssignmentListener: cookie[%d], index handle[%d]\n", cookie, index_handle);

    XDEBUG_TRACE1_3("xconn = %d, start_packet64 = (%ld, %lu)", cookie,
            XI64Hi(&assignment.position_by_packet),   XI64Low(&assignment.position_by_packet));


    XDEBUG_TRACE1_0("Creating media selection systemobject");
    if (!SYSTEM_STATUS_IS_OK(FUSION_Create_PMT_Object(&assignment.pData[8],&pmt_systemobject_handle)))
    {
        XDEBUG_ERR1_0("FUSION_Create_PMT_Object returned failure ");
    }
    else
    {
        XDEBUG_TRACE1_1("pmt_systemobject_handle:0x%x",pmt_systemobject_handle);


        tmp_status = SYSTEMOBJECT_Clone(pmt_systemobject_handle, &MsoClonedObjectHandle1);

        XDEBUG_TRACE1_3("tmp_status=0x%x pmt_systemobject_handle[%d]. MsoClonedObjectHandle1[%d] ",
                        tmp_status, pmt_systemobject_handle, MsoClonedObjectHandle1);

        if (tmp_status == SYSTEMOBJECT_STATUS_OK)
        {
            if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_UpdateMediaSelectionObject(
                             cookie,
                             MsoClonedObjectHandle1)))
            {
                XDEBUG_ERR1_2("MS_DEVICEMAN_UpdateMediaSelectionObject hMC=0x%x mso handle %d failed ",
                      cookie,
                      MsoClonedObjectHandle1);
                //status = SYSTEMOBJECT_STATUS_NOT_OK;
            }
        }
        else
        {
            XDEBUG_ERR1_3("fusion_wrapper_PMTAssignmentListener hMC=0x%x mso handle %d failed to clone object,status = 0x%x ",
                cookie,
                MsoClonedObjectHandle1,
                tmp_status);
        }

        tmp_status = SYSTEMOBJECT_Clone(pmt_systemobject_handle, &MsoClonedObjectHandle2);

        XDEBUG_TRACE1_3("tmp_status=0x%x pmt_systemobject_handle[%d]. MsoClonedObjectHandle2[%d] ",
                        tmp_status, pmt_systemobject_handle, MsoClonedObjectHandle2);

        if (tmp_status == SYSTEMOBJECT_STATUS_OK)
        {
            if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_UpdateMediaSelectionObject(
                             cookie,
                             MsoClonedObjectHandle2)))
            {
                XDEBUG_ERR1_2("MDI_DEVICEMAN_UpdateMediaSelectionObject hMC=0x%x mso handle %d failed ",
                    cookie,
                    MsoClonedObjectHandle2);
                tmp_status = SYSTEMOBJECT_STATUS_NOT_OK;
            }
        }
        else
        {
            XDEBUG_ERR1_3("Fusion_Playback_ItemConfigComponent hMC=0x%x mso handle %d failed to clone object,status = 0x%x ",
                cookie,
                MsoClonedObjectHandle2,
                tmp_status);
        }

        XDEBUG_TRACE1_1("status=0x%x ", tmp_status);
    }

    if(MS_Notify_PMTData)
    {
        /*first 4 bytes store index*/
        /*Next 4 bytes store status*/
        MS_Notify_PMTData(cookie,
            XI64Hi(&assignment.position_by_packet),
            XI64Low(&assignment.position_by_packet),
            assignment.data_length,
            &assignment.pData[8]);
    }
    else
    {
        XDEBUG_TRACE1_0("PMT listener from core is not registered.\n");
    }
}


static SYSTEM_STATUS Fusion_Wrapper_RegisterForPMTNotification(MCM_MEDIACONN_HANDLE h_media_connection)
{
    SYSTEM_STATUS status = MSM_DEVICEMAN_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Wrapper_RegisterForPMTNotification");

    /* For PLAYBACK type, MSM needs to open the index created
                                 during recording for storing SCI objects */
    status = MSM_INDEXER_OpenIndexByMCMHandle(h_media_connection,
                                               SIM_PI_SERVICE_LEGACY_RECORDING_GetSciIndexerName(h_media_connection),
                                               &pmt_index_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        XDEBUG_ERR1_2("MSM_INDEXER_OpenIndexByMCMHandle fo PMT registration failed: xconn[%d], status[%x]",
            h_media_connection,
            status);
    }
    else
    {
        /* SIM registers with MSM for notifications when new SCI assignment becomes current during Playback */
        status = MSM_INDEXER_RegisterAssignmentListener(pmt_index_handle,
                                                     fusion_wrapper_PMTAssignmentListener,
                                                     (MSM_INDEXER_USER_COOKIE)h_media_connection);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            XDEBUG_ERR1_2("MSM_INDEXER_RegisterAssignmentListener for PMT registration: xconn[%d], status[%x]",
                h_media_connection,
                status);
        }
    }

    return status;
}


void Fusion_Playback_CARange_Config(MCM_MEDIACONN_HANDLE h_media_connection,
                                                NDS_BYTE				pid_info_array_size,
            									CARNG_PID_INFO		   *pid_info)
{
    CARNG_STATUS   status_carng = CARNG_OK;

    status_carng =  CARNG_SessionConfig(f_carng_session_handle,
                                 h_media_connection,
                                 1,
                                 pid_info_array_size,
                                 pid_info);
}

static SYSTEM_STATUS Fusion_Wrapper_UnregisterForPMTNotification(MSM_INDEXER_HANDLE pmt_index_hdl)
{
    XDEBUG_DEFINE_FUNC_INFO("Fusion_Wrapper_UnregisterForPMTNotification");

    SYSTEM_STATUS status = MSM_DEVICEMAN_STATUS_ERROR;

    if(pmt_index_hdl != MSM_INDEXER_ILLEGAL_HANDLE)
    {
        status = MSM_INDEXER_UnRegisterAssignmentListener(pmt_index_hdl);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = MSM_INDEXER_CloseIndex(pmt_index_hdl);

            XDEBUG_TRACE1_1("status=0X%x",status);
        }

        pmt_index_hdl = MSM_INDEXER_ILLEGAL_HANDLE;
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS Fusion_Playback_Open(MCM_MEDIACONN_HANDLE h_media_connection,
                    XUCHAR         *vfile_locator,
                    char           *item_ext_info)
{

    SYSTEM_STATUS           status = MSM_DEVICEMAN_STATUS_OK;
    SYSTEM_STATUS           ret_status = MSM_DEVICEMAN_STATUS_OK;

    SYSTEM_STATUS statusSemaphore = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS statusMS        = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS statusMDI       = MSM_DEVICEMAN_STATUS_ERROR;
    CARNG_STATUS   status_carng = CARNG_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Open");

    status = SYSTEMLOCATOR_Create(vfile_locator,&source_locator);

    XDEBUG_TRACE1_5("hMC=0x%x, mc_type= %d, vfile_locator=%s, source_locator=%#x, status=0X%x",
        h_media_connection,
        MCM_MEDIACONN_TYPE_PLAYBACK,
        vfile_locator?vfile_locator:"NULL",
        source_locator,
        status);

    //megha: destinaiton locator is not required for playback connection; can pass NULL;
    statusMDI = MDI_DEVICEMAN_Open(h_media_connection, MCM_MEDIACONN_TYPE_PLAYBACK, source_locator, NULL);

    XDEBUG_TRACE1_3("MDI_DEVICEMAN_Open() returned status= 0X%x for hMC=0x%x, mc_type= %d",
        statusMDI,
        h_media_connection,
        MCM_MEDIACONN_TYPE_PLAYBACK);

    if (!SYSTEM_STATUS_IS_OK(statusMDI))
    {
        XDEBUG_ERR1_3("MDI_DEVICEMAN_Open hMC=0x%x "
                      "media connection type %d failed, Status code %#x ",
                     h_media_connection,
                     MCM_MEDIACONN_TYPE_PLAYBACK,
                     status);

        /* Update return status as the error received from sub-component */
        ret_status = statusMDI;
    }

    if (SYSTEM_STATUS_IS_OK(ret_status))
    {
        //megha: destinaiton locator is not required for playback connection; can pass nULL;
        statusMS = MS_DEVICEMAN_Open(h_media_connection,
                   0xffffffff,
                   MCM_MEDIACONN_TYPE_PLAYBACK,
                   source_locator,
                   NULL);

        XDEBUG_TRACE1_3("MS_DEVICEMAN_Open() returned status= 0X%x for hMC=0x%x, mc_type= %d",
            statusMS,
            h_media_connection,
            MCM_MEDIACONN_TYPE_PLAYBACK);

        if (!SYSTEM_STATUS_IS_OK(statusMS))
        {
            XDEBUG_ERR1_3("MS_DEVICEMAN_Open hMC=0x%x "
                  "media connection type %d failed, Status code %#x ",
                  h_media_connection,
                  MCM_MEDIACONN_TYPE_PLAYBACK,
                  status);
            /* Update return status as the error received from sub-component */
            ret_status = statusMS;
        }
        else
        {
           status_carng =  CARNG_SessionOpen(h_media_connection,
                                        CARNG_ACTIVITY_PLAYBACK,
                                        &f_carng_context_handle,
                                        &f_carng_session_handle);
            if(status_carng != CARNG_OK)
            {
                ret_status = MSM_DEVICEMAN_STATUS_ERROR;
            }


            XDEBUG_ERR1_2("CARNG_SessionOpen hMC=0x%x "
                  "CARNG_ACTIVITY_PLAYBACK, Status code %#x ",
                  h_media_connection,
                  status_carng);
        }
    }
    else
    {
        Fusion_MS_Notify_State(h_media_connection,
                 MS_STATUS_ERROR,
                 MS_ITEM_ERROR);

        GOTO EXIT;
    }

    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        /* In case one of the open actions failed, undo all opened actions in reverse order. */

        if(SYSTEM_STATUS_IS_OK(statusMDI))
        {
            statusMDI = MDI_DEVICEMAN_Close(h_media_connection);
            XDEBUG_TRACE1_1("MDI_DEVICEMAN_Close() returned status= %d",
                statusMDI);

            if (!SYSTEM_STATUS_IS_OK(statusMDI))
            {
                XDEBUG_ERR1_1("MDI_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);
            }
        }

        if(SYSTEM_STATUS_IS_OK(statusMS))
        {
            statusMS = MS_DEVICEMAN_Close(h_media_connection);

            XDEBUG_TRACE1_1("MS_DEVICEMAN_Close() returned status= %d",
                statusMS);

            if (!SYSTEM_STATUS_IS_OK(statusMS))
            {
                XDEBUG_ERR1_1("MS_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);
            }
        }
    }

EXIT:

    XDEBUG_TRACE1_3("MSM_DEVICEMAN_Open "
        "hMC=0x%x, mc_type=%#x, Ends with status[%#x] ",
        h_media_connection,
        MCM_MEDIACONN_TYPE_PLAYBACK,
        ret_status);

    return ret_status;
}


/*===========================================================================*/
void Fusion_Playback_Prepare(MCM_MEDIACONN_HANDLE h_media_connection, const char *item_ext_info)
{
    MSM_STATUS						 status = MSM_DEVICEMAN_STATUS_OK;
	XI64							download_position_in_mili;
	MSM_POSITION					position;
	xint64_t						x64_position;
	int32_t							ret;
    SYSTEM_STATUS statusMS        = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS statusMDI       = MSM_DEVICEMAN_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Prepare");


	XDEBUG_TRACE1_1("MSM_DEVICEMAN_Prepare "
            		"hMC=0x%x Starts... ",
            		h_media_connection);

    /*clear this variable for any value from the last prepare; donot really see the need to clear if we are
    sure that status on open index files will be received always before status on open chunk input device*/
    //f_prepare_status_open_index_files = MSM_DEVICEMAN_STATUS_OK;

	statusMS = MS_DEVICEMAN_Prepare(h_media_connection, MSM_MC_ACT_OPEN_INDEX_FILES, item_ext_info);

	XDEBUG_TRACE1_2("MSM_DEVICEMAN_Prepare "
            		"hMC=0x%x open index files status..%d. ",
            		h_media_connection,
            		statusMS);


	if (SYSTEM_STATUS_IS_OK(statusMS))
    {
        statusMS =  MS_DEVICEMAN_Prepare(h_media_connection, MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT, NULL);

		XDEBUG_TRACE1_2("MS_DEVICEMAN_Prepare configure chunk input hMC=0x%x  status%d",
						  h_media_connection, statusMS);
    }

}


SYSTEM_STATUS Fusion_Playback_SetSpeed(MCM_MEDIACONN_HANDLE	xcon,
			 XLONG		speed)

{
    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_SetSpeed");

	XDEBUG_TRACE1_2("hMC=0x%x SETSPEED=[%d]... ",
            		xcon, speed);

    MS_DEVICEMAN_SetSpeed(
        xcon,
        (int32_t)speed);
}

#if 0
SYSTEM_STATUS Fusion_Playback_SetPosition(XCONNECTION	xcon,
			 MS_POSITION position)

{
    MS_SP_REF_POINT fusion_ref_point = MS_SP_REF_POINT_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_SetPosition");


	XDEBUG_TRACE1_3("hMC=0x%x SETPOSITION= ref[%d]. position[%lu].. ",
            		xcon, position.fromWhere, position.offset);

    switch(position.fromWhere)
    {
        case MS_REF_POINT_START:
            fusion_ref_point = MS_SP_REF_POINT_ABS_START;
            break;
        case MS_REF_POINT_END:
            fusion_ref_point = MS_SP_REF_POINT_ABS_END;
            break;
        case MS_REF_POINT_CURRENT:
            fusion_ref_point = MS_SP_REF_POINT_CURRENT;
            break;
        default:
            fusion_ref_point = MS_SP_REF_POINT_INVALID;
            break;
    }

    if(fusion_ref_point != MS_SP_REF_POINT_INVALID)
    {
        MS_DEVICEMAN_SetPosition(
                xcon, fusion_ref_point, (xint64_t)position.offset);
    }
    else
    {
        XDEBUG_ERR1_2("hMC=0x%x SETPOSITION= ref[%d]. Not valid; hence failing setposition ",
                        xcon, position.fromWhere);
    }

}
#endif



SYSTEM_STATUS Fusion_Playback_SetPosition(MCM_MEDIACONN_HANDLE	xcon,
			 MS_POSITION position)

{
    MS_SP_REF_POINT fusion_ref_point = MS_SP_REF_POINT_INVALID;
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    MSM_POSITION msm_position;
    MSM_REF_POINT msm_ref_point;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_SetPosition");


	XDEBUG_TRACE1_3("hMC=0x%x SETPOSITION= ref[%d]. position[%lu].. ",
            		xcon, position.fromWhere, position.offset);

    switch(position.fromWhere)
    {
        case MS_REF_POINT_START:
            fusion_ref_point = MS_SP_REF_POINT_ABS_START;
            msm_ref_point = MSM_REF_POINT_VSTART;
            break;
        case MS_REF_POINT_END:
            fusion_ref_point = MS_SP_REF_POINT_ABS_END;
            msm_ref_point = MSM_REF_POINT_VEND;
            break;
        case MS_REF_POINT_CURRENT:
            fusion_ref_point = MS_SP_REF_POINT_CURRENT;
            msm_ref_point = MSM_REF_POINT_CURRENT;
            break;
        default:
            fusion_ref_point = MS_SP_REF_POINT_INVALID;
            msm_ref_point = MSM_REF_POINT_UNDEF;
            break;
    }

    if(fusion_ref_point != MS_SP_REF_POINT_INVALID)
    {
            if(source_locator!=NULL)
            {
                msm_position.vfile_offset_msec.offset = (xint64_t)position.offset;
                msm_position.vfile_offset_msec.relative_to = msm_ref_point;

                status = MSM_MFS_VFile_Convert(source_locator,
                                               MSM_UNIT_V_OFFSET,
                                               msm_ref_point,
                                               MSM_UNIT_ABS_POSITION,
                                               MSM_REF_POINT_VSTART,
                                               &msm_position);

                XDEBUG_TRACE1_4("hMC=0x%x SETPOSITION= msm_ref_point[%d]. vfile offset position[%lu]. ABS abs_position[%lu] ",
                                xcon, msm_ref_point, (XULONG)msm_position.vfile_offset_msec.offset,
                                (XULONG)msm_position.abs_position_msec);

        MS_DEVICEMAN_SetPosition(
                        xcon, fusion_ref_point, msm_position.abs_position_msec);
            }
    }
    else
    {
        XDEBUG_ERR1_2("hMC=0x%x SETPOSITION= ref[%d]. Not valid; hence failing setposition ",
                        xcon, position.fromWhere);
    }
    return status;
}



SYSTEM_STATUS Fusion_Playback_GetDuration(XUCHAR         *vfile_locator, XLONG* pDuration)

{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;
    xint64_t duration_64bit = 0;
    SYSTEMLOCATOR_Handle vfile_locator_handle = NULL;
    MSM_MFS_VFILE_HANDLE               vFile_handle;
    MSM_VFILE_POSITION       vfile_start = {0};
    MSM_VFILE_POSITION       vile_end = {0};

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_GetDuration");

    //null check
    *pDuration = 0;

    status = SYSTEMLOCATOR_Create(vfile_locator,&vfile_locator_handle);

    //MSM_MFS_Vfile_Open(vfile_locator_handle, E_MSM_MFS_FILE_PERMISSION_READ, &vFile_handle);

    //MSM_MFS_Vfile_GetStart(vFile_handle, MSM_REF_POINT_VSTART,&vfile_start);
    //MSM_MFS_Vfile_GetEnd(vFile_handle, MSM_REF_POINT_VSTART,&vile_end);

    status = MSM_MFS_Vfile_GetDuration_By_Locator(vfile_locator_handle, &duration_64bit);

   *pDuration = XI64Low(&duration_64bit);

    XDEBUG_TRACE1_2("MSM_MFS_Vfile_GetDuration_By_Locator returned duration:[%lu] status=0x%x",*pDuration , status);


    if(vfile_locator_handle != NULL)
    {
        SYSTEMLOCATOR_Delete(vfile_locator_handle);
    }

    return status;

}



SYSTEM_STATUS Fusion_Playback_GetPosition(MCM_MEDIACONN_HANDLE xcon)

{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_GetPosition");

    XDEBUG_TRACE1_1("hMC=0x%x",xcon);

    status = MS_DEVICEMAN_GetPosition(xcon);

    XDEBUG_TRACE1_2("MS_DEVICEMAN_GetPosition for hMC=0x%x returned status=0x%x",xcon,status);
    return status;

}


SYSTEM_STATUS Fusion_Playback_Stop(MCM_MEDIACONN_HANDLE xcon)

{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_NOT_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_Stop");

    XDEBUG_TRACE1_1("hMC=0x%x",xcon);

    status = MS_DEVICEMAN_Stop(xcon);

    XDEBUG_TRACE1_2("MS_DEVICEMAN_Stop for hMC=0x%x returned status=0x%x",xcon,status);

    if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_Free(xcon,
                        MSM_MC_ACT_OPEN_INDEX_FILES)))
    {
        XDEBUG_ERR1_2("MDI_DEVICEMAN_Free hMC=0x%x activity %d failed ",
                  xcon,
                  MSM_MC_ACT_OPEN_INDEX_FILES);
        status = SYSTEMOBJECT_STATUS_NOT_OK;
    }

    return status;

}

SYSTEM_STATUS Fusion_Playback_Close(MCM_MEDIACONN_HANDLE xcon)

{
    SYSTEM_STATUS statusMS        = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS statusMDI       = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS status          = SYSTEMOBJECT_STATUS_NOT_OK;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_Close");

    XDEBUG_TRACE1_1("hMC=0x%x",xcon);

    if(is_carange_config_done)
    {
        statusMS = MS_DEVICEMAN_Free(xcon,MSM_MC_ACT_BUFFER_STREAM);
        is_carange_config_done = false;
    }

    status = Fusion_Wrapper_UnregisterForPMTNotification(pmt_index_handle);

    XDEBUG_TRACE1_1("Fusion_Wrapper_UnregisterForPMTNotification returned status=0x%x",status);

    statusMS = MS_DEVICEMAN_Free(xcon,MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT);

    XDEBUG_TRACE1_2("MS_DEVICEMAN_Free "
                    "hMC=0x%x open index files status..%d. ",
                    xcon,
                    statusMS);

    statusMS =  MS_DEVICEMAN_Free(xcon, MSM_MC_ACT_OPEN_INDEX_FILES);

    XDEBUG_TRACE1_2("MS_DEVICEMAN_Free configure chunk input hMC=0x%x  status%d",
                      xcon, statusMS);

    CARNG_SessionClose(f_carng_session_handle);

    statusMDI = MDI_DEVICEMAN_Close(xcon);

    XDEBUG_TRACE1_2("MDI_DEVICEMAN_Close() for hMC=0x%x returned status= 0x%x",xcon,statusMDI);

    if((SYSTEM_STATUS_IS_OK(statusMS)) && (SYSTEM_STATUS_IS_OK(statusMDI)))
    {
        status  = SYSTEMOBJECT_STATUS_OK;
    }

    if(source_locator != NULL)
    {
        SYSTEMLOCATOR_Delete(source_locator);
        source_locator = NULL;
    }

    return status;
}

MS_STATUS Fusion_Playback_ItemConfigComponent(MCM_MEDIACONN_HANDLE xcon,
                                                MS_COMPONENT_CONFIG_OPERATION operation,
                                                MS_COMPONENT_TYPE component,
                                                MS_COMPONENT_PARAMS_BAG *p_component_params_bag)

{
    SYSTEM_STATUS status = SYSTEMOBJECT_STATUS_OK;
    SYSTEM_STATUS tmp_status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMOBJECT_HANDLE MsoClonedObjectHandle1,MsoClonedObjectHandle2;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_ItemConfigComponent");

    XDEBUG_TRACE1_3("MS_DEVICEMAN_ItemConfigComponent "
                    "hMC:0x%x operation:%d component:%d",
                    xcon,
                    operation,
                    component);

    status = MS_DEVICEMAN_ItemConfigComponent(xcon, operation, component, p_component_params_bag);


    XDEBUG_TRACE1_1("EXIT: status=0x%x ",status);

    return ((SYSTEM_STATUS_IS_OK(status))?MS_STATUS_OK:MS_STATUS_ERROR);
}

MS_STATUS Fusion_Playback_ItemControlComponent(MCM_MEDIACONN_HANDLE         xcon,
					   XBOOL               isEnabled,
					   MS_COMPONENT_TYPE   component)
{
    SYSTEM_STATUS status        = MSM_DEVICEMAN_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_ItemControlComponent");

    XDEBUG_TRACE1_3("MS_DEVICEMAN_ItemControlComponent "
                    "hMC:0x%x isEnabled:%d component:%d status:0X%x ",
                    xcon,
                    isEnabled,
                    component);

    status = MS_DEVICEMAN_ItemControlComponent(xcon, isEnabled, component);

    XDEBUG_TRACE1_1("EXIT: status=0x%x ",status);

    return ((SYSTEM_STATUS_IS_OK(status))?MS_STATUS_OK:MS_STATUS_ERROR);

}

void Fusion_Playback_Run(MCM_MEDIACONN_HANDLE h_media_connection)
{
    SYSTEM_STATUS statusMS        = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS statusMDI       = MSM_DEVICEMAN_STATUS_ERROR;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_Run");


	XDEBUG_TRACE1_1("Fusion_Playback_Run "
            		"hMC=0x%x Starts... ",
            		h_media_connection);

    statusMS = MS_DEVICEMAN_Run(h_media_connection);

    if (!SYSTEM_STATUS_IS_OK(statusMS))
    {
        XDEBUG_ERR1_1("Fusion_Playback_Run hMC=0x%x failed ",
                  h_media_connection);

    }
    else
    {
        statusMDI = MDI_DEVICEMAN_Run(h_media_connection, NULL);
        if (!SYSTEM_STATUS_IS_OK(statusMDI))
        {
            XDEBUG_ERR1_1("MDI_DEVICEMAN_Run hMC=0x%x failed ",
                      h_media_connection);

        }
    }
}

/* -------------------------------------------------------------------------- *
 *                        *** MSO Creation Methods ***                        */

/* === SCI and child MSOs === */

/** @link FUSION_MSO_CreateSCI() FUSION_MSO_CreateSCI() @endlink */
SYSTEM_STATUS FUSION_MSO_CreateSCI(uint32_t               prog_id,
                                   uint32_t               pcr_tpid,
                                   uint32_t               service_status,
                                   void                  *p_ext_info,
                                   SYSTEMOBJECT_HANDLE   *p_h_mso)

{
    SYSTEM_STATUS      status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEM_STATUS   so_status;
    uint32_t        sysobj_pcr_tpid;

    XDEBUG_DEFINE_FUNC_INFO("FUSION_MSO_CreateSCI");

    XDEBUG_TRACE1_3("CreateSCI(prog=0x%08X tpid=0x%08X, svcst=0x%08X)",
                     prog_id,
                     pcr_tpid,
                     service_status);

    sysobj_pcr_tpid = ((pcr_tpid != SIM_TPID_INVALID) ? (pcr_tpid) : (SYSTEMOBJECT_SCI_PCRTPID_INVALID));

    /* Create an SCI object */
    so_status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, p_h_mso);
    if (so_status != SYSTEMOBJECT_STATUS_OK)
    {
        XDEBUG_ERR1_1("SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI)=0x%08X", so_status);
    }
    else
    {
        /* Set the MSO fields */
        if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                 SYSTEMOBJECT_SCI_PROPID_I_PROGID,
                                                 prog_id
                                                )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_PROGID, %u)=0x%08X", prog_id, so_status);
        }
        else if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                      SYSTEMOBJECT_SCI_PROPID_I_PCRTPID,
                                                      sysobj_pcr_tpid
                                                     )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_PCRTPID, %u)=0x%08X", pcr_tpid, so_status);
        }
        else if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                      SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS,
                                                      service_status
                                                     )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, %u)=0x%08X", service_status, so_status);
        }
#if 0
        else if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                      SYSTEMOBJECT_SCI_PROPID_I_VERSION,
                                                      pmt_version
                                                     )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_VERSION, %u)=0x%08X", pmt_version, so_status);
        }

        else if (NULL != p_ext_info)
        {
            status = SYSTEMOBJECT_STATUS_OK;

            if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                     SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY,
                                                     ((FUSION_EXT_SERVICE_INFO *)p_ext_info)->streaming_policy
                                                     )) != SYSTEMOBJECT_STATUS_OK)
            {
                XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY, %u)=0x%08X", ((FUSION_EXT_SERVICE_INFO *)p_ext_info)->streaming_policy, so_status);
                status = SYSTEMOBJECT_STATUS_NOT_OK;
            }
            else
            {
                XDEBUG_TRACE1_1("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY, %d)=",((FUSION_EXT_SERVICE_INFO *)p_ext_info)->streaming_policy );
            }

            if (SIM_INVALID_PMT_TPID != ((FUSION_EXT_SERVICE_INFO *)p_ext_info)->pmt_tpid)
            {
                if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                         SYSTEMOBJECT_SCI_PROPID_I_PMTTPID,
                                                         ((FUSION_EXT_SERVICE_INFO *)p_ext_info)->pmt_tpid
                                                         )) != SYSTEMOBJECT_STATUS_OK)
                {
                    XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_PMTTPID, %u)=0x%08X", ((FUSION_EXT_SERVICE_INFO *)p_ext_info)->pmt_tpid, so_status);
                    status = SYSTEMOBJECT_STATUS_NOT_OK;
                }
                else
                {
                    XDEBUG_TRACE1_1("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_PMTTPID, %d)=",((FUSION_EXT_SERVICE_INFO *)p_ext_info)->pmt_tpid );
                }
            }
        }
#endif
        else
        {
            if ((so_status = SYSTEMOBJECT_SetInteger(*p_h_mso,
                                                     SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY,
                                                     SYSTEMOBJECT_SCI_STREAMING_POLICY_UNDEF
                                                    )) != SYSTEMOBJECT_STATUS_OK)
            {
                XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY, %u)=0x%08X", SYSTEMOBJECT_SCI_STREAMING_POLICY_UNDEF, so_status);
            }
            else
            {
                XDEBUG_TRACE1_0("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SCI_PROPID_I_STREAMING_POLICY = SYSTEMOBJECT_SCI_STREAMING_POLICY_UNDEF)");
                status = SYSTEMOBJECT_STATUS_OK;
            }
        }


        /* Housekeeping */
        if (status != SYSTEMOBJECT_STATUS_OK)
        {
            if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_Delete(*p_h_mso))
            {
                XDEBUG_WARN1_0("SYSTEMOBJECT_Delete() FAILED");
            }
            *p_h_mso = SYSTEMOBJECT_HANDLE_INVALID;
        }
    }

    return status;
}



/** @link FUSION_MSO_CreateESI() FUSION_MSO_CreateESI() @endlink */
SYSTEM_STATUS FUSION_MSO_CreateESI(uint32_t         component_id,
                             uint32_t               stream_type,
                             uint32_t               es_tpid,
                             SYSTEMOBJECT_HANDLE    h_parent_sci_mso,
                             SYSTEMOBJECT_HANDLE   *p_h_mso)
{
    SYSTEM_STATUS          status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEM_STATUS       so_status;
    SYSTEMOBJECT_HANDLE h_mso = SYSTEMOBJECT_HANDLE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("FUSION_MSO_CreateESI");

    XDEBUG_TRACE1_3("FUSION_MSO_CreateESI(CompId=0x%08X stream=0x%08X es tpid=0x%08X)",
                     component_id,
                     stream_type,
                     es_tpid);

    /* Create an ESI object */
    so_status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI, &h_mso);
    if (so_status != SYSTEMOBJECT_STATUS_OK)
    {
        XDEBUG_ERR1_1("SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI)=0x%08X", so_status);
    }
    else
    {
        /* Set the MSO fields */
        if ((so_status = SYSTEMOBJECT_SetInteger(h_mso,
                                                 SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID,
                                                 component_id
                                                )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_ESI_PROPID_I_COMPONENT_ID, %u)=0x%08X", component_id, so_status);
        }
        else if ((so_status = SYSTEMOBJECT_SetInteger(h_mso,
                                                      SYSTEMOBJECT_ESI_PROPID_I_TYPE,
                                                      stream_type
                                                     )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_ESI_PROPID_I_TYPE, %u)=0x%08X", stream_type, so_status);
        }
        else if ((so_status = SYSTEMOBJECT_SetInteger(h_mso,
                                                      SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
                                                      es_tpid
                                                     )) != SYSTEMOBJECT_STATUS_OK)
        {
            XDEBUG_ERR1_2("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_ESI_PROPID_I_ESTPID, %u)=0x%08X", es_tpid, so_status);
        }
        else if (h_parent_sci_mso != SYSTEMOBJECT_HANDLE_INVALID)
        {
            /* Add this MSO to the parent MSO */
            if ((so_status = SYSTEMOBJECT_AddChild(h_parent_sci_mso,
                                                   h_mso
                                                  )) != SYSTEMOBJECT_STATUS_OK)
            {
                XDEBUG_ERR1_1("SYSTEMOBJECT_AddChild()=0x%08X", so_status);
            }
            else
            {
                status = SYSTEMOBJECT_STATUS_OK;
            }
        }
        else
        {
            status = SYSTEMOBJECT_STATUS_OK;
        }

        /* Housekeeping */
        if (status != SYSTEMOBJECT_STATUS_OK)
        {
            if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_Delete(h_mso))
            {
                XDEBUG_WARN1_0("SYSTEMOBJECT_Delete() FAILED");
            }
            h_mso = SYSTEMOBJECT_HANDLE_INVALID;
        }
    }

    /* Return the handle to the enw MSO if the caller supplied p_h_mso */
    if (p_h_mso != NULL)
    {
        *p_h_mso = h_mso;
    }

    return status;
}

static USHORT ProcessEsHeader(UBYTE *section, USHORT *bits_processed, USHORT*es_info_length)
{
  USHORT pid;

  bits_processed[0] += BITS_RESERVED_3;
  pid = RetrieveShortBitsFromSection(section, bits_processed, BITS_PID);
  bits_processed[0] += BITS_RESERVED_4;
  es_info_length[0] = RetrieveThreeNibblesFromSection(section, bits_processed);
  es_info_length[0] = (USHORT)(bits_processed[0] + (es_info_length[0] * BITS_IN_BYTE));

  return(pid);
}

SYSTEM_STATUS FUSION_Create_PMT_Object(const uint8_t       *p_section_data,
                                       SYSTEMOBJECT_HANDLE *p_h_sci_mso)
{
    SYSTEM_STATUS      status = SYSTEMOBJECT_STATUS_NOT_OK;
    uint16_t           bits_processed = 0u;
    PMT_HEADER         pmt_head = { 0, 0, 0, 0 };
    SYSTEMOBJECT_HANDLE h_esi_mso;
    USHORT              es_pid = 0xFFFF;
    USHORT              es_info_length = 0;
    UBYTE               stream_type = 0X00;
    uint32_t            es_component_id;
    uint32_t            systemobject_stream_type = SIM_MPEG_ST_INVALID_STREAM;
    uint32_t            pid_indx = 0;
    DESCRIPTOR_HEAD     desc;

    XDEBUG_DEFINE_FUNC_INFO("FUSION_Create_PMT_Object");

    do
    {
        if((p_section_data == NULL) || (p_h_sci_mso == NULL))
        {
            break;
        }

        /* Extract the header and create SCI object */
        ExtractPmtHeader(p_section_data,&bits_processed,&pmt_head);

        XDEBUG_TRACE1_4("end_of_section:%d,service_id:%d,pcr_pid:%d,end_of_program_info:%d",
            pmt_head.end_of_section,
            pmt_head.service_id,
            pmt_head.pcr_pid,
            pmt_head.end_of_program_info);

        bits_processed = pmt_head.end_of_program_info;

        FUSION_MSO_CreateSCI(pmt_head.service_id,
                             pmt_head.pcr_pid,
                             SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE,
                             NULL,
                             p_h_sci_mso);

        /* Process the section data and create ESI object */
        while( bits_processed < pmt_head.end_of_section )
        {
            stream_type = RetrieveByteFromSection(p_section_data, &bits_processed);
            es_pid = ProcessEsHeader(p_section_data, &bits_processed, &es_info_length);

            XDEBUG_TRACE1_2("stream_type:%d,es_pid:%d",
                stream_type,
                es_pid);

            switch(stream_type)
            {
                case SIM_MPEG_ST_MPEG_1_AUDIO:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_AUDIO;
                    break;

                case SIM_MPEG_ST_MPEG_1_VIDEO:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_VIDEO;
                    break;

                case SIM_MPEG_ST_MPEG_2_AUDIO:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO;
                    break;

                case SIM_MPEG_ST_MPEG_2_VIDEO:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO;
                    break;

                case SIM_MPEG_ST_MPEG_2_AUDIO_AAC:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AAC;
                    break;

                case SIM_MPEG_ST_MPEG_4_AUDIO:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_AUDIO;
                    break;

                case SIM_MPEG_ST_MPEG_4_VIDEO:
                case SIM_MPEG_ST_MPEG_4_VIDEO_AVC:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO;
                    break;

                case SIM_MPEG_ST_PRIVATE_SECTIONS:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_PRIVATE_SECTIONS;
                    break;

                case SIM_MPEG_ST_DSMCC_DATA:
                    systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_DSMCC_CAROUSEL;
                    break;


                case SIM_MPEG_ST_STREAM_PRIVATE_DATA:
                    while ( bits_processed < es_info_length )
                    {
                        ExtractDescriptorHeader(p_section_data, &bits_processed, &desc);

                        if((desc.tag == DT_AC3_DVB_AUDIO_STREAM) || (desc.tag == DT_AC3_PLUS_DVB_AUDIO_STREAM))
                        {
                            systemobject_stream_type = SYSTEMOBJECT_ESI_STREAM_TYPE_AC3_AUDIO;
                        }
                        else
                        {
                            systemobject_stream_type = 0u; /* 0 is not used by the SYSTEMOBJECT_ESI_STREAM_TYPE_* definitions */
                        }

                        bits_processed = desc.end_of_descriptor;
                    }

                    break;

                default:
                    systemobject_stream_type = 0u; /* 0u is not used by the SYSTEMOBJECT_ESI_STREAM_TYPE_* definitions */
                    XDEBUG_ERR1_1("Unhandled streamtype[%d]", stream_type);
                    break;
            }

            /* The ES Component ID is made up of the ES TPID and the stream type.
               The upper 16-bits are the stream type and the lower 16-bits are
               the TPID (well, the lower 13-bits actually). */
            es_component_id = SIM_MPEG_PMT_MAKE_ES_COMPONENT_ID(es_pid, stream_type);

            status = FUSION_MSO_CreateESI(es_component_id,
                                       systemobject_stream_type,
                                       es_pid,
                                       SYSTEMOBJECT_HANDLE_INVALID,
                                       &h_esi_mso);

            /* Add the ESI to the SCI */
            status = SYSTEMOBJECT_AddChild(*p_h_sci_mso, h_esi_mso);
            if (status != SYSTEMOBJECT_STATUS_OK)
            {
                XDEBUG_ERR1_1("SYSTEMOBJECT_AddChild()=0x%08X", status);

                status = SYSTEMOBJECT_Delete(h_esi_mso);
                if (status != SYSTEMOBJECT_STATUS_OK)
                {
                    XDEBUG_ERR1_1("SYSTEMOBJECT_Delete()=0x%08X", status);
                }
            }

            bits_processed = es_info_length;
            pid_indx++;
        }
    }while(XFALSE);

    XDEBUG_TRACE1_1("status:0x%08X",status);

    return status;
}

XBOOL IsESPIDAlreadyProcessed(CARNG_PID_INFO *pCarangePidInfo, UBYTE pid_idx, USHORT current_pid)
{
    XDEBUG_DEFINE_FUNC_INFO("IsESPIDAlreadyProcessed");
    bool is_processed = false;
    UBYTE pid_count = 0;

    if(pid_idx > 0)
    {
        pid_count = pid_idx - 1;
        while(pid_count > 0)
        {
            XDEBUG_TRACE1_2("pid_count:%d pid:%d",pid_count,pCarangePidInfo[pid_count].pid);
            if(pCarangePidInfo[pid_count].pid == current_pid)
            {
                is_processed = true;
                break;
            }
            pid_count--;
        }
    }
    XDEBUG_TRACE1_2("current_pid:%d is_processed:%d",current_pid,is_processed);

    return is_processed;
}

void Fusion_Playback_UpdateESInfo(ULONG xconn, USHORT *elementary_pids)
{
    CARNG_PID_INFO carange_pid_info[CARNG_MAX_PID_NUM_PER_SESSION];
    UBYTE idx = 0,num_of_pids = 0;

    XDEBUG_DEFINE_FUNC_INFO("Fusion_Playback_UpdateESInfo");

    for(idx = 0; (elementary_pids[idx] != NOT_PRESENT); idx++)
    {
        XDEBUG_TRACE1_2("%d) es_pid:%lu",idx, elementary_pids[idx]);

        /* Blocking the same pid to process more than once
        For eg: same pid will be coming twice for teletext magazine with teletext subtitle */
        if(IsESPIDAlreadyProcessed(carange_pid_info,num_of_pids,elementary_pids[idx]) == false)
        {
            carange_pid_info[num_of_pids].pid = elementary_pids[idx];
            carange_pid_info[num_of_pids].ecm_pid = 0xFFFFFFFF; // same as CARNG_INTERNAL_INVALID_PID
            carange_pid_info[num_of_pids].stream_action = CARNG_STREAM_ADDED;
            num_of_pids++;
        }
    }

    /*
     * Pass only the selected PIDs to CARange for ca range config.
     * Do not call Fusion_Playback_CARange_Config() from fusion_wrapper_PMTAssignmentListener() as
     * that will pass all the available PIDs to CARange but verifier will authorise only the PIDs
     * selected in EnableService()
     */
    Fusion_Playback_CARange_Config(xconn, num_of_pids, carange_pid_info);
}
#if 0



static void handleDevicemanMSActivityResponseListener(MCM_MEDIACONN_HANDLE h_media_connection,
						 MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
						 MSM_DEVICEMAN_Activity activity,
						 MSM_DEVICEMAN_STATUS status)
{
    MSM_STATUS			msm_status = MSM_STATUS_OK;
    MSM_DISPATCHER_MSG	message;
	MSM_DEVICEMAN_ACTIVE_CONNECTION    *pActive_connections;
	XBOOL				notify_client = XTRUE;

    XDEBUG_DEFINE_FUNC_INFO("DevicemanMSActivityResponseListener");


	/*
	  For those connection types MDI is not involved
	  Just notify dispatcher thread about operation completion
	*/
    if ((activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_STOP) &&
		(IS_MDI_INVOLVED_IN_MC(pActive_connections->mc_type)))
    {
    	if(SYSTEM_STATUS_IS_OK(msm_status))
    	{
			/* Save status codes - in order to returning it to the MCM
			    using MDI_DEVICEMAN_Stop callback */
			pActive_connections->status 		= status;
			pActive_connections->activity		= activity;
			pActive_connections->activity_type	= activity_type;
    	}
		if(pActive_connections->is_mdi_run == XTRUE)
		{
		/* IN stop state, MDI should be called only after MS was completed */
        msm_status = MDI_DEVICEMAN_Stop(h_media_connection);
			pActive_connections->is_mdi_run = XFALSE;
			notify_client = XFALSE;
		}

    }
    else
	{
		/* In case a failure occurs during MS_DEVICEMAN_Run, we need to
		    1. Stop the running MDI
		    2. Call the MCM callback after closing the MDI with the MS status code */
        if(	(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_RUN)
		    &&	(!SYSTEM_STATUS_IS_OK(status))
		    &&	(IS_MDI_INVOLVED_IN_MC(pActive_connections->mc_type)))
        {
			/* Save status codes - in order to returning it to the MCM
		    	    using MDI_DEVICEMAN_Stop callback */
			if(SYSTEM_STATUS_IS_OK(msm_status))
			{
				pActive_connections->status			= status;
				pActive_connections->activity		= activity;
				pActive_connections->activity_type	= activity_type;
			}

			/* Stop MDI sub-component */
			if(pActive_connections->is_mdi_run == XTRUE)
			{
				/* IN stop state, MDI should be called only after MS was completed */
				msm_status = MDI_DEVICEMAN_Stop(h_media_connection);
				pActive_connections->is_mdi_run = XFALSE;
				notify_client = XFALSE;
			}
		}
		else if((activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_FREE) 	&&
				(activity == MSM_MC_ACT_OPEN_INDEX_FILES))
		{
			/* Call to MDI to FREE with activity OPEN_INDEX_FILES only after MS was called and returned with this activity */
			if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_Free(h_media_connection,activity)))
			{
				XDEBUG_ERR1_2("MDI_DEVICEMAN_Free hMC=0x%x activity %d failed ",
					h_media_connection,
					activity);
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
			notify_client = XFALSE;
		}
        else
		{
			if(!SYSTEM_STATUS_IS_OK(msm_status) && SYSTEM_STATUS_IS_OK(status))
			{
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}


			if( notify_client == XTRUE)
			{

				message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
				message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
				message.message_data.notify_deviceman.activity_type			= activity_type;
				message.message_data.notify_deviceman.activity				= activity;
				message.message_data.notify_deviceman.status				= status;

				if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
				{
					XDEBUG_ERR1_4("DevicemanMSActivityResponseListener hMC=0x%x activity type %d "
								  "activity %d status %d failed to send message to dispatcher task ",
								  h_media_connection,
								  activity_type,
								  activity,
								  status);
				}
			}
        }
    }

    return;
}
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Run(MCM_MEDIACONN_HANDLE h_media_connection)
{
    MSM_STATUS			status = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION  *pActiveCon;


    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Run");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		status = MSM_DEVICEMAN_STATUS_NOT_READY;
		GOTO EXIT;
	}



	MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Run "
	   "hMC=0x%x, Starts... ",
		h_media_connection);

	status = getActiveConContext(h_media_connection, &pActiveCon);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		return MSM_DEVICEMAN_STATUS_ERROR;
	}

	pActiveCon->is_run_in_progress = XTRUE;
	if(!IS_MDI_INVOLVED_IN_MC(pActiveCon->mc_type))
	{
		/*
	  	  MDI isn't involved in STREAM_FROM_HTTP connection or in OTT_ABR_LIVE connection
		*/
		if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_Run(h_media_connection,
												 &pActiveCon->param_bag)))
		{
			XDEBUG_ERR1_1("MS_DEVICEMAN_Run hMC=0x%x failed ",
					  h_media_connection);
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}
	}
	else
	{
		pActiveCon->is_mdi_run = XTRUE;
		/* In run - MS should be called after the MDI complete the run state */
		if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_Run(h_media_connection,
													&pActiveCon->param_bag)))
		{
			XDEBUG_ERR1_1("MDI_DEVICEMAN_Run hMC=0x%x failed ",

					  h_media_connection);
			status = MSM_DEVICEMAN_STATUS_ERROR;
			pActiveCon->is_mdi_run = XFALSE;
		}
	}

	if ( !SYSTEM_STATUS_IS_OK(status) )
	{
		/* Error occured while trying to initiate the async move to run */
		pActiveCon->is_run_in_progress = XFALSE;
	}

EXIT:
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Stop(MCM_MEDIACONN_HANDLE h_media_connection)
{
    MSM_STATUS						 status = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION  *pActiveCon = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Stop");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		status = MSM_DEVICEMAN_STATUS_NOT_READY;
		GOTO EXIT;
	}

	/* if running is in progress, postponed stop till running completoin */
	status = getActiveConContext(h_media_connection, &pActiveCon);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		if(pActiveCon->mc_type == MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD)
		{
			status =  DLI_DEVICEMAN_Stop(h_media_connection);
			XDEBUG_CHECK_STATUS(status,("DLI_DEVICEMAN_Stop failed,(hMC=0x%x)", h_media_connection));
		}
		if (pActiveCon->is_run_in_progress == XTRUE)
		{



			pActiveCon->is_stop_postponed = XTRUE;
			MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Stop - postponed since "
				"Running is in progress,hMC=0x%x ",
				h_media_connection);
		}
		else
		{
			MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Stop "
				"hMC=0x%x, Starts... ",
				h_media_connection);

		    /* In stop - MDI should be called after the MS complete the stop state */
		    sendMSDevicemanStop(h_media_connection);
		}
	}
	else
	{
		/* Keep misra happy */
		XDEBUG_ERR1_1("getActiveConContext failed, hMC=0x%x ", h_media_connection);
	}

EXIT:
    return status;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Free(MCM_MEDIACONN_HANDLE h_media_connection,
				 MSM_DEVICEMAN_Activity activity)
{
    MSM_STATUS							status = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION	    *pActive_connections;
	MS_EXPORT_STATUS					ms_status = MS_EXPORT_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Free");
	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		status = MSM_DEVICEMAN_STATUS_NOT_READY;
		GOTO EXIT;
	}

	MSM_MILESTONE_DBG_2("MSM_DEVICEMAN_Free "
	   "hMC=0x%x, activity=%#x,Starts... ",
		h_media_connection,
		activity);

	status = getActiveConContext(h_media_connection, &pActive_connections);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		XDEBUG_ERR1_1("getActiveConContext failed, hMC=0x%x",h_media_connection);
		return MSM_DEVICEMAN_STATUS_ERROR;
	}

	if (pActive_connections->is_prepare_in_progress == XTRUE)
	{
		pActive_connections->is_free_postponed 	= XTRUE;
		pActive_connections->postponed_activity	= activity;

		MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Free - postponed since "
			"Prepare is in progress,hMC=0x%x ",
			h_media_connection);
		GOTO EXIT;
	}

	if (activity == MSM_MC_ACT_OPEN_INDEX_FILES)
	{
		/* For the case of play NFF to HTTP, destroy the NFF file */
		if (pActive_connections->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP)
		{
			status = MSM_DeviceMan_HandleDestroyExportNFF (h_media_connection);
			if (!SYSTEM_STATUS_IS_OK(status))
			{
				XDEBUG_ERR1_1("MSM_DeviceMan_HandleDestroyExportNFF failed, hMC=0x%x",h_media_connection);
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
			/* In any case, exit the function, it is agreed that in this mcon type and activity - MDI and MS are not notified */
			GOTO EXIT;
		}


		if (pActive_connections->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
		{
			/* For the case of play NFF from HTTP, need to destroy MS resources, mark that we called the destroy */
			pActive_connections->NeedToCallMS_IMPORT_DestroyResources = XFALSE;
			ms_status = MS_IMPORT_DestroyResources((MS_EXPORT_CONN)(pActive_connections->h_media_connection),MS_IMPORT_DestroyResources_Completed_Callback_Function);
			if(ms_status != MS_EXPORT_STATUS_OK)
			{
				XDEBUG_ERR1_2("MS_IMPORT_DestroyResources failed, hMC=0x%x, ms_status=0x%x", h_media_connection, ms_status);
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
			/* Exit always, as in case of error - return error to MCM, otherwise - we are waiting for MS callback to proceed */
			GOTO EXIT;
		}

		if(pActive_connections->mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP)
		{
			/* For the case of play Smooth streaming from HTTP, we will do nothing,just notifiy to MCM */
			notifyFreedToMCM(h_media_connection,MSM_DEVICEMAN_STATUS_OK);
			if (!SYSTEM_STATUS_IS_OK(status))
			{
				XDEBUG_ERR1_1("notifyFreedToMCM failed, hMC=0x%x",h_media_connection);
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
			/* Exit always, as in case of error - return error to MCM, otherwise - we are waiting for MS callback to proceed */
			GOTO EXIT;
		}
	}

    /* No shared activities */
    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
		/* calling free with this activity, firstly to MS and in the MS calback, call to MDI */
		sendMSDevicemanFree(h_media_connection, activity);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    /* Metadata activity */
	    if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_Free(h_media_connection,
							activity)))
	    {
			XDEBUG_ERR1_2("MDI_DEVICEMAN_Free hMC=0x%x activity %d failed ",
					  h_media_connection,
					  activity);
			status = MSM_DEVICEMAN_STATUS_ERROR;
	    }
	    break;
	default:
	    XDEBUG_ERR1_2("MSM_DEVICEMAN_Free hMC=0x%x activity %d not MSM activity ",
			  h_media_connection,
			  activity);
	    status = MSM_DEVICEMAN_STATUS_ERROR;
	    break;
    }


EXIT:
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Close(MCM_MEDIACONN_HANDLE h_media_connection)
{
	MSM_STATUS							ret_status = MSM_DEVICEMAN_STATUS_OK;
    MSM_STATUS							status;
	MSM_DEVICEMAN_ACTIVE_CONNECTION    *pActive_connections;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_Close");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		ret_status = MSM_DEVICEMAN_STATUS_NOT_READY;
		GOTO EXIT;
	}

	MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Close "
	   "hMC=0x%x,   Starts... ",
		h_media_connection);

    /* If getActiveConContext() fails then pActive_connections will be NULL, so check pActive_connections != NULL before using it. */
	status = getActiveConContext(h_media_connection, &pActive_connections);

	/* If status is OK then pActive_connections will not be null. */
	if ( SYSTEM_STATUS_IS_OK(status) && (pActive_connections->NeedToCallMS_IMPORT_DestroyResources == XTRUE) )
	{
		/* This means that there was a problem in preparation the mcon, MS_ResourcesAllocated but not destroyed, try to destroy it now */
		(void)MS_IMPORT_DestroyResources((MS_EXPORT_CONN)h_media_connection, MS_IMPORT_DestroyResources_Completed_Callback_Function_Kipul);
		pActive_connections->NeedToCallMS_IMPORT_DestroyResources = XFALSE;
	}

    /* calling the sub-components */
    sendMSDevicemanClose(h_media_connection);

	/*
	  Call MDI to close the connection only for MDI-involved connection types
	*/
	if ( (pActive_connections != NULL) && (IS_MDI_INVOLVED_IN_MC(pActive_connections->mc_type)))
	{
		status = MDI_DEVICEMAN_Close(h_media_connection);

		if (!SYSTEM_STATUS_IS_OK(status))
		{
			XDEBUG_ERR1_1("MDI_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);

			if(SYSTEM_STATUS_IS_OK(ret_status))
			{
				/* Update return status as the error received from sub-component
					ONLY if no error occur till now */
				ret_status = status;
			}
		}
	}

	/* Continuing close the connection, even though failure might have detected during closing it */
	/* Destroying the import NFF actually needs to be done on Free, but because MDI currently close its files on close */
	if ((pActive_connections != NULL) && (pActive_connections->mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP) && (pActive_connections->is_VNFF_imported == XTRUE))
	{
		status = MSM_IMPORT_NFF_DestroyVNFF(h_media_connection);

		if (!SYSTEM_STATUS_IS_OK(status))
		{
			XDEBUG_ERR1_1("MSM_IMPORT_NFF_DestroyVNFF failed, hMC=0x%x",h_media_connection);
			ret_status = MSM_DEVICEMAN_STATUS_ERROR;
		}
	}

	/* Continuing close the connection, even though  failure detected during closing it */
    status = ACQ_DEVICEMAN_Close(h_media_connection);

    if (!SYSTEM_STATUS_IS_OK(status))
	{
		XDEBUG_ERR1_1("ACQ_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);

		if(SYSTEM_STATUS_IS_OK(ret_status))
		{
			/* Update return status as the error received from sub-component ONLY if no error occur till now */
			ret_status = status;
		}
	}

	/* Continuing close the connection, even though  failure detected during closing it */
    status = DLI_DEVICEMAN_Close(h_media_connection);
    if (!SYSTEM_STATUS_IS_OK(status))
	{
		XDEBUG_ERR1_1("DLI_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);

		if(SYSTEM_STATUS_IS_OK(ret_status))
		{
			/* Update return status as the error received from sub-component ONLY if no error occur till now */
			ret_status = status;
		}

	}

    status = deallocPlayContext(h_media_connection);

				if(SYSTEM_STATUS_IS_OK(ret_status))
				{
        /* Update return status as the error received from sub-component ONLY if no error occur till now */
					ret_status = status;
				}

    status = deallocActiveConContext(pActive_connections);

                 if(SYSTEM_STATUS_IS_OK(ret_status))
                 {
        /* Only update the return status only if nothing has already failed. We only want to report the first failure. */
        ret_status = status;
    }

EXIT:

	MSM_MILESTONE_DBG_2("MSM_DEVICEMAN_Close "
		"hMC=0x%x, Ends with status[%#x] ",
		h_media_connection,
		ret_status);
    return ret_status;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_RegisterListenerMso(MSM_DEVICEMAN_MSO_LISTENER listener)
{

    MSM_STATUS status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_RegisterListenerMso");

    if (MsmAcquireDispatcherSem() == MSM_STATUS_OK)
    {
		if (MSOListener == NULL)
		{
			/* Registration was not done */
			MSOListener = listener;

			/* calling the relevant sub-components */
			if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_RegisterListenerMso(DevicemanMsoUpdateListener)))
			{
				XDEBUG_ERR1_0("MS_DEVICEMAN_RegisterListenerMso failed");
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}

			if (status == MSM_DEVICEMAN_STATUS_OK)
			{
				if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_RegisterListenerMso(DevicemanMsoUpdateListener)))
				{
					XDEBUG_ERR1_0("MDI_DEVICEMAN_RegisterListenerMso failed");
					status = MSM_DEVICEMAN_STATUS_ERROR;
				}
			}
		}
		else
		{

			/* Registration was already done - return error */
			XDEBUG_ERR1_0("MSM_DEVICEMAN_RegisterListenerMso failed, registration already done");
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if (MsmReleaseDispatcherSem() != MSM_STATUS_OK)
		{
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}
    }
    else
    {
		status = MSM_DEVICEMAN_STATUS_ERROR;
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UnRegisterListenerMso(MSM_DEVICEMAN_MSO_LISTENER listener)
{
    MSM_STATUS status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_UnRegisterListenerMso");

    if (MsmAcquireDispatcherSem() == MSM_STATUS_OK)
    {
		if (MSOListener != NULL)
		{
			/* Registration was done */

			/* calling the relevant sub-components */
			if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_UnRegisterListenerMso(DevicemanMsoUpdateListener)))
			{
				XDEBUG_ERR1_0("MS_DEVICEMAN_UnRegisterListenerMso failed");
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}

			if (status == MSM_DEVICEMAN_STATUS_OK)
			{
				if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_UnRegisterListenerMso(DevicemanMsoUpdateListener)))
				{
					XDEBUG_ERR1_0("MDI_DEVICEMAN_UnRegisterListenerMso failed");
					status = MSM_DEVICEMAN_STATUS_ERROR;
				}
			}

			MSOListener = NULL;

		}
		else
		{
			/* Registration was not done - return error */

			XDEBUG_ERR1_0("MSM_DEVICEMAN_UnRegisterListenerMso failed, registration was not done");
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if (MsmReleaseDispatcherSem() != MSM_STATUS_OK)
		{
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}
    }
    else
    {
		status = MSM_DEVICEMAN_STATUS_ERROR;
    }
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle)
{
    MSM_STATUS			status = MSM_DEVICEMAN_STATUS_OK;
    MSM_STATUS			tmp_status = MSM_DEVICEMAN_STATUS_OK;
    SYSTEMOBJECT_HANDLE MsoClonedObjectHandle;
    MSM_DEVICEMAN_ACTIVE_CONNECTION    *pActive_connections = NULL;
    XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_UpdateMediaSelectionObject");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		status = MSM_STATUS_NOT_READY;
		GOTO EXIT;
	}

	status = getActiveConContext(h_media_connection, &pActive_connections);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		/* calling the relevant sub-components */
		if (!SYSTEM_STATUS_IS_OK(MSM_ACQ_DEVICEMAN_UpdateMediaSelectionObject(
						 h_media_connection,
						 mso_handle)))
		{
			XDEBUG_ERR1_2("ACQ_DEVICEMAN_UpdateMediaSelectionObject hMC=0x%x mso handle %d failed ",
				  h_media_connection,
				  mso_handle);
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if (!SYSTEM_STATUS_IS_OK(MS_DEVICEMAN_UpdateMediaSelectionObject(
						 h_media_connection,
						 mso_handle)))
		{
			XDEBUG_ERR1_2("MS_DEVICEMAN_UpdateMediaSelectionObject hMC=0x%x mso handle %d failed ",
				  h_media_connection,
				  mso_handle);
			status = MSM_DEVICEMAN_STATUS_ERROR;
		}
	}

	/* send the mso update to MDI even if there was a failure from MS */
	if((pActive_connections != NULL) && IS_MDI_INVOLVED_IN_MC(pActive_connections->mc_type))
	{
		/* Clone the system object, since it need to be delivered to the MDI for handeling as well */
		tmp_status = SYSTEMOBJECT_Clone(mso_handle, &MsoClonedObjectHandle);
		if (tmp_status == SYSTEMOBJECT_STATUS_OK)
		{
			tmp_status = MSM_DEVICEMAN_STATUS_OK;
			if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_UpdateMediaSelectionObject(
							 h_media_connection,
							 MsoClonedObjectHandle)))
			{
				XDEBUG_ERR1_2("MDI_DEVICEMAN_UpdateMediaSelectionObject hMC=0x%x mso handle %d failed ",
					h_media_connection,
					mso_handle);
				tmp_status = MSM_DEVICEMAN_STATUS_ERROR;
			}
	    }
		else
		{
			XDEBUG_ERR1_2("MSM_DEVICEMAN_UpdateMediaSelectionObject hMC=0x%x mso handle %d failed to clone object ",
				h_media_connection,
				mso_handle);
			tmp_status = MSM_DEVICEMAN_STATUS_ERROR;
		}

		/* return first error */
	    if(SYSTEM_STATUS_IS_OK(status))
	    {
	    	status = tmp_status;
	    }
	}

EXIT:
    return status;
}
/*****************************************************************************/
/********************* MSM_TRUNCATE API *****************************************/
/*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_Truncate(SYSTEMLOCATOR_Handle shrec_locator, bool * is_truncated, xint64_t * truncate_pos)
{
	SYSTEM_STATUS mfs_status = MSM_MFS_STATUS_OK; /* mfs status should be returned from this API function */
	SYSTEM_STATUS status;
	XBOOL	ShrecChanged;
	XI64	Time;
	XI64	Offset;
	bool 	is_done = false;
	int			ret = 0;

#ifdef TRACE1_ENABLED
	MFS_HEX64	buff1;
	MFS_HEX64	buff2;
#endif
#ifdef MSM_DEBUG
	XINT64_T_STR	xint64_t_str;
#endif

	XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_Truncate");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		mfs_status = MSM_MFS_STATUS_NOT_READY;
		GOTO EXIT;
	}


	if((truncate_pos == NULL)||(is_truncated == NULL))
	{
				mfs_status = MSM_MFS_STATUS_ERROR;
				XDEBUG_ERR1_4("truncate_pos or is_truncated = NULL:  is_truncated = %u; truncate_pos = %s,  for shrec_locator = %d, mfs_status = %d\n", is_truncated,
					 xint64_tToChar(truncate_pos, xint64_t_str), shrec_locator, mfs_status);

			return mfs_status;

	}

	XDEBUG_TRACE1_1("called with: shrec_locator = %d\n", shrec_locator);

	mfs_status = MFS_LOW_SRV_GetEndContentByShrecLoc(shrec_locator, &ShrecChanged/*XBOOL	 *pShrec_changed;pShrec_changed = XTRUE - means that the shrec changed since shrec close*/,
													&Time /*XI64	*pTime  ;pTime - the time of the end of content*/,
													&Offset/*XI64	*pOffset;pOffset - the offset (in bytes) of the end of content.*/);
	if ( MSM_MFS_STATUS_OK == mfs_status )
	{

				XDEBUG_TRACE1_4(" MFS_LOW_SRV_GetEndContentByShrecLoc: shrec_locator = %d, ShrecChanged = %d,the time of the end of content: = %s, the offset (in bytes) of the end of content.=%s\n",
					 shrec_locator, ShrecChanged, MFS_UTIL_XI64ToChar(&Time, buff1),
					 MFS_UTIL_XI64ToChar(&Offset, buff2));

		ret = XI64_to_xint64_t(&Time, truncate_pos);  /*if MSM_MFS_STATUS_OK always returns last packet offset */
		if(ret != 0 ){
    		mfs_status = MSM_MFS_STATUS_ERROR;
	    	XDEBUG_ERR1_2("XI64_to_xint64_t failed  for shrec_locator = %d, mfs_status = %d\n",shrec_locator, mfs_status);
		}
	}
	if( MSM_MFS_STATUS_OK == mfs_status ){
		if(ShrecChanged )/*ShrecChanged == XTRUE*/
		{

			status = PFM_Shrec_Truncate(shrec_locator, &Offset);

			if ( MSM_STATUS_OK == status)
			{
				is_done = true;

			}
			else
			{
				mfs_status = MSM_MFS_STATUS_ERROR;
				XDEBUG_ERR1_2("PFM_Shrec_Truncate failed  for shrec_locator = %d, status = %d\n",shrec_locator, status);

			}

		}


	}
	else
	{
		mfs_status = MSM_MFS_STATUS_ERROR;
		XDEBUG_ERR1_2("MFS_LOW_SRV_GetEndContentByShrecLoc failed  for shrec_locator = %d, mfs_status = %d\n",shrec_locator, mfs_status);

	}

	*is_truncated = is_done;
EXIT:
	return mfs_status;

}
/*****************************************************************************/
/********************* MSM_QUERY API *****************************************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS MSM_QUERY_GetRecordRelevantPlaybackConnections (MCM_MEDIACONN_HANDLE mcm_record_handle,
															  MCM_MEDIACONN_HANDLE* pArr_mcm_playback_handle,
															  uint8_t* pArr_length)
{
	SYSTEM_STATUS						sysStatus;
	SYSTEM_STATUS						mfsStatus;
	int32_t								i;
	uint8_t								arrayLength;
	MSM_DEVICEMAN_ACTIVE_CONNECTION	*pRecordActiveCon;
	bool								isSameShrec;
	bool								isRelevantvfile;
	xint64_t							vfileEndBytes;
	xint64_t							vfileEndTime;
	xint64_t							shrecEndBytes;
	xint64_t							shrecEndTime;
	xint64_t							tenMin64 = i32_to_xint64_t(0,0U);
	xint64_t							playbackRecordGap = i32_to_xint64_t(0,0U);



	XDEBUG_DEFINE_FUNC_INFO("MSM_QUERY_GetRecordRelevantPlaybackConnections");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		sysStatus = MSM_QUERY_STATUS_NOT_READY;
		GOTO EXIT;
	}


	sysStatus = MSM_QUERY_STATUS_OK;
	mfsStatus = MSM_MFS_STATUS_OK;

	arrayLength = 0U;

	XDEBUG_TRACE1_2("record_hMC=0x%x, *pArrLength=%d ",
		mcm_record_handle,
		*pArr_length);


	sysStatus = getActiveConContext(mcm_record_handle,&pRecordActiveCon);


	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{


		for ( i=0; (i< maxActiveConnections) && (MSM_MFS_STATUS_OK == mfsStatus) ; i++)
		{
			if (	(	(MCM_MEDIACONN_TYPE_PLAYBACK == active_connections[i].mc_type) ||
				(MCM_MEDIACONN_TYPE_PLAY_TO_HTTP == active_connections[i].mc_type) ||
				(MCM_MEDIACONN_TYPE_SUBSTITUTION == active_connections[i].mc_type) ||
				(MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP == active_connections[i].mc_type) ||
				(MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP == active_connections[i].mc_type))
				&&  (MCM_MEDIACONN_HANDLE_INVALID != active_connections[i].h_media_connection) )
			{
				mfsStatus = MFS_LOW_SRVS_IsSameShrec(pRecordActiveCon->active_locator,
														active_connections[i].active_locator,
														&isSameShrec);

				if (MSM_MFS_STATUS_OK == mfsStatus)
				{
					if (true == isSameShrec)
					{
						mfsStatus = MFS_LOW_SRVS_GetVfileEnd(active_connections[i].active_locator,
															&vfileEndTime,
															&vfileEndBytes,
															&isRelevantvfile);
						if (MSM_MFS_STATUS_OK == mfsStatus)
						{
							if (false == isRelevantvfile)
							{
								mfsStatus = MFS_LOW_SRVS_GetShrecEnd(pRecordActiveCon->active_locator,
																	&shrecEndTime,
																	&shrecEndBytes);
								if (MSM_MFS_STATUS_OK == mfsStatus)
								{
									tenMin64 = i32_to_xint64_t(0, (uint32_t)MSM_QUERY_RELEVANT_PLAYBACK_GAP);

									playbackRecordGap = xint64_t_sub(&shrecEndTime, &vfileEndTime);
								}

								/*if the gap is less than 10 minutes */
								if (xint64_t_cmp(&playbackRecordGap, &tenMin64) <= 0)
								{
									isRelevantvfile = true;
								}
							}
						}

						if(	(MSM_MFS_STATUS_OK == mfsStatus)
						&&	(true == isRelevantvfile))
						{

							XDEBUG_TRACE1_3("relevant Playback found arrayLength=%d, *pArrLength=%d, playback hMC=0x%x ",
											arrayLength,
											*pArr_length,
											active_connections[i].h_media_connection);

							/*Avoid memory corruption*/
							if (arrayLength <= *pArr_length)
							{
								pArr_mcm_playback_handle[arrayLength]= active_connections[i].h_media_connection;
							}
							++arrayLength;

						}

					}

				}
			}

		}
		if (arrayLength > *pArr_length)
		{
			sysStatus = MSM_QUERY_STATUS_ARRAY_TOO_SMALL;
		}
		*pArr_length = arrayLength;
	}
	else
	{
		sysStatus = MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND;
	}
	if (MSM_MFS_STATUS_OK != mfsStatus)
	{
		sysStatus = MSM_QUERY_STATUS_ERROR;

		XDEBUG_WARN1_2("failed sysStatus=%#x, mfsStatus=%d ", sysStatus, mfsStatus);
	}
	else
	{
		XDEBUG_TRACE1_2("sysStatus=%#x, *pArr_length=%d ", sysStatus, *pArr_length);
	}
EXIT:
	return(sysStatus);
}


/*===========================================================================*/

SYSTEM_STATUS MSM_QUERY_GetPlaybackRecordConnection(MCM_MEDIACONN_HANDLE mcm_playback_handle,
													MCM_MEDIACONN_HANDLE* pMcm_record_handle)
{
	SYSTEM_STATUS						sysStatus;
	SYSTEM_STATUS						mfsStatus;
	int32_t								i;
	MSM_DEVICEMAN_ACTIVE_CONNECTION	*pPlaybackActiveCon;
	bool								isSameShrec;


	XDEBUG_DEFINE_FUNC_INFO("MSM_QUERY_GetPlaybackRecordConnection");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		sysStatus = MSM_QUERY_STATUS_NOT_READY;
		GOTO EXIT;
	}


	mfsStatus = MSM_MFS_STATUS_OK;

	*pMcm_record_handle = MCM_MEDIACONN_HANDLE_INVALID;

	sysStatus = getActiveConContext(mcm_playback_handle,&pPlaybackActiveCon);


	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{

		sysStatus = MSM_QUERY_STATUS_OK;

		for (i=0; (i< maxActiveConnections) && (MSM_MFS_STATUS_OK == mfsStatus) ; i++)
		{
			if (	((MCM_MEDIACONN_TYPE_RECORDING == active_connections[i].mc_type)
				    || (MCM_MEDIACONN_TYPE_IPTV_RECORDING == active_connections[i].mc_type))
				&&	(MCM_MEDIACONN_HANDLE_INVALID != active_connections[i].h_media_connection) )
			{
				mfsStatus = MFS_LOW_SRVS_IsSameShrec(active_connections[i].active_locator,
					pPlaybackActiveCon->active_locator,
					&isSameShrec);

				if (MSM_MFS_STATUS_OK == mfsStatus)
				{
					if (true == isSameShrec)
					{
						*pMcm_record_handle = active_connections[i].h_media_connection;

						XDEBUG_TRACE1_3("sysStatus=%#x, playback_hMC=0x%x, record_hMC=0x%x ",
								sysStatus,
								mcm_playback_handle,
								(*pMcm_record_handle));
					}
				}
			}
		}

	}
	else
	{
		sysStatus = MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND;
	}
	if (MSM_MFS_STATUS_OK != mfsStatus)
	{
		sysStatus = MSM_QUERY_STATUS_ERROR;

		XDEBUG_WARN1_2("failed sysStatus=%#x, mfsStatus=%d ",
						sysStatus,
						mfsStatus);
	}
EXIT:
	return(sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MSM_QUERY_GetLastStartPosition (MCM_MEDIACONN_HANDLE mcm_record_handle,
											xint64_t* pLlast_start_packet,
											xint64_t* pLlast_start_time)
{
	META_STATUS		metaStatus;
	SYSTEM_STATUS	sysStatus = MSM_STATUS_OK;
	META_PACKET_NUM offset;
	int				ret;
	META_TIME		timeOffset;


	XDEBUG_DEFINE_FUNC_INFO("MSM_QUERY_GetLastStartPosition");

	if(MSM_IsReady() == XFALSE)
	{
		XDEBUG_ERR1_0("MSM is not ready: API disabled ");
		sysStatus = MSM_QUERY_STATUS_NOT_READY;
		GOTO EXIT;
	}

	metaStatus = MetaGetLastStartPosition(mcm_record_handle, &offset, &timeOffset);

	if (META_SUCCESS == metaStatus)
	{
		ret = XI64_to_xint64_t(&offset, pLlast_start_packet);
		if(ret != 0)
		{
			return MSM_STATUS_NOT_OK;
		}
		ret = XI64_to_xint64_t(&timeOffset, pLlast_start_time);
                if(ret != 0)
		{
			return MSM_STATUS_NOT_OK;
		}
	}
	else if(metaStatus == META_FAIL_INVALID_CONTEXT)
	{
		return MSM_QUERY_STATUS_MCM_HANDLE_NOT_FOUND;
	}
	else
	{
		sysStatus = MSM_STATUS_NOT_OK;
	}
EXIT:
	return (sysStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/


/*===========================================================================*/
/**
 * @brief Dispatcher MSO update listner.
 *
 * MDI or MS calls the function when there is MSO update. The function sends
 *
 * message to the main task that will call the MCM listner function to update
 *
 * about the mso
 *
 * @return void.
 */
/*===========================================================================*/

static void DevicemanMsoUpdateListener(MCM_MEDIACONN_HANDLE h_media_connection,
					SYSTEMOBJECT_TYPE mso_type,
					SYSTEM_STATUS mso_status,
					SYSTEMOBJECT_HANDLE mso_handle)
{
    MSM_DISPATCHER_MSG	message;

    XDEBUG_DEFINE_FUNC_INFO("DevicemanMsoUpdateListener");


    message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_MSO;
    message.message_data.notify_mso.h_media_connection  = h_media_connection;
    message.message_data.notify_mso.mso_type			= mso_type;
    message.message_data.notify_mso.mso_status			= mso_status;
    message.message_data.notify_mso.mso_handle			= mso_handle;

    if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
    {
		XDEBUG_ERR1_2("DevicemanMsoUpdateListener hMC=0x%x mso handle %d failed to send message to dispatcher task ",
				  h_media_connection,
				  mso_handle);
    }

    return;
}




/*===========================================================================*/
/**
 * @brief Streaming Resume listener.
 *
 * MDI calls this functions when first event received from RASP, in order to notify that sreaming started/resumed
 *
 *
 * @return void.
 */
/*===========================================================================*/
static void DevicemanMDIStreamingResumedListener(MCM_MEDIACONN_HANDLE h_media_connection)
{
    MSM_DISPATCHER_MSG	message;

	XDEBUG_DEFINE_FUNC_INFO("DevicemanMDIStreamingResumedListener");

	message.type = E_MSM_DISPATCHER_MSG_TYPE_STREAMING_RESUMED;
	message.message_data.notify_mso.h_media_connection = h_media_connection;

	XDEBUG_TRACE1_1("StreamingResumed Callback arrived, "
					"For hMC=0x%x ", h_media_connection);

	/* Send the message regards resume streaming to taking care in dispatcher task */
	if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message,sizeof(message)) != MSM_OS_STATUS_OK)
	{
		XDEBUG_ERR1_1("DevicemanMDIStreamingResumedListener hMC=0x%x "
					  "failed to send message to dispatcher task ",
			  		   h_media_connection);
	}
	else
	{
		XDEBUG_TRACE1_0("StreamingResumed Message sent successfully "
						"to dispatcher task for handling ");
	}
}
/*===========================================================================*/
/**
 * @brief Segemnt download truncate listener
 *
 * Callback from the MS after calling to MS_DEVICEMAN_TruncateSegmentedDownload
 *
 *
 * @return status.
 */
/*===========================================================================*/
static void segmentDownloadTruncateListener(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_STATUS status)
{
	SYSTEM_STATUS 						sysStatus;
	MSM_DEVICEMAN_ACTIVE_CONNECTION		*pActive_connections;
   XDEBUG_DEFINE_FUNC_INFO("segmentDownloadTruncateListener");

	MSM_MILESTONE_DBG_2("Truncate notifiction arrived for hMC=0x%x ,status =%d", h_media_connection,status);

	sysStatus = getActiveConContext(h_media_connection, &pActive_connections);
	XDEBUG_CHECK_STATUS(sysStatus,	("getActiveConContext failedhMC=0x%x ,status =%d", h_media_connection,status));

	sysStatus = MSMCOMMON_UTL_releaseSemaphore(DownloadSegmentSyncSem);
	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{
		/* keep the status on the context for the caller */
		pActive_connections->segment_download_truncate_status = status;
	}
	else
	{
		sysStatus = MSM_SP_STATUS_ERROR;
			XDEBUG_ERR1_1(" (hMC=0x%x): failed to release the semaphore ",
			h_media_connection);
	}
	return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief  allocate a play context
 *
 * This function returns an allocated play context for a specific media connection.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static void notifyPreparedToMCM(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEM_STATUS status)
{
	SYSTEM_STATUS						tmpStatus;
	MSM_DISPATCHER_MSG					message;

	XDEBUG_DEFINE_FUNC_INFO("notifyPreparedToMCM");

	tmpStatus=MSM_DEVICEMAN_STATUS_OK;
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		tmpStatus = MSM_DEVICEMAN_STATUS_ERROR;
	}

	/* We have the succeeded/failed status of the creation of the NFF in tmpStatus */
	/* No need for other preparation in this mcon type, send the status */
	message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
	message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
	message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE;
	message.message_data.notify_deviceman.activity				= MSM_MC_ACT_OPEN_INDEX_FILES;
	message.message_data.notify_deviceman.status				= tmpStatus;

	if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
	{
		XDEBUG_ERR1_1("failed to send E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN message to dispatcher task, hMC=0x%x",
			h_media_connection);
	}
}
/*---------------------------------------------------------------------------*/
/**
 * @brief  allocate a play context
 *
 * This function returns an allocated play context for a specific media connection.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static void notifyFreedToMCM(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEM_STATUS status)
{
	SYSTEM_STATUS						tmpStatus;
	MSM_DISPATCHER_MSG					message;

	XDEBUG_DEFINE_FUNC_INFO("notifyFreedToMCM");

	tmpStatus=MSM_DEVICEMAN_STATUS_OK;
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		tmpStatus = MSM_DEVICEMAN_STATUS_ERROR;
	}

	/* We have the succeeded/failed status of the creation of the NFF in tmpStatus */
	/* No need for other preparation in this mcon type, send the status */
	message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
	message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
	message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
	message.message_data.notify_deviceman.activity				= MSM_MC_ACT_OPEN_INDEX_FILES;
	message.message_data.notify_deviceman.status				= tmpStatus;

	if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
	{
		XDEBUG_ERR1_1("failed to send E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN message to dispatcher task, hMC=0x%x",
			h_media_connection);
	}
}
/*---------------------------------------------------------------------------*/
/**
 * @brief  complete importing NFF file in the client
 *
 * This function returns an allocated play context for a specific media connection.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static void MSM_IMPORT_NFF_ImportVNFF_Completed_Callback_Function(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEM_STATUS status)
{
	SYSTEM_STATUS						tmpStatus;
	SYSTEM_STATUS						sendStatus = MSM_DEVICEMAN_STATUS_OK;
	bool								sendMsg=false;
	MSM_DISPATCHER_MSG					message;
	MSM_DEVICEMAN_ACTIVE_CONNECTION    *pActive_connections=NULL;

	XDEBUG_DEFINE_FUNC_INFO("MSM_IMPORT_NFF_ImportVNFF_Completed_Callback_Function");

	tmpStatus = getActiveConContext(h_media_connection, &pActive_connections);

	if (!SYSTEM_STATUS_IS_OK(status) )
	{
		/* Failed to import the NFF, notify MCM on failure */
		XDEBUG_ERR1_2 ("Import NFF failed, hMC=0x%x, status=0x%x", h_media_connection, status);
		sendMsg = true;
		sendStatus =  convert_MSM_IMP_NFF_to_MSM_DEVICEMAN_Status(status,h_media_connection);
	}
	else if ( !SYSTEM_STATUS_IS_OK(tmpStatus) || (pActive_connections==NULL))
	{
		XDEBUG_ERR1_3 ("getActiveConContext failed, hMC=0x%x, tmpStatus=0x%x, pActive_connections=0x%x ",
			h_media_connection, tmpStatus, pActive_connections);
		sendMsg = true;
		sendStatus = MSM_DEVICEMAN_STATUS_ERROR;
	}
	else
	{
		pActive_connections->is_VNFF_imported = XTRUE;
		XDEBUG_TRACE1_1("VNFF was imported successfully, (hMC=0x%x)", h_media_connection);
		/* import NFF succeeded, continue with MDI */
	    if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_Prepare(h_media_connection,
	    		MSM_MC_ACT_OPEN_INDEX_FILES,
	    		&pActive_connections->param_bag)))
	    {
			XDEBUG_ERR1_1("MDI_DEVICEMAN_Prepare hMC=0x%x activity MSM_MC_ACT_OPEN_INDEX_FILES failed ", h_media_connection);
			/* Note that the VNFF will be desryoed later in close using the flag is_VNFF_imported */
			sendMsg = true;
			sendStatus = MSM_DEVICEMAN_STATUS_ERROR;
	    }

	}

	if (sendMsg)
	{
		message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
		message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
		message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE;
		message.message_data.notify_deviceman.activity				= MSM_MC_ACT_OPEN_INDEX_FILES;
		message.message_data.notify_deviceman.status				= sendStatus;

		if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
		{
			XDEBUG_ERR1_1("failed to send E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN message to dispatcher task, hMC=0x%x",
				h_media_connection);
		}
	}
}

/*---------------------------------------------------------------------------*/
/**
 * @brief  convert msm_import_nff status code to msm_deviceman status code
 *
 *  @param[in] 	msm_imp_nff_status
 *
 * MSM_DEVICEMAN_STATUS_####
 */
static SYSTEM_STATUS convert_MSM_IMP_NFF_to_MSM_DEVICEMAN_Status(SYSTEM_STATUS msm_imp_nff_status, MCM_MEDIACONN_HANDLE h_media_connection)
{
	SYSTEM_STATUS status;

	XDEBUG_DEFINE_FUNC_INFO("convert_MSM_IMP_NFF_to_MSM_DEVICEMAN_Status");

	switch(msm_imp_nff_status)
	{
		case MSM_IMPORT_NFF_STATUS_OK:
			status = MSM_DEVICEMAN_STATUS_OK;
			break;

		case MSM_IMPORT_NFF_STATUS_ERROR:
			status = MSM_DEVICEMAN_STATUS_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_NOT_SUPPORTED:
			status = MSM_DEVICEMAN_STATUS_NOT_SUPPORTED;
			break;

		case MSM_IMPORT_NFF_STATUS_NOT_READY:
			status = MSM_DEVICEMAN_STATUS_NOT_READY;
			break;

		case MSM_IMPORT_NFF_STATUS_BUFFERING_FAILURE:
			status =  MSM_DEVICEMAN_STATUS_BUFFERING_FAILURE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_SOCKET_ERROR:
			status = MSM_DEVICEMAN_STATUS_SOCKET_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_COULDNT_CONNECT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_COULDNT_CONNECT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_BAD_REQUEST:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_400_BAD_REQUEST;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_UNAUTHORIZED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_401_UNAUTHORIZED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_FORBIDDEN:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_FORBIDDEN;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_CONTENT_EXPORT_RESTRICTED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_1_CONTENT_EXPORT_RESTRICTED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_RESOURCE_CONFLICT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_2_RESOURCE_CONFLICT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_PROXIMITY_CHECK_FAILED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_3_PROXIMITY_CHECK_FAILED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_AUTHENTICATION_FAILED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_4_AUTHENTICATION_FAILED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_SERVER_ENTITLEMENT_FAILED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_5_SERVER_ENTITLEMENT_FAILED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_CONTENT_EXPORT_DISABLED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_6_CONTENT_EXPORT_DISABLED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_REQUESTED_RANGE_NOT_SATISFIABLE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_416_REQUESTED_RANGE_NOT_SATISFIABLE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_NOT_FOUND:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_404_NOT_FOUND;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_METHOD_NOT_ALLOWED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_405_METHOD_NOT_ALLOWED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_NOT_ACCEPTABLE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_406_NOT_ACCEPTABLE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_PROXY_AUTHENTICATION_REQUIRED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_407_PROXY_AUTHENTICATION_REQUIRED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_REQUEST_TIMEOUT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_408_REQUEST_TIMEOUT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_CONFLICT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_409_CONFLICT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_GONE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_410_GONE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_LENGTH_REQUIRED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_411_LENGTH_REQUIRED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_PRECONDITION_FAILED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_412_PRECONDITION_FAILED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_REQUEST_ENTITY_TOO_LARGE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_413_REQUEST_ENTITY_TOO_LARGE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_REQUEST_URI_TOO_LONG:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_414_REQUEST_URI_TOO_LONG;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_UNSUPPORTED_MEDIA_TYPE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_415_UNSUPPORTED_MEDIA_TYPE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_EXPECTATION_FAILED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_417_EXPECTATION_FAILED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_INTERNAL_SERVER_ERROR:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_500_INTERNAL_SERVER_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_NOT_IMPLEMENTED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_501_NOT_IMPLEMENTED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_BAD_GATEWAY:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_502_BAD_GATEWAY;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_SERVICE_UNAVAILABLE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_503_SERVICE_UNAVAILABLE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_GATEWAY_TIMEOUT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_504_GATEWAY_TIMEOUT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_VERSION_NOT_SUPPORTED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_505_HTTP_ERROR_VERSION_NOT_SUPPORTED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_CONNECTION_ERROR:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_CONNECTION_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_GOT_NOTHING:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_GOT_NOTHING;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_COULDNT_RESOLVE_HOST:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_COULDNT_RESOLVE_HOST;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_PARTIAL_FILE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_PARTIAL_FILE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_SEND_ERROR:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_SEND_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_RECV_ERROR:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_RECV_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_NETWORK_LINE_DISCONNECTED:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_NETWORK_LINE_DISCONNECTED;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_WRONG_NFF_TOC_FORMAT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_WRONG_NFF_TOC_FORMAT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_DISK_READ_ERROR:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_DISK_READ_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_API_E_UNSUPPORTED_PROTOCOL:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_UNSUPPORTED_PROTOCOL;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_API_E_URL_MALFORMAT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_URL_MALFORMAT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_API_E_HTTP_ERROR_RANGE_ERROR:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_HTTP_ERROR_RANGE_ERROR;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_API_E_TOO_MANY_REDIRECTS:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_TOO_MANY_REDIRECTS;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_CA_IMPORT_FAILURE:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_CA_IMPORT_FAILURE;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_WRONG_NFF_INDEX_FORMAT:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_WRONG_NFF_INDEX_FORMAT;
			break;

		case MSM_IMPORT_NFF_STATUS_HTTP_ERROR_FAILURE_TO_RETRIEVE_URIS:
			status = MSM_DEVICEMAN_STATUS_HTTP_ERROR_FAILURE_TO_RETRIEVE_URIS;
			break;

		default:
			XDEBUG_WARN1_2("The msm_imp_nff_status %#x cannot be converted to a specific MSM_DEVICEMAN_STATUS_XXX, so a generic MSM_DEVICEMAN_STATUS_ERROR is used (hMC=0x%x)",
				msm_imp_nff_status, h_media_connection);
			status = MSM_DEVICEMAN_STATUS_ERROR;
			break;
	}

	return status;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief  destroy NFF export handle from playback array in MSM_EXPORT
 *
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS MSM_DeviceMan_HandleDestroyExportNFF (MCM_MEDIACONN_HANDLE h_media_connection)
{
	SYSTEM_STATUS						status = MSM_DEVICEMAN_STATUS_OK;
	SYSTEM_STATUS						tmpStatus;
	MSM_DISPATCHER_MSG					message;

	XDEBUG_DEFINE_FUNC_INFO("MSM_DeviceMan_HandleDestroyExportNFF");

	tmpStatus = MSM_EXPORT_DestroyVNFF(h_media_connection);
	if (!SYSTEM_STATUS_IS_OK(tmpStatus))
	{
		status = MSM_DEVICEMAN_STATUS_ERROR;
	}
	else
	{
		/* We have the succeeded/failed status of the creation of the NFF in tmpStatus */
		/* No need for other preparation in this mcon type, send the status */
		message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
		message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
		message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
		message.message_data.notify_deviceman.activity				= MSM_MC_ACT_OPEN_INDEX_FILES;
		message.message_data.notify_deviceman.status				= status;

		if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
		{
			XDEBUG_ERR1_1("failed to send E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN message to dispatcher task, hMC=0x%x",
				h_media_connection);
		}
	}

	return status;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief  allocate a play context
 *
 * This function returns an allocated play context for specific media connection
 * types.
 *
 * @return	MSM_STATUS_OK if successful or type does not have a play context,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS allocPlayContext(MCM_MEDIACONN_HANDLE				  h_media_connection,
                                      MCM_MEDIACONN_HANDLE               h_replace_mc,
                                      MCM_MEDIACONN_TYPE                 mc_type,
                                      SYSTEMLOCATOR_Handle               source_locator,
                                      SYSTEMLOCATOR_Handle               destination_locator,
									  MSM_DEVICEMAN_PLAYBACK_CONTEXT  **ppPlayContext)
{

	SYSTEM_STATUS                           system_status = MSM_STATUS_OK;
	XBOOL                                   found;
	int32_t									i;

	XDEBUG_DEFINE_FUNC_INFO("allocPlayContext");

	found = XFALSE;

    if     ((mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)                    ||
            (mc_type == MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD)          ||
            (mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)                ||
            (mc_type == MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP)            ||
            (mc_type == MCM_MEDIACONN_TYPE_PLAY_TO_HTTP)                ||
	    (mc_type == MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP)	        ||
            (mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP)            ||
	    (mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP)	||
            (mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)          ||
            (mc_type == MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE)   ||
            (mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_LIVE)                ||
            (mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE_TO_HTTP)           ||
            (mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE)                   ||
            (mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD)     ||
			(mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE)    ||
            (mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_VOD))
    {

        for ( i = 0 ; ((i < maxPlayConnections) && (found == XFALSE));i++)
	{
		if(play_contexts[i].h_media_connection == MCM_MEDIACONN_HANDLE_INVALID)

		{
                SYSTEM_STATUS status;

			play_contexts[i].h_media_connection = h_media_connection;

			*ppPlayContext = &play_contexts[i];

			found = XTRUE;

			/* init the context*/

                /* TODO the vfile_locator should be clone, it doesn't crash
                   because MCM hold it in it's array */
                if(mc_type == MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD)
                {
                    play_contexts[i].vfile_locator = destination_locator;
                }
                else
                {
                    play_contexts[i].vfile_locator = source_locator;
                }

                /* note that this call need to be protected with the DispatcherSem*/
                status = MSM_SP_DEVICEMAN_Open(h_media_connection,h_replace_mc, mc_type, source_locator, destination_locator);

                if (SYSTEM_STATUS_IS_OK(status))
                {

                    system_status = MSM_STATUS_OK;

                    XDEBUG_TRACE1_1("allocPlayContext: new context allocated for hMC=0x%x. ", h_media_connection);
                }
                else
                {
                    XDEBUG_ERR1_1("allocPlayContext: MSM_SP_DEVICEMAN_OPEN: failed to open hMC=0x%x ", h_media_connection);

                    *ppPlayContext = NULL;

                    play_contexts[i].h_media_connection = MCM_MEDIACONN_HANDLE_INVALID;

                    system_status = MSM_STATUS_NOT_OK;
                }

		}
	}

	if (found == XFALSE)
	{
		XDEBUG_ERR1_1("allocPlayContext: didn't find a free play context for hMC=0x%x ",
				  h_media_connection);

		*ppPlayContext = NULL;

		system_status = MSM_STATUS_NOT_OK;
	}
    }

	return (system_status);

}

/*---------------------------------------------------------------------------*/
/**
 * @brief  get a position context
 *
 * This function returns a position context for a specific media connection.
 * If the context is not allocated this is an error.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS getPlayContext(MCM_MEDIACONN_HANDLE				  h_media_connection,
								   MSM_DEVICEMAN_PLAYBACK_CONTEXT  **ppPlayContext)
{

	SYSTEM_STATUS                           system_status = MSM_STATUS_OK;
	XBOOL                                   found;
	int32_t									i;

	XDEBUG_DEFINE_FUNC_INFO("getPlayContext");

	found = XFALSE;

	for ( i = 0 ; ((i < maxPlayConnections) && (found == XFALSE)); i++)
	{
		if(play_contexts[i].h_media_connection == h_media_connection)

		{
			*ppPlayContext = &play_contexts[i];
			found = XTRUE;
			system_status = MSM_STATUS_OK;

			XDEBUG_TRACE1_1("getPlayContext: context for hMC=0x%x found ",
					h_media_connection);
		}
	}

	if (found == XFALSE)
	{
		*ppPlayContext = NULL;

		system_status = MSM_STATUS_NOT_OK;
	}

	return (system_status);

}

/*---------------------------------------------------------------------------*/
/**
 * @brief  deletes the play context allocated by the function allocPlayContext
 *
 * This function deletes the play context allocated by the function
 * allocPlayContext. If the media connection handle does not have a
 * play context then MSM_STATUS_OK is returned.
 *
 * @return  MSM_STATUS_OK if successful,
 *          failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS deallocPlayContext(MCM_MEDIACONN_HANDLE h_media_connection)
{
    MSM_DEVICEMAN_PLAYBACK_CONTEXT *pPlayContext  = NULL;
    SYSTEM_STATUS                   system_status = MSM_STATUS_OK;
    SYSTEM_STATUS                   status;

    XDEBUG_DEFINE_FUNC_INFO("deallocPlayContext");

    status = getPlayContext(h_media_connection, &pPlayContext);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* As we have a play context there must be a SMS_SP handle open. So close it. */

        system_status = MSM_SP_DEVICEMAN_Close(h_media_connection);

        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            XDEBUG_ERR1_1("MSM_SP_DEVICEMAN_Close hMC=0x%x failed ", h_media_connection);

        }

        pPlayContext->h_media_connection = MCM_MEDIACONN_HANDLE_INVALID;
    }

    return system_status;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief  allocate an "active connections" context
 *
 * This function returns an allocated "active connections" context
 * for a specific media connection.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/

static SYSTEM_STATUS allocActiveConContext(MCM_MEDIACONN_HANDLE				  h_media_connection,
                                           MCM_MEDIACONN_TYPE                 mc_type,
                                           SYSTEMLOCATOR_Handle               source_locator,
                                           SYSTEMLOCATOR_Handle               destination_locator,
										   MSM_DEVICEMAN_ACTIVE_CONNECTION  **ppActiveCon)
{
    SYSTEM_STATUS                           system_status = MSM_DEVICEMAN_STATUS_ERROR;
    SYSTEM_STATUS                           status        = MSM_STATUS_OK;
	XBOOL                                   found;
	int32_t									i;

	XDEBUG_DEFINE_FUNC_INFO("allocActiveConContext");

	found = XFALSE;

    for(i=0 ; ((i < maxActiveConnections) && (found == XFALSE)) ; i++)
	{
		if(active_connections[i].h_media_connection == MCM_MEDIACONN_HANDLE_INVALID)
		{
			active_connections[i].h_media_connection = h_media_connection;
			active_connections[i].status	= MSM_DEVICEMAN_STATUS_OK;
			*ppActiveCon = &active_connections[i];
			found = XTRUE;
			active_connections[i].is_mdi_run = XFALSE;
			active_connections[i].is_mdi_prepared = XFALSE;
			active_connections[i].is_ms_run = XFALSE;
			active_connections[i].is_stop_postponed = XFALSE;
			active_connections[i].is_free_postponed = XFALSE;
			active_connections[i].postponed_activity = MCM_MEDIACONN_ACTIVITY_TYPE_BASE;
			active_connections[i].is_run_in_progress = XFALSE;
			active_connections[i].mediaconn_state = MCM_MEDIACONN_STATE_CLOSED;
			active_connections[i].mc_type = MCM_MEDIACONN_TYPE_BASE;
			active_connections[i].is_VNFF_imported = XFALSE;
			active_connections[i].NeedToCallMS_IMPORT_DestroyResources = XFALSE;
            active_connections[i].active_locator = SYSTEMLOCATOR_NULL_HANDLE;

            XDEBUG_TRACE1_1("allocActiveConContext: new context allocated for hMC=0x%x ", h_media_connection);

            switch (mc_type)
            {
                case MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD:
                case MCM_MEDIACONN_TYPE_RECORDING:
				case MCM_MEDIACONN_TYPE_IPTV_RECORDING:
                    if (destination_locator != SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        status = SYSTEMLOCATOR_Clone(destination_locator, &(active_connections[i].active_locator));
		}
                    break;
                case MCM_MEDIACONN_TYPE_PLAYBACK:
                case MCM_MEDIACONN_TYPE_SUBSTITUTION:
                case MCM_MEDIACONN_TYPE_PLAY_TO_HTTP:
                case MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE:
                case MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP:
		case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP:
                case MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP:
                case MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP:
                    if (source_locator != SYSTEMLOCATOR_NULL_HANDLE)
                    {
                        status = SYSTEMLOCATOR_Clone(source_locator, &(active_connections[i].active_locator));
	}
                    break;
                case MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP:
                case MCM_MEDIACONN_TYPE_LIVE_TO_HTTP:
                case MCM_MEDIACONN_TYPE_IPTV_LIVE_TO_HTTP:
                case MCM_MEDIACONN_TYPE_IPTV_LIVE:
                case MCM_MEDIACONN_TYPE_OTT_ABR_LIVE:
                case MCM_MEDIACONN_TYPE_OTT_ABR_VOD:
                case MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE:
                case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD:
				case MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE:

                    /*
                      Content is in the server side, thus no need to clone locator.
                    */
                    break;
                case MCM_MEDIACONN_TYPE_BDL_RECORDING:
                    break;
                default:
                    XDEBUG_ERR1_2("invalid MCM_MEDIACONN_TYPE mc_type %d,hMC=0x%x ", mc_type, h_media_connection);
                    break;
		}

            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* Everything has been created and cloned OK. */
                system_status = MSM_STATUS_OK;
            }
            else
            {
                XDEBUG_ERR1_2("SYSTEMLOCATOR_Clone failed, Status code %#x ,hMC=0x%x ", status, h_media_connection);
	}
        } /* end if */
    } /* end for */

	if (found == XFALSE)
	{
		XDEBUG_ERR1_1("allocActiveConContext: didn't find a free play context for hMC=0x%x ",
				  h_media_connection);

		*ppActiveCon = NULL;
	}

	return (system_status);
}

/*---------------------------------------------------------------------------*/
/**
 * @brief  get an "active connections" context
 *
 * This function returns an "active connections" context for a specific
 * media connection.If the context is not allocated this is an error.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS getActiveConContext(MCM_MEDIACONN_HANDLE				  h_media_connection,
										 MSM_DEVICEMAN_ACTIVE_CONNECTION  **ppActiveCon)
{

	SYSTEM_STATUS                           system_status = MSM_STATUS_OK;
	XBOOL                                   found;
	int32_t									i;

	XDEBUG_DEFINE_FUNC_INFO("getActiveConContext");

	found = XFALSE;

	for(i=0 ; ((i < maxActiveConnections) && (found == XFALSE)) ; i++)
	{
		if(active_connections[i].h_media_connection == h_media_connection)
		{
			*ppActiveCon = &active_connections[i];
			found = XTRUE;
			system_status = MSM_STATUS_OK;

			XDEBUG_TRACE1_1("getActiveConContext: context for hMC=0x%x found ",
					h_media_connection);
		}
	}

	if (found == XFALSE)
	{
		XDEBUG_ERR1_1("getActiveConContext: didn't find an allocated context for hMC=0x%x ",
				  h_media_connection);

		*ppActiveCon = NULL;

		system_status = MSM_STATUS_NOT_OK;
	}

	return (system_status);

}

/*---------------------------------------------------------------------------*/
/**
 * @brief  deletes the active context
 *
 * This function deletes the active context allocated by the function
 * allocActiveConContext. If the active context pointer passed in is NULL
 *  then MSM_STATUS_OK is returned.
 *
 * @return  MSM_STATUS_OK if successful or the pointer passed in is NULL,
 *          failure status if an error occurred
 */
/*----------------deallocActiveConContext-------------------------------------*/
static SYSTEM_STATUS deallocActiveConContext(MSM_DEVICEMAN_ACTIVE_CONNECTION *pActiveCon)
{
    SYSTEM_STATUS system_status = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("deallocActiveConContext");

    /* Passing NULL to this function is OK and must not return an error. */
    if (pActiveCon != NULL)
    {
        if (pActiveCon->active_locator != SYSTEMLOCATOR_NULL_HANDLE)
        {
            SYSTEM_STATUS status;

            status = SYSTEMLOCATOR_Delete(pActiveCon->active_locator);

            if(!SYSTEM_STATUS_IS_OK (status))
            {
                 XDEBUG_ERR1_0("SYSTEMLOCATOR_Delete failed in deallocActiveConContext");

                 system_status = MSM_DEVICEMAN_STATUS_ERROR;
            }
        }

        pActiveCon->h_media_connection = MCM_MEDIACONN_HANDLE_INVALID;
    }
    return system_status;
}


/******************************************************************************
 *
 * MsmHandleResumeStreaming --
 *
 * Update the MFS component that streaming started/resumed
 * and raised an MSSI object regarding the new state.
 *
 * INPUTS
 *  mcmHandle  The MCM handle for which to raise the object
 * OUTPUTS
 *
 ******************************************************************************/
 SYSTEM_STATUS MsmHandleResumeStreaming(MCM_MEDIACONN_HANDLE mcmHandle)
{
	SYSTEM_STATUS			sysStatus =  MSM_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION    *pActive_connections;

	XDEBUG_DEFINE_FUNC_INFO("MsmHandleResumeStreaming");

	sysStatus = getActiveConContext(mcmHandle, &pActive_connections);
	if(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		 XDEBUG_ERR1_2(
		    "MsmHandleResumeStreaming: failed to find active context for mcmHandle "
		    "hMC=0x%x  , sysStatus = %#x ",
		    mcmHandle, sysStatus);
		return sysStatus;
	}

	XDEBUG_TRACE1_1("MsmHandleResumeStreaming: Before calling MFS_LOW_MGMT_Report_Running "
					"for hMC=0x%x ", mcmHandle);

	if (pActive_connections->active_locator != SYSTEMLOCATOR_NULL_HANDLE)
	{
        	  sysStatus = MFS_LOW_MGMT_Report_Running(pActive_connections->active_locator);

        	  XDEBUG_TRACE1_1("MsmHandleResumeStreaming: After calling MFS_LOW_MGMT_Report_Running "
					          "for hMC=0x%x ", mcmHandle);

        	  if(!SYSTEM_STATUS_IS_OK(sysStatus))
        	  {
		           XDEBUG_ERR1_3(
		              "MsmHandleResumeStreaming: failed to report MFS for start streaming "
		              "active_locator = %#x  , sysStatus = %#x,hMC=0x%x ",
		              pActive_connections->active_locator, sysStatus,mcmHandle);
		}

		sysStatus = handleraiseMssiObject(mcmHandle);
	}
	else if (pActive_connections->mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
	{
		sysStatus = handleraiseMssiObject(mcmHandle);
	}
	else
	{
		/*MISRA happy */
		XDEBUG_ERR1_3(
			    "The active_locator is null and it shuldn't be "
			    "active_locator = %#x  , sysStatus = %#x,hMC=0x%x ",
			    pActive_connections->active_locator, sysStatus,mcmHandle);

	}

	return sysStatus;
}


/******************************************************************************
 *
 * raiseMssiObject --
 *
 * Raises MSSI object with STREAMING_RESUMED for the given handle
 *
 * INPUTS
 *  mcmHandle  The MCM handle for which to raise the object
 * OUTPUTS
 *
 ******************************************************************************/
static SYSTEM_STATUS handleraiseMssiObject (MCM_MEDIACONN_HANDLE mcmHandle)
{
	SYSTEM_STATUS			sysStatus =  MSM_STATUS_OK;
    SYSTEMOBJECT_HANDLE  msoHandle;

	XDEBUG_DEFINE_FUNC_INFO("handleraiseMssiObject");

	XDEBUG_TRACE1_1("handleraiseMssiObject : Building MSSI object "
					"for streaming resumed, for hMC=0x%x ", mcmHandle);

	/* create system object */
	sysStatus = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_MSSI, &msoHandle);
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	 XDEBUG_ERR1_1(
	    "raiseMssiObject: failed to create system object, "
	    "sysStatus = %#x ",
	    sysStatus);
	}

	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		/* set the streaming status - SYSTEMOBJECT_MSSI_TYPE_STREAMING_RESUMED) */
		sysStatus = SYSTEMOBJECT_SetInteger(msoHandle,
		           SYSTEMOBJECT_MSSI_PROPID_I_TYPE,
		           SYSTEMOBJECT_MSSI_TYPE_STREAMING_RESUMED);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			XDEBUG_ERR1_1(
			   "raiseMssiObject: unable to SetInteger for "
			   "PROPID_I_TYPE of TYPE_STREAMING_RESUMED, "
			   "sysStatus = %#x ",
			   sysStatus);
		}
	}

    if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		  /* set the exception to NONE */
		  sysStatus = SYSTEMOBJECT_SetInteger(msoHandle,
		             SYSTEMOBJECT_MSSI_PROPID_I_REASON,
		             (uint32_t)SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION);
		  if (!SYSTEM_STATUS_IS_OK(sysStatus))
		  {
			  XDEBUG_ERR1_1(
			     "meta_prp raiseMssiObject: unable to SetInteger for "
			     "PROPID_I_REASONof SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION, "
			     "sysStatus = %#x ",
			     sysStatus);
		  }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		 XDEBUG_TRACE1_3(
		     "meta_prp raiseMssiObject: "
		     "hMC=0x%x "
		     "sysStatus = %#x "
		     "msoHandle = %#x ",
		     mcmHandle,
		     sysStatus,
		     msoHandle);

		 /* Raise MSSI Object here */
		 if (MSOListener != NULL)
		 {
			 (*MSOListener)(mcmHandle,
			    SYSTEMOBJECT_TYPE_MSSI,
			    sysStatus,
			    msoHandle);

		 	XDEBUG_TRACE1_1("handleraiseMssiObject : MSSI object "
							"for streaming resumed sent, for hMC=0x%x ", mcmHandle);
		 }
		 else
		 {
			  XDEBUG_ERR1_0("MSO Listener didn't registered");
		 }
    }

    return sysStatus;
}

static void handlePostponedActivities(MCM_MEDIACONN_HANDLE h_media_connection, MCM_MEDIACONN_ACTIVITY_TYPE activity_type, SYSTEM_STATUS activity_status)
{
	MSM_DEVICEMAN_ACTIVE_CONNECTION  *pActiveCon = NULL;
	MSM_STATUS			status = MSM_DEVICEMAN_STATUS_OK;
	MSM_DISPATCHER_MSG	message;

    XDEBUG_DEFINE_FUNC_INFO("handlePostponedActivities");

	status = getActiveConContext(h_media_connection, &pActiveCon);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		XDEBUG_ERR1_1("No active context found for hMC=0x%x ", h_media_connection);
	}
	else
	{
		if(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_RUN)
		{
			pActiveCon->is_run_in_progress = XFALSE;
			if (pActiveCon->is_stop_postponed == XTRUE)
			{
				MSM_MILESTONE_DBG_1("Activating POSTPONED MSM_DEVICEMAN_Stop for hMC=0x%x ", h_media_connection);
				pActiveCon->is_stop_postponed = XFALSE;

				if(SYSTEM_STATUS_IS_OK(activity_status))
				{
					/* Moving to run succeeded, now need to stop */
					status = MSM_DEVICEMAN_Stop(h_media_connection);
					if(!SYSTEM_STATUS_IS_OK(status))
					{
						/* Raise error notification to MCM */
						XDEBUG_ERR1_2("Failed to activate POSTPONED MSM_DEVICEMAN_Stop for hMC=0x%x, status=%#x ", h_media_connection, status);
						message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
						message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
						message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_STOP;
						message.message_data.notify_deviceman.activity				= MSM_MC_ACT_UNDEF;
						message.message_data.notify_deviceman.status				= MSM_DEVICEMAN_STATUS_ERROR;
						raiseActivityNotification(&message.message_data.notify_deviceman);
					}
				}
				else
				{
					/* Moving to run failed, no need to execute the postponed stop, raise succeeded stop notifiaction to MCM
					     as we already in stop state */
					MSM_MILESTONE_DBG_1("Moving to run failed, no need to execute the postponed stop, raise stop succeeded notification to MCM, hMC=0x%x ", h_media_connection);
					message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
					message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
					message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_STOP;
					message.message_data.notify_deviceman.activity				= MSM_MC_ACT_UNDEF;
					message.message_data.notify_deviceman.status				= MSM_DEVICEMAN_STATUS_OK;
					raiseActivityNotification(&message.message_data.notify_deviceman);
				}
			} /* (pActiveCon->is_stop_postponed == XTRUE) */
		} /* (activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE) */
		if(activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE)
		{
			pActiveCon->is_prepare_in_progress = XFALSE;
			if (pActiveCon->is_free_postponed == XTRUE)
			{
				MSM_MILESTONE_DBG_1("Activating POSTPONED MSM_DEVICEMAN_Free for hMC=0x%x ", h_media_connection);
				pActiveCon->is_free_postponed = XFALSE;

				if(SYSTEM_STATUS_IS_OK(activity_status))
				{
					/* Moving to run succeeded, now need to free */
					status = MSM_DEVICEMAN_Free(h_media_connection,pActiveCon->postponed_activity);
					if(!SYSTEM_STATUS_IS_OK(status))
					{
						/* Raise error notification to MCM */
						XDEBUG_ERR1_2("Failed to activate POSTPONED MSM_DEVICEMAN_Free for hMC=0x%x, status=%#x ", h_media_connection, status);
						message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
						message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
						message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
						message.message_data.notify_deviceman.activity				= pActiveCon->postponed_activity;
						message.message_data.notify_deviceman.status				= MSM_DEVICEMAN_STATUS_ERROR;
						raiseActivityNotification(&message.message_data.notify_deviceman);
					}
				}
				else
				{
					/* Moving to prepare failed, no need to execute the postponed free, raise succeeded free notifiaction to MCM
					     as we already in free state */
					MSM_MILESTONE_DBG_1("Moving to prepare failed, no need to execute the postponed free, raise free succeeded notification to MCM, hMC=0x%x ", h_media_connection);
					message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
					message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
					message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
					message.message_data.notify_deviceman.activity				= pActiveCon->postponed_activity;
					message.message_data.notify_deviceman.status				= MSM_DEVICEMAN_STATUS_OK;
					raiseActivityNotification(&message.message_data.notify_deviceman);
				}
			} /* (pActiveCon->is_free_postponed == XTRUE) */
		} /* (activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE) */
	}

	return;
}


/*===========================================================================*/
XBOOL MSM_IsConnOpen(void)
{

	XBOOL                                   found = XFALSE;
	int32_t									i;

	XDEBUG_DEFINE_FUNC_INFO("MSM_IsConnOpen");


	/* Currently only check for opened connections implemented, and MSM will not perform forced close.
	   Hence search  is till the first opened connection found */

	for(i=0 ; ((i < maxActiveConnections) && (found == XFALSE)) ; i++)
	{
		if(active_connections[i].h_media_connection != MCM_MEDIACONN_HANDLE_INVALID)
		{
			found = XTRUE;
			XDEBUG_ERR1_1("opened connection found  hMC=0x%x",active_connections[i].h_media_connection);
		}
	}


	return (found);


}

/**
 * @brief handle a given MS deviceman message on dispatcher context
 * @pre
 *
 * @param[in] p_message a deviceman msg to handle
 *
 * @temporal synchronous, immediate/long
 * @sa
 */
void handleMSDevicemanMsg (
    MSM_DEVICEMAN_MSG_MS_DEVICEMAN *p_message )
{

    XDEBUG_DEFINE_FUNC_INFO("handleMSDevicemanMsg");

    /* verify the type is valid*/
    XDEBUG_ASSERT((p_message->deviceman_type >= E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_INVALID) &&
		  (p_message->deviceman_type <= E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_LAST));

    /* call the handle function for each deviceman_type*/
    switch (p_message->deviceman_type)
    {

	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_PREPARE:
	    handleMSDevicemanPrepare(p_message->h_media_connection,
				     p_message->deviceman_data.prepare.activity,
				     &p_message->deviceman_data.prepare.media_connection_pbag);
	    break;
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_RUN:
	    handleMSDevicemanRun(p_message->h_media_connection,
				 &p_message->deviceman_data.run.media_connection_pbag);
	    break;
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_STOP:
	    handleMSDevicemanStop(p_message->h_media_connection);
	    break;
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_FREE:
	    handleMSDevicemanFree(p_message->h_media_connection,
				  p_message->deviceman_data.Free.activity);
	    break;
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_CLOSE:
	    handleMSDevicemanClose(p_message->h_media_connection);
	    break;
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_MS_CALLBACK:
	    handleDevicemanMSActivityResponseListener(p_message->h_media_connection,
						 p_message->deviceman_data.ms_callback.activity_type,
						 p_message->deviceman_data.ms_callback.activity,
						 p_message->deviceman_data.ms_callback.status);
	    break;
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_INVALID:
	case E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_LAST:
	    XDEBUG_ASSERT_ZERO("Invalid request");
	    break;
	default:
		 XDEBUG_ERR1_0("Unknown deviceman_type!");
		break;
    }
    return;
}


/**
 * @brief handle the run level requestmessage
  *
 * @param p_message a run level request message
 *
  * @sa
 */
void handleRunLevelRequestMsg (
    MSM_DISPATCHER_MSG_TYPE_RUN_LEVEL_REQUEST const*p_message )
{
    XDEBUG_DEFINE_FUNC_INFO("handleRunLevelRequestMsg");

    /* call the handle function */
	XDEBUG_TRACE1_2("Start MSM_RunLevelRequest2, new_level = %d, handle = %d ", p_message->new_level, p_message->handle);

	MSM_RunLevelRequest2 (p_message->new_level, p_message->handle);

    return;
}

/**
 * @brief send a message to MSM dispatcher task to
 * perform the task of ms deviceman prepare
 * @pre
 *
 * @param h_media_connection
 * @param activity
 * @param p_ms_media_connection_pbag
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void sendMSDevicemanPrepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG const*p_ms_media_connection_pbag)
{
    MSM_DISPATCHER_MSG	message;

    XDEBUG_DEFINE_FUNC_INFO("sendMSDevicemanPrepare");

    /* bulid request and send it to the dispatcher thread */
    message.type = E_MSM_DISPATCHER_MSG_TYPE_DEVICEMAN;
    message.message_data.deviceman.deviceman_type = E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_PREPARE ;
    message.message_data.deviceman.h_media_connection = h_media_connection;

    message.message_data.deviceman.deviceman_data.prepare.activity = activity;
    message.message_data.deviceman.deviceman_data.prepare.media_connection_pbag  = *p_ms_media_connection_pbag;

    if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Failed to send prepare request to MSM Dispatcher queue");
    }
    return ;
}

/**
 * @brief send a message to MSM dispatcher task to
 * perform the task of ms deviceman run
 * @pre
 *
 * @param h_media_connection
 * @param p_ms_media_connection_pbag
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void sendMSDevicemanRun(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG const*p_ms_media_connection_pbag)
{
    MSM_DISPATCHER_MSG	message;

    XDEBUG_DEFINE_FUNC_INFO("sendMSDevicemanRun");

    /* bulid request and send it to the dispatcher thread */
    message.type = E_MSM_DISPATCHER_MSG_TYPE_DEVICEMAN;
    message.message_data.deviceman.deviceman_type = E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_RUN;
    message.message_data.deviceman.h_media_connection = h_media_connection;

    message.message_data.deviceman.deviceman_data.run.media_connection_pbag  = *p_ms_media_connection_pbag;

    if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Failed to send run request to MSM Dispatcher queue");
    }
    return ;
}

/**
 * @brief send a message to MSM dispatcher task to
 * perform the task of ms deviceman stop
 * @pre
 *
 * @param h_media_connection
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void sendMSDevicemanStop(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    MSM_DISPATCHER_MSG	message;

    XDEBUG_DEFINE_FUNC_INFO("sendMSDevicemanStop");

    /* bulid request and send it to the dispatcher thread */
    message.type = E_MSM_DISPATCHER_MSG_TYPE_DEVICEMAN;
    message.message_data.deviceman.deviceman_type = E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_STOP;
    message.message_data.deviceman.h_media_connection = h_media_connection;

    if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Failed to send stop request to MSM Dispatcher queue");
    }
    return;
}

/**
 * @brief send a message to MSM dispatcher task to
 * perform the task of ms deviceman free
 * @pre
 *
 * @param h_media_connection
 * @param activity
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void sendMSDevicemanFree(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity)
{
    MSM_DISPATCHER_MSG	message;

    XDEBUG_DEFINE_FUNC_INFO("sendMSDevicemanFree");



    /* bulid request and send it to the dispatcher thread */
    message.type = E_MSM_DISPATCHER_MSG_TYPE_DEVICEMAN;
    message.message_data.deviceman.deviceman_type = E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_FREE;
    message.message_data.deviceman.h_media_connection = h_media_connection;

    message.message_data.deviceman.deviceman_data.Free.activity = activity;

    if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Failed to send free request to MSM Dispatcher queue");
    }
    return ;
}

/**
 * @brief send a message to MSM dispatcher task to
 * perform the task of get speed
 * @pre
 *
 * @param h_media_connection to perform the task on it
 *
 * @temporal synchronous, immediate
 * @sa
 */
void sendMSDevicemanClose(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    MSM_DISPATCHER_MSG	message;
    XDEBUG_DEFINE_FUNC_INFO("sendMSDevicemanClose");

    /* bulid request and send it to the dispatcher thread */
    message.type = E_MSM_DISPATCHER_MSG_TYPE_DEVICEMAN;
    message.message_data.deviceman.deviceman_type = E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_CLOSE;
    message.message_data.deviceman.h_media_connection = h_media_connection;

    if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
    {
	XDEBUG_ASSERT_ZERO("Failed to send close request to MSM Dispatcher queue");
    }
    return;
}
/**
 * @brief handle ms deviceman prepare on dispatcher context
 *  by calling ms_deviceman_prepare
 * @pre
 *
 * @param h_media_connection
 * @param activity
 * @param p_ms_media_connection_pbag
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void handleMSDevicemanPrepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag)
{
    SYSTEM_STATUS sysStatus = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("handleMSDevicemanPrepare");

    sysStatus = MS_DEVICEMAN_Prepare(h_media_connection,activity,
				     p_ms_media_connection_pbag);

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ASSERT_ZERO("MS_DEVICEMAN_Prepare failed");
    }

    return;
}

/**
 * @brief handle ms deviceman run on dispatcher context
 *  by calling ms_deviceman_run
 * @pre
 *
 * @param h_media_connection
 * @param p_ms_media_connection_pbag
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void handleMSDevicemanRun(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag)
{
    SYSTEM_STATUS sysStatus = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION *pActiveCon;

    XDEBUG_DEFINE_FUNC_INFO("handleMSDevicemanRun");

    sysStatus = MS_DEVICEMAN_Run(h_media_connection,
				 p_ms_media_connection_pbag);
    notifyFsmAboutRun(h_media_connection);
    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ASSERT_ZERO("MS_DEVICEMAN_Run failed");
    }


	sysStatus = getActiveConContext(h_media_connection, &pActiveCon);
	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		if(IS_SERVER_SIDE_MC(pActiveCon->mc_type))
		{
			handlePostponedActivities(h_media_connection,
									MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
									sysStatus);
		}
	}

    return;
}


/**
 * @brief handle ms deviceman stop on dispatcher context
 *  by calling edge fsm (which will call eventually to ms_deviceman_stop)
 * @pre
 *
 * @param h_media_connection
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void handleMSDevicemanStop(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    SYSTEM_STATUS 	 sysStatus = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("handleMSDevicemanStop");

	notifyFsmAboutStop(h_media_connection);

    /* call MS to stop*/
    sysStatus = MS_DEVICEMAN_Stop(h_media_connection);
    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ASSERT_ZERO("MS_DEVICEMAN_Stop failed");
    }
    return ;
}


/**
 * @brief handle ms deviceman free on dispatcher context
 *  by calling ms_deviceman_free
 * @pre
 *
 * @param h_media_connection
 * @param activity
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void handleMSDevicemanFree(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity)
{
    SYSTEM_STATUS sysStatus = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("handleMSDevicemanFree");

    sysStatus = MS_DEVICEMAN_Free(h_media_connection,activity);

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ASSERT_ZERO("MS_DEVICEMAN_Free failed");
    }

    return ;
}
static SYSTEM_STATUS handleMSTruncateSegmentDownload(MCM_MEDIACONN_HANDLE	h_media_connection,
											MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE	truncate_type)
{
	SYSTEM_STATUS   					status = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION		*pActiveCon;

    XDEBUG_DEFINE_FUNC_INFO("handleMSTruncateSegmentDownload");

	status =  getActiveConContext(h_media_connection,&pActiveCon);
	XDEBUG_CHECK_STATUS(status,("getActiveConContext failed,(hMC=0x%x),status =%d", h_media_connection,status));

	if (SYSTEM_STATUS_IS_OK(status))
	{
		status =  MS_DEVICEMAN_TruncateSegmentedDownload(h_media_connection,truncate_type);
		XDEBUG_CHECK_STATUS(status,("MS_DEVICEMAN_TruncateSegmentedDownload failed,(hMC=0x%x)", h_media_connection));
	}
	if (SYSTEM_STATUS_IS_OK(status))
	{
		status = MSMCOMMON_UTL_acquireSemaphore(DownloadSegmentSyncSem);
		XDEBUG_CHECK_STATUS(status,("MS_DEVICEMAN_TruncateSegmentedDownload failed,(hMC=0x%x)", h_media_connection));
		if(!SYSTEM_STATUS_IS_OK(pActiveCon->segment_download_truncate_status))
		{
			status = pActiveCon->segment_download_truncate_status;
		}
	}

	return status;
}
/**
 * @brief handle ms deviceman close on dispatcher context
 *  by calling ms_deviceman_close
 * @pre
 *
 * @param h_media_connection
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void handleMSDevicemanClose(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    SYSTEM_STATUS sysStatus = MSM_DEVICEMAN_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("handleMSDevicemanClose");

    sysStatus = MS_DEVICEMAN_Close(h_media_connection);

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ASSERT_ZERO("MS_DEVICEMAN_Close failed");
    }

	notifyFsmAboutClose(h_media_connection);

    return;
}

/**
 * @brief handle stop activity callback on dispatcher context
 * by raise the notification and update edge fsm about it.
 * @pre
 *
 * @param p_notify_deviceman structure that hold info of received stop state
 *
 * @temporal synchronous, immediate
 * @sa
 */
static void handleStopCallback (MSM_DEVICEMAN_MSG_LISTENER_DEVICEMAN const*p_notify_deviceman)
{
	/* update the fsm about client request callback */
	notifyFsmAboutStopCallback(p_notify_deviceman->h_media_connection);
    raiseActivityNotification(p_notify_deviceman);
    return;
}
/**
 * @brief handle the given mso object on dispatcher context,
 * if it's EOCI call handleMSEdge function
 * otherwise, raise the mso object to mcm
 * @pre the givem mso object was caught by dispatcher listner mso update
 *
 * @param notify_mso structure that hold info of received MSO
 *
 * @temporal synchronous, immediate
 * @sa
 */
void handleUpdateMSO(MSM_DISPATCHER_MSG_LISTENER_MSO const*p_notify_mso)
{
    SYSTEMOBJECT_TYPE mso_type;
    SYSTEM_STATUS sysStatus;

    XDEBUG_DEFINE_FUNC_INFO("handleUpdateMSO");

    sysStatus = SYSTEMOBJECT_GetType(p_notify_mso->mso_handle, &mso_type);
    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ASSERT_ZERO("Unable to get system object type");
    }

    /* if MSO is EOCI handle it in edge fsm
       (check whether it was raised by hole or edge)*/
    if (mso_type == SYSTEMOBJECT_TYPE_EOCI )
    {
		handleMSEdge(p_notify_mso);
    }
    else /* otherwise raise it to MSOListener */
    {
		raiseMSONotification(p_notify_mso);
    }
    return;
}

/**
 * @brief call MSOListener with the values in the given sturct
 * if MSOListener is null, print debug error
 *
 * @param p_notify_mso hold the param to send to MSOListener
 * @temporal synchronous, immediate
 */
void raiseMSONotification(MSM_DISPATCHER_MSG_LISTENER_MSO const*p_notify_mso )
{
    XDEBUG_DEFINE_FUNC_INFO("raiseMSONotification");

    if (MSOListener != NULL)
    {
	(*MSOListener)(p_notify_mso->h_media_connection,
		       p_notify_mso->mso_type,
		       p_notify_mso->mso_status,
		       p_notify_mso->mso_handle);
    }
    else
    {
	XDEBUG_ERR1_0("raiseMSONotification: Can not update MCM with MSO, listner is NULL");
    }
    return;
}
/**
 * @brief call Activity Response Listener with the values in the given sturct
 * if ActivityResponseListener is null, print debug error
 *
 * @param p_notify_deviceman
 * @temporal synchronous, immediate/long
 */
static void raiseActivityNotification(MSM_DEVICEMAN_MSG_LISTENER_DEVICEMAN const*p_notify_deviceman )
{
    XDEBUG_DEFINE_FUNC_INFO("raiseActivityNotification");

    XDEBUG_TRACE1_1("raise up activity type = %d ",
		    p_notify_deviceman->activity_type);

    if (ActivityResponseListener != NULL)
    {


    XDEBUG_TRACE1_4("MSM Raising notification for "
        "hMC=0x%x, activity=%#x, activity_type=%#x, status=%#x ",
        p_notify_deviceman->h_media_connection,
        p_notify_deviceman->activity,
        p_notify_deviceman->activity_type,
	    p_notify_deviceman->status);

	(*ActivityResponseListener)(
	    p_notify_deviceman->h_media_connection,
	    p_notify_deviceman->activity_type,
	    p_notify_deviceman->activity,
	    p_notify_deviceman->status);
    }
    else
    {
	XDEBUG_ERR1_0("Can not update MCM with ActivityResponseListener, listner is NULL");
    }
    return;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief  get a vfile locator by h_media_connection (stored in PlayContext)
 *
 * This function returns a vfile locator for a specific media connection.
 * If the context is not allocated this is an error.
 *
 * @return	MSM_STATUS_OK if successful,
 *			failure status if an error occurred
 */
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS getVfileLocatorByMCMcon(MCM_MEDIACONN_HANDLE	 h_media_connection,
											 SYSTEMLOCATOR_Handle    *vfile_locator)
{

	SYSTEM_STATUS                    status = MSM_STATUS_NOT_OK;
	MSM_DEVICEMAN_PLAYBACK_CONTEXT  *pPlayContext;

	XDEBUG_DEFINE_FUNC_INFO("getVfileLocatorByMCMcon");

	status = getPlayContext(h_media_connection,&pPlayContext);
	if (SYSTEM_STATUS_IS_OK(status))
	{
		*vfile_locator = pPlayContext->vfile_locator;
		status = MSM_STATUS_OK;
	}
	else
	{
			XDEBUG_ERR1_1("getPlayContext: didn't find an allocated context for hMC=0x%x ",
				  h_media_connection);
	}

	return (status);
}

/******************************************************************************/
static void MS_IMPORT_AllocateResources_Completed_Callback_Function(MS_EXPORT_STATUS status, MS_EXPORT_CONN h_media_connection)
{
	SYSTEM_STATUS                    msmStatus = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION *pActive_connections;
	MSM_DISPATCHER_MSG				 message;

	XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_AllocateResources_Completed_Callback_Function");

	/* Get pActive_connections */
	msmStatus = getActiveConContext((MCM_MEDIACONN_HANDLE)h_media_connection, &pActive_connections);
	if(!SYSTEM_STATUS_IS_OK(msmStatus))
	{
		/* We have a problem with getting the active connection for the given mcon handle */
		XDEBUG_ERR1_1("failed to get the active_connections for the given (hMC=0x%x)", h_media_connection);
		msmStatus = MSM_DEVICEMAN_STATUS_ERROR;
	}

	if (SYSTEM_STATUS_IS_OK(msmStatus))
	{
		if(status == MS_EXPORT_STATUS_OK)
		{
			XDEBUG_TRACE1_1("MS_IMPORT_AllocateResources passed successfully, (hMC=0x%x)", pActive_connections->h_media_connection);
			/* MS resources were allocated, mark it, and check if need to import VNFF (VNFF is imported only once on the first prepration of the mcon,
			   on mcon retries we skip this step */
			pActive_connections->NeedToCallMS_IMPORT_DestroyResources = XTRUE;
			if (pActive_connections->is_VNFF_imported == XFALSE)
			{
				/* Need to import */
				/* Note: in case of ERROR in MDI or MS, we currently aren't calling MSM_IMPORT_NFF_DestroyVNFF which means that the Import NFF descriptor
				    is still allocated. Since the prepare failed, the free func won't be call, but this is handled because the func MSM_IMPORT_NFF_DestroyVNFF
					is called in the close func)  */
				msmStatus = MSM_IMPORT_NFF_ImportVNFF(h_media_connection, pActive_connections->active_locator, MSM_IMPORT_NFF_ImportVNFF_Completed_Callback_Function);
				if (!SYSTEM_STATUS_IS_OK(msmStatus))
				{
					XDEBUG_ERR1_1("MSM_IMPORT_NFF_ImportVNFF failed, hMC=0x%x",h_media_connection);
					msmStatus = MSM_DEVICEMAN_STATUS_ERROR;
				}
			}
			else
			{
				/* No need to import, call MDI */
				if (!SYSTEM_STATUS_IS_OK(MDI_DEVICEMAN_Prepare(h_media_connection,
					MSM_MC_ACT_OPEN_INDEX_FILES,
					&pActive_connections->param_bag)))
				{
					XDEBUG_ERR1_1("MDI_DEVICEMAN_Prepare hMC=0x%x activity MSM_MC_ACT_OPEN_INDEX_FILES failed ", h_media_connection);
					msmStatus = MSM_DEVICEMAN_STATUS_ERROR;
				}
			}
		}
		else
		{
			XDEBUG_ERR1_2("MS_IMPORT_AllocateResources failed!, (hMC=0x%x), status = 0x%x", h_media_connection, status);
			msmStatus = MSM_DEVICEMAN_STATUS_HTTP_ERROR_COULDNT_CONNECT;
		}
	}

	/* In case of failure - notify MCM */
	if (!SYSTEM_STATUS_IS_OK(msmStatus))
	{
		message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
		message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
		message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE;
		message.message_data.notify_deviceman.activity				= MSM_MC_ACT_OPEN_INDEX_FILES;
		message.message_data.notify_deviceman.status				= msmStatus;

		if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
		{
			XDEBUG_ERR1_1("failed to send E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN message to dispatcher task, hMC=0x%x",
				h_media_connection);
		}
	}

	return ;
}
/******************************************************************************/
static void MS_IMPORT_DestroyResources_Completed_Callback_Function(MS_EXPORT_STATUS status, MS_EXPORT_CONN h_media_connection)
{
	SYSTEM_STATUS                    msmStatus = MSM_DEVICEMAN_STATUS_OK;
	MSM_DEVICEMAN_ACTIVE_CONNECTION *pActive_connections;
	MSM_DISPATCHER_MSG				 message;

	XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_DestroyResources_Completed_Callback_Function");

	/* Get pActive_connections */
	msmStatus = getActiveConContext((MCM_MEDIACONN_HANDLE)h_media_connection, &pActive_connections);
	if(!SYSTEM_STATUS_IS_OK(msmStatus))
	{
		/* We have a problem with getting the active connection for the given mcon handle */
		XDEBUG_ERR1_1("failed to get the active_connections for the given (hMC=0x%x)", h_media_connection);
		msmStatus = MSM_DEVICEMAN_STATUS_ERROR;
	}

	if (SYSTEM_STATUS_IS_OK(msmStatus))
	{
		if(status == MS_EXPORT_STATUS_OK)
		{
			/* MS resources were desroyed */
			XDEBUG_TRACE1_1("MS_IMPORT_DestroyResources passed successfully, (hMC=0x%x)", pActive_connections->h_media_connection);
		}
		else
		{
			XDEBUG_ERR1_2("MS_IMPORT_DestroyResources failed!, (hMC=0x%x), status = 0x%x", h_media_connection, status);
			pActive_connections->status 		= MSM_DEVICEMAN_STATUS_ERROR;
			pActive_connections->activity		= MSM_MC_ACT_OPEN_INDEX_FILES;
			pActive_connections->activity_type	= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
		}
		/* In any case, since we are in free stage, try to free as much as possible */
		/* Currently we don't need to destroy the VNFF - see comment on the call to MSM_IMPORT_NFF_ImportVNFF(), so continue with MS */
		sendMSDevicemanFree(h_media_connection, MSM_MC_ACT_OPEN_INDEX_FILES);
	}

	/* In case of failure - notify MCM */
	if (!SYSTEM_STATUS_IS_OK(msmStatus))
	{
		message.type = E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN;
		message.message_data.notify_deviceman.h_media_connection	= h_media_connection;
		message.message_data.notify_deviceman.activity_type			= MCM_MEDIACONN_ACTIVITY_TYPE_FREE;
		message.message_data.notify_deviceman.activity				= MSM_MC_ACT_OPEN_INDEX_FILES;
		message.message_data.notify_deviceman.status				= msmStatus;

		if (MSM_OS_Send_MessageEx(MSMDispatcherTaskHandle, &message, sizeof(message)) != MSM_OS_STATUS_OK)
		{
			XDEBUG_ERR1_1("failed to send E_MSM_DISPATCHER_MSG_TYPE_LISTENER_DEVICEMAN message to dispatcher task, hMC=0x%x",
				h_media_connection);
		}
	}

	return ;
}
/******************************************************************************/
static void MS_IMPORT_DestroyResources_Completed_Callback_Function_Kipul(MS_EXPORT_STATUS status, MS_EXPORT_CONN h_media_connection)
{

	XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_DestroyResources_Completed_Callback_Function_Kipul");

	if(status == MS_EXPORT_STATUS_OK)
	{
		XDEBUG_TRACE1_1("MS_IMPORT_DestroyResources passed successfully, (hMC=0x%x)", (MCM_MEDIACONN_HANDLE)h_media_connection);
	}
	else
	{
		XDEBUG_ERR1_2("MS_IMPORT_DestroyResources failed!, (hMC=0x%x), status = 0x%x", (MCM_MEDIACONN_HANDLE)h_media_connection, status);
	}

	return ;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief  Sets the maxPlayConnections and maxActiveConnections.
 *
 * This function gets the Max number of Play and Active Connections and set
 * staticv local variables maxPlayConnections and maxActiveConnections.
 */
/*---------------------------------------------------------------------------*/
static void setConnectionMaxValues(void)
{
    XDEBUG_DEFINE_FUNC_INFO("setConnectionMaxValues");

    /* Read the values for max connections from system config file. */
    maxPlayConnections = MSMUTL_GetMaxPlayConnections();

    XDEBUG_TRACE1_1("maxPlayConnections = [%d]", maxPlayConnections);

    maxActiveConnections =  MSMUTL_GetMaxActiveConnections();

    XDEBUG_TRACE1_1("maxActiveConnections = [%d]", maxActiveConnections);

    if (maxPlayConnections == 0 || maxActiveConnections == 0)
    {
        XDEBUG_ERR1_2("setConnectionMaxValues failed, maxPlayConnections = [%d] , maxActiveConnections = [%d]",maxPlayConnections ,maxActiveConnections);
    }
}

static SYSTEM_STATUS createPlayConectionArrayAndInitialse(void)
{
    SYSTEM_STATUS status;
    int i;

    XDEBUG_DEFINE_FUNC_INFO("createPlayConectionArrayAndInitialse");

    status = MSMUTL_memAlloc(( maxPlayConnections * sizeof(MSM_DEVICEMAN_PLAYBACK_CONTEXT)),((void**)&play_contexts));

    if (SYSTEM_STATUS_IS_OK(status))
    {
        for ( i = 0 ; i < maxPlayConnections ; i++)
        {
            play_contexts[i].h_media_connection = MCM_MEDIACONN_HANDLE_INVALID;
            play_contexts[i].vfile_locator      = SYSTEMLOCATOR_NULL_HANDLE;
        }
    }
    else
    {
        XDEBUG_ERR1_0("MSMUTL_memAlloc failed, when trying to allocate memory for play_contexts");
    }

    return status;
}


static SYSTEM_STATUS createActiveConectionArrayAndInitialse(void)
{
    SYSTEM_STATUS status;
    int i;

    XDEBUG_DEFINE_FUNC_INFO("createActiveConectionArrayAndInitialse");

    status = MSMUTL_memAlloc(( maxActiveConnections * sizeof(MSM_DEVICEMAN_ACTIVE_CONNECTION)),((void**)&active_connections));

    if (SYSTEM_STATUS_IS_OK(status))
    {
        for (i = 0 ; i < maxActiveConnections ; i++)
        {
            active_connections[i].h_media_connection = MCM_MEDIACONN_HANDLE_INVALID;
            active_connections[i].active_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
            active_connections[i].activity_type = MCM_MEDIACONN_ACTIVITY_TYPE_BASE ;
            active_connections[i].is_ms_run = XFALSE;
            active_connections[i].is_mdi_run = XFALSE;
            active_connections[i].is_mdi_prepared = XFALSE;
            active_connections[i].is_run_in_progress = XFALSE;
            active_connections[i].is_stop_postponed = XFALSE;
            active_connections[i].mc_type = MCM_MEDIACONN_TYPE_BASE;
            active_connections[i].is_VNFF_imported = XFALSE;
            active_connections[i].NeedToCallMS_IMPORT_DestroyResources = XFALSE;
        }
    }
    else
    {
        XDEBUG_ERR1_0("MSMUTL_memAlloc failed, when trying to allocate memory for active_connections");
    }

    return status;
}


static SYSTEM_STATUS getParamBagValue(MSM_PARAMS_BAG_CONN_PARAMS_BAG *param_bag,
                                      MCM_MEDIACONN_HANDLE h_media_connection,
                                      MCM_MEDIACONN_TYPE mc_type,
                                      SYSTEMLOCATOR_Handle source_locator,
                                      SYSTEMLOCATOR_Handle destination_locator,
									  SYSTEMOBJECT_HANDLE capi_handle)
{
    SYSTEM_STATUS 		status;
	uint32_t 	  		protection_type;
	SYSTEMOBJECT_TYPE 	object_type;
    SYSTEM_STATUS  		ret_status 		= MSM_DEVICEMAN_STATUS_OK;
    uint32_t       		shrecId			= 0x7fffffffU;
    uint32_t       		vfileId			= 0x7fffffffU;


    XDEBUG_DEFINE_FUNC_INFO("getParamBagValue");

    param_bag->params_bit_mask	= MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;
    param_bag->record_open_type = MSM_PARAMS_BAG_RECORD_OPEN_TYPE_UNDEFINED;
    param_bag->protection_type	= MSM_PARAMS_BAG_PROTECTION_TYPE_NONE;

	if(capi_handle != SYSTEMOBJECT_HANDLE_INVALID)
	{
		status = SYSTEMOBJECT_GetType(capi_handle, &object_type);
		XDEBUG_CHECK_STATUS(status,("SYSTEMOBJECT_GetType Failed - capi_handle=%#x, status=%#x, mCon=%#x",
									capi_handle, status, h_media_connection));

		if(object_type == SYSTEMOBJECT_TYPE_CAPI)
		{
			status = SYSTEMOBJECT_GetInteger(capi_handle, SYSTEMOBJECT_CAPI_PROPID_I_CONTENT_PROTECTION_TYPE, &protection_type);
		    			XDEBUG_CHECK_STATUS(status,("SYSTEMOBJECT_GetInteger Failed to get SYSTEMOBJECT_ESI_PROPID_I_TYPE"
													" - capi_handle=%#x, status=%#x, mCon=%#x",
													capi_handle, status, h_media_connection));
			if(protection_type == SYSTEMOBJECT_CAPI_CONTENT_PROTECTION_TYPE_CA)
			{
			    param_bag->protection_type = MSM_PARAMS_BAG_PROTECTION_TYPE_CA;
			}
			else if(protection_type == SYSTEMOBJECT_CAPI_CONTENT_PROTECTION_TYPE_DRM)
			{
			    param_bag->protection_type = MSM_PARAMS_BAG_PROTECTION_TYPE_DRM;
			}
			else
			{
				XDEBUG_ERR1_1("Unexpcted protection type  %#x ", protection_type);
				status = MSM_DEVICEMAN_STATUS_ERROR;
			}
		}
	}


    if(mc_type == MCM_MEDIACONN_TYPE_RECORDING || mc_type == MCM_MEDIACONN_TYPE_IPTV_RECORDING)
    {
        XBOOL IsAppend;

        status = MSMUTL_GetShrecIdByShrecLocator(destination_locator, &shrecId);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /*
              As MSMUTL_GetShrecIdByShrecLocator basically used for debug purpose,
              print out an error, ignore its failure and continue.
            */
            XDEBUG_ERR1_1("MSMUTL_GetShrecIdByShrecLocator failed, Status code %#x ", status);
        }

       		if(mc_type == MCM_MEDIACONN_TYPE_RECORDING)
		{
		MSM_MILESTONE_DBG_2("MSM_DEVICEMAN_Open for record: "
		   "hMC=0x%x, shrec=s%d Starts...",
			h_media_connection,
			shrecId);
		}
		if(mc_type == MCM_MEDIACONN_TYPE_IPTV_RECORDING)
			{
			MSM_MILESTONE_DBG_2("MSM_DEVICEMAN_Open for IPTV record: "
			"hMC=0x%x, shrec=s%d Starts...",
				h_media_connection,
				shrecId);
		}



        /* calling to mfs_low to check for append */
        status = MFS_LOW_SRV_Shrec_IsAppend (destination_locator, &IsAppend);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            XDEBUG_ERR1_3("MFS_LOW_SRV_Shrec_IsAppend hMC=0x%x "
                  "media connection type %d failed, Status code %#x ",
                  h_media_connection,
                  mc_type,
                  status);
            /* Update return status as the error received from sub-component */
            ret_status = status;
        }
        else
        {
            if (IsAppend == XTRUE)
            {
                param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE;
                param_bag->record_open_type = MSM_PARAMS_BAG_RECORD_OPEN_TYPE_APPEND;
                /*decide when MSM_PARAMS_BAG_RECORD_OPEN_TYPE_AFTER_EXCEPTION is used */

                MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Open: "
                   "hMC=0x%x will be opened for append an existing recording ",
                    h_media_connection);
            }
            else
            {
                param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE;
                param_bag->record_open_type = MSM_PARAMS_BAG_RECORD_OPEN_TYPE_NEW;
            }
        }
    }
    else if(    (mc_type == MCM_MEDIACONN_TYPE_PLAYBACK) ||
                (mc_type == MCM_MEDIACONN_TYPE_PLAY_TO_HTTP) ||
                (mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION) ||
                (mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP)||
                (mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)||
		(mc_type == MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP) ||
                (mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP)||
                (mc_type == MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD))
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        status = MSMUTL_GetShrecIdAndVfileIdByVfileLocator(source_locator, &shrecId, &vfileId);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /*
              As MSMUTL_GetShrecIdAndVfileIdByVfileLocator basically used for debug purpose,
              print out an error, ignore its failure and continue.
            */
            XDEBUG_WARN1_1("MSMUTL_GetShrecIdAndVfileIdByVfileLocator failed, Status code %#x ",status);

            status = MSM_DEVICEMAN_STATUS_OK;
        }

        if(mc_type == MCM_MEDIACONN_TYPE_PLAYBACK)
        {
            MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for playback: "
               "hMC=0x%x, shrec=s%d, vfile=%#x Starts... ",
                h_media_connection,
                shrecId,
                vfileId);
        }
        else if(mc_type == MCM_MEDIACONN_TYPE_PLAY_TO_HTTP)
        {
            MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for playback to HTTP: "
               "hMC=0x%x, shrec=s%d, vfile=%#x Starts... ",
                h_media_connection,
                shrecId,
                vfileId);
        }
        else if(mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP)
        {
            MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for playback NFF from HTTP: "
               "hMC=0x%x, shrec=s%d, vfile=%#x Starts... ",
                h_media_connection,
                shrecId,
                vfileId);
        }
        else if(mc_type == MCM_MEDIACONN_TYPE_SUBSTITUTION)
        {
            MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for substitution playback"
               " hMC=0x%x, shrec=s%d, vfile=%#x Starts...",
                h_media_connection,
                shrecId,
                vfileId);
        }
        else if(mc_type == MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP)
        {
            MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for play NFF to HTTP: "
                "hMC=0x%x, shrec=s%d, vfile=%#x Starts...",
                h_media_connection,
                shrecId,
                vfileId);
        }
        else if(mc_type == MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP)
	{
		MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for Transcode to HTTP: "
		   "hMC=0x%x, shrec=s%d, vfile=%#x Starts... ",
			h_media_connection,
			shrecId,
			vfileId);
	}
	else if(mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP)
	{
		MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for playback download smooth streaming to HTTP: "
		   "hMC=0x%x, shrec=s%d, vfile=%#x Starts... ",
			h_media_connection,
			shrecId,
			vfileId);
	}
        else if(mc_type == MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD)
        {
            MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for download smooth streaming download segemnt: "
                "hMC=0x%x, shrec=s%d, vfile=%#x Starts...",
                h_media_connection,
                shrecId,
                vfileId);
        }
        else
        {
            /*
             MISRA happy ;-)
            */
        }
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for stream from HTTP: "
                       "hMC=0x%x, source_locator=%#x, destination_locator=%#x Starts... ",
                        h_media_connection,
                        source_locator,
                        destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_LIVE_TO_HTTP)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for live to HTTP: "
                       "hMC=0x%x, source_locator=%#x, destination_locator=%#x Starts... ",
                        h_media_connection,
                        source_locator,
                        destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for IPTV live: "
                       "hMC=0x%x, source_locator=%#x, destination_locator=%#x Starts... ",
                        h_media_connection,
                        source_locator,
                        destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_IPTV_LIVE_TO_HTTP)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for IPTV live to HTTP: "
                       "hMC=0x%x, source_locator=%#x, destination_locator=%#x Starts... ",
                        h_media_connection,
                        source_locator,
                        destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_LIVE)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for stream OTT ABR live:"
           " hMC=0x%x source_locator=%#x, destination_locator=%#x Starts...",
            h_media_connection,
            source_locator,
            destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_OTT_ABR_VOD)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for stream OTT ABR VOD:"
           " hMC=0x%x source_locator=%#x, destination_locator=%#x Starts...",
            h_media_connection,
            source_locator,
            destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for smooth streaming VOD:"
           " hMC=0x%x source_locator=%#x, destination_locator=%#x Starts...",
            h_media_connection,
            source_locator,
            destination_locator);
    }
	else if(mc_type == MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE)
	{
		param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

		MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for smooth streaming Live:"
		   " hMC=0x%x source_locator=%#x, destination_locator=%#x Starts...",
			h_media_connection,
			source_locator,
			destination_locator);
	}
    else if(mc_type == MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for MP2TS_IP_CAPTURE:"
           " hMC=0x%x source_locator=%#x, destination_locator=%#x Starts...",
            h_media_connection,
            source_locator,
            destination_locator);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_BDL_RECORDING)
    {
        /* in BDL this values is just for initialization. MS will ignore it and will open always in append */
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE;

        MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Open for BDL_Recording: "
           "hMC=0x%x, Starts... ",
            h_media_connection);
    }

    else if(mc_type == MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD)
    {
        /* in MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD MS will always open it as append */
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_1("MSM_DEVICEMAN_Open for SEGMENTED DOWNLOAD recording: "
           "hMC=0x%x, Starts... ",
            h_media_connection);
    }
    else if(mc_type == MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE)
    {
        param_bag->params_bit_mask = MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE;

        MSM_MILESTONE_DBG_3("MSM_DEVICEMAN_Open for play from HORIZONTAL_FILE: "
           "hMC=0x%x, source_locator=%#x, destination_locator=%#x Starts... ",
            h_media_connection,
            source_locator,
            destination_locator);
    }
    else
    {
         XDEBUG_ERR1_1("Unexpected media connection type %d ",mc_type);
         ret_status = MSM_DEVICEMAN_STATUS_ERROR;
    }

    return ret_status;

}

/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UpdateVfileLocator(
		MCM_MEDIACONN_HANDLE        h_media_connection,
		SYSTEMLOCATOR_Handle		vfile_locator)
{
	SYSTEM_STATUS						sysStatus = MSM_DEVICEMAN_STATUS_OK;
	SYSTEM_STATUS						sysLocStatus = SYSTEMLOCATOR_STATUS_OK;
    MSM_DEVICEMAN_ACTIVE_CONNECTION		*pActive_connections;
	MSM_DEVICEMAN_PLAYBACK_CONTEXT		*pPlayContext;
	SYSTEMLOCATOR_Handle				cloned_vfile_locator = SYSTEMLOCATOR_NULL_HANDLE;

	XDEBUG_DEFINE_FUNC_INFO("MSM_DEVICEMAN_UpdateVfileLocator");

	sysStatus = getActiveConContext(h_media_connection, &pActive_connections);
	XDEBUG_CHECK_STATUS(sysStatus,("getMSMspContext failed,(hMC=0x%x)", h_media_connection));

	if(SYSTEM_STATUS_IS_OK(sysStatus))
	{

		sysStatus = MSM_DEVICEMAN_STATUS_OK;
		/* Clone the vfile_locator, as MSM_SP uses it later on and also deletes it when the mcon is closed */
		sysLocStatus = SYSTEMLOCATOR_Clone(vfile_locator, &cloned_vfile_locator);
		if (!SYSTEM_STATUS_IS_OK(sysLocStatus))
		{
			XDEBUG_ERR1_2("(hMC=0x%x): failed to clone the vfile_locator (0x%x)", h_media_connection, vfile_locator);
			sysStatus = MSM_DEVICEMAN_STATUS_ERROR;
		}

		if( pActive_connections->active_locator != SYSTEMLOCATOR_NULL_HANDLE )
		{
            sysStatus = SYSTEMLOCATOR_Delete(pActive_connections->active_locator);

            if(!SYSTEM_STATUS_IS_OK (sysStatus))
            {
                 XDEBUG_ERR1_2("SYSTEMLOCATOR_Delete failed for pActive_connections->active_locator, status=%#x, hMC=0x%x ", sysStatus, h_media_connection );

                 sysStatus = MSM_DEVICEMAN_STATUS_ERROR;
            }
        }

		if (SYSTEM_STATUS_IS_OK(sysStatus))
		{
			/* Update the vfile locator */
			pActive_connections->active_locator = cloned_vfile_locator;

		}
	}

	sysStatus = getPlayContext(h_media_connection,&pPlayContext);
	if (SYSTEM_STATUS_IS_OK(sysStatus))
	{
		pPlayContext->vfile_locator = cloned_vfile_locator;
		sysStatus = MSM_DEVICEMAN_STATUS_OK;
	}
	else
	{
			XDEBUG_ERR1_1("getPlayContext: didn't find an allocated context for hMC=0x%x ",
				  h_media_connection);
	}
     return sysStatus;
}
/******************************************************************************/

/* For now we need to cover for MS that cannot provide stub for the following funcations when SP client define is not defined */
#ifndef HOME_NETWORK_SHARED_PLANNER_CLIENT
MS_EXPORT_STATUS MS_IMPORT_AllocateResources(MS_EXPORT_CONN h_media_connection, MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_AllocateResources");

	XDEBUG_ERR1_0("This function is stubbed and SHOULD NOT BE CALLED");

	return MS_EXPORT_STATUS_ERROR;
}

MS_EXPORT_STATUS MS_IMPORT_DestroyResources(MS_EXPORT_CONN h_media_connection, MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func)
{
	XDEBUG_DEFINE_FUNC_INFO("MS_IMPORT_DestroyResources");

	XDEBUG_ERR1_0("This function is stubbed and SHOULD NOT BE CALLED");

	return MS_EXPORT_STATUS_ERROR;
}

#endif
#endif

