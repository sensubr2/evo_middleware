/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef MSM_DEVICEMAN_INT_H_
#define MSM_DEVICEMAN_INT_H_

#include "mcm_common.h"
#include "mcm_mediaconn.h"
#include "msm_sp.h"
#include "ms_sp.h"
#include "systemobject_eoci.h" /* end of content information */
#include "systemlocator.h"
#include "msm_ipc_int.h"
#include "ms.h"
#include "ms_deviceman.h"
#include "msm_util.h"

/* define the maximum number of play contexts at a time */
#define MSM_DEVICEMAN_MAX_LEGACY_PLAY_CONTEXTS        4

/* define the maximum number of substitution playback type */
#define MSM_DEVICEMAN_MAX_SUBSTITUTION_PLAYBACKS 5

/* define the maximum number of record contexts at a time */
#define MSM_DEVICEMAN_MAX_RECORD_CONTEXTS      6     /* 5 from tuners + 1 PDL */

/* define the maximum number of active connections at the same time: record + play */
#define MSM_DEVICEMAN_MAX_PLAY_CONNECTIONS   (MSM_DEVICEMAN_MAX_LEGACY_PLAY_CONTEXTS  + MSM_DEVICEMAN_MAX_SUBSTITUTION_PLAYBACKS)

/* define the maximum number of active connections at the same time: record + play */
#define MSM_DEVICEMAN_MAX_ACTIVE_CONNECTIONS  (MSM_DEVICEMAN_MAX_PLAY_CONNECTIONS + MSM_DEVICEMAN_MAX_RECORD_CONTEXTS)


#define IS_MDI_INVOLVED_IN_MC(mc)   (( (mc) != (MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE))	&&		\
									 ( (mc) != (MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP))			&&		\
									 ( (mc) != (MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP))			&&		\
									 ( (mc) != (MCM_MEDIACONN_TYPE_OTT_ABR_LIVE))				&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_OTT_ABR_VOD))				&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE))			&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_IPTV_LIVE))					&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD))	&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP))	&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE))	&&      \
									 ( (mc) != (MCM_MEDIACONN_TYPE_IPTV_LIVE_TO_HTTP)))
/**
 * @brief types for deviceman messages
 */
typedef enum _MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN
{
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_INVALID,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_OPEN,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_PREPARE,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_RUN,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_STOP,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_FREE,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_CLOSE,
	E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_MS_CALLBACK,
    E_MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN_LAST
} MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN;


typedef struct _MSM_DEVICEMAN_MSG_LISTENER_DEVICEMAN
{
    MCM_MEDIACONN_HANDLE	h_media_connection;
    MCM_MEDIACONN_ACTIVITY_TYPE	activity_type;
    MSM_DEVICEMAN_Activity	activity;
    MSM_DEVICEMAN_STATUS	status;
} MSM_DEVICEMAN_MSG_LISTENER_DEVICEMAN;

/**
 * @brief structure to hold the needed parameters to ms_deviceman_open
 * to be used when switching to dispatcher context
 */
typedef struct _MSM_DEVICEMAN_MSG_MS_DEVICEMAN_OPEN
{
	MCM_MEDIACONN_HANDLE h_replace_mc;
    MCM_MEDIACONN_TYPE mc_type;
    SYSTEMLOCATOR_Handle source_locator;
    SYSTEMLOCATOR_Handle destination_locator;
    MSM_PARAMS_BAG_CONN_PARAMS_BAG media_connection_pbag ;
} MSM_DEVICEMAN_MSG_MS_DEVICEMAN_OPEN;

/**
 * @brief structure to hold the needed parameters to ms_deviceman_prepare
 * to be used when switching to dispatcher context
 */
typedef struct _MSM_DEVICEMAN_MSG_MS_DEVICEMAN_PREPARE
{
    MSM_DEVICEMAN_Activity activity;
    MSM_PARAMS_BAG_CONN_PARAMS_BAG media_connection_pbag ;
} MSM_DEVICEMAN_MSG_MS_DEVICEMAN_PREPARE;

/**
 * @brief structure to hold the needed parameters to ms_deviceman_run
 * to be used when switching to dispatcher context
 */
typedef struct _MSM_DEVICEMAN_MSG_MS_DEVICEMAN_RUN
{
    MSM_PARAMS_BAG_CONN_PARAMS_BAG media_connection_pbag ;
} MSM_DEVICEMAN_MSG_MS_DEVICEMAN_RUN;


/**
 * @brief structure to hold the needed parameters to ms_deviceman_free
 * to be used when switching to dispatcher context
 */
typedef struct _MSM_DEVICEMAN_MSG_MS_DEVICEMAN_FREE
{
    MSM_DEVICEMAN_Activity activity;
} MSM_DEVICEMAN_MSG_MS_DEVICEMAN_FREE;

/**
 * @brief structure to hold the needed parameters to ms callback
 *  to be used when switching to dispatcher context
 */
typedef struct _MSM_DEVICEMAN_MSG_MS_DEVICEMAN_MS_CALLBACK
{
	MCM_MEDIACONN_HANDLE h_media_connection;
	MCM_MEDIACONN_ACTIVITY_TYPE activity_type;
	MSM_DEVICEMAN_Activity activity;
	MSM_DEVICEMAN_STATUS status;
} MSM_DEVICEMAN_MSG_MS_DEVICEMAN_MS_CALLBACK;

/**
 * @brief a genral struct for dispatcher deviceman message
 * which is used when sending msg in order to switch to dispatcher context
 * for each function of ms_deviceman
 */


typedef struct _MSM_DEVICEMAN_MSG_MS_DEVICEMAN
{
    MSM_DEVICEMAN_MSG_TYPE_MS_DEVICEMAN deviceman_type;
    MCM_MEDIACONN_HANDLE                 h_media_connection;
    union
    {
	MSM_DEVICEMAN_MSG_MS_DEVICEMAN_OPEN	open;
	MSM_DEVICEMAN_MSG_MS_DEVICEMAN_PREPARE	prepare;
	MSM_DEVICEMAN_MSG_MS_DEVICEMAN_RUN     run;
	MSM_DEVICEMAN_MSG_MS_DEVICEMAN_FREE	Free; /* free with lower case is a global variable somewhere in the system */
	MSM_DEVICEMAN_MSG_MS_DEVICEMAN_MS_CALLBACK ms_callback;
    } deviceman_data;
} MSM_DEVICEMAN_MSG_MS_DEVICEMAN;



/**
 * @brief a genral struct for dispatcher message
 * which is used when sending msg in order to switch to dispatcher context
 */



SYSTEM_STATUS MSM_SP_DEVICEMAN_Open(MCM_MEDIACONN_HANDLE h_media_connection,
				 MCM_MEDIACONN_HANDLE h_replace_mc,
				 MCM_MEDIACONN_TYPE mc_type,
				 SYSTEMLOCATOR_Handle source_locator,
				 SYSTEMLOCATOR_Handle destination_locator);
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_DEVICEMAN_Close(MCM_MEDIACONN_HANDLE h_media_connection);


/*===========================================================================*/
/**  @brief Update Vfile locator for a specific mcon
 *
 *  @param[in] h_media_connection The media connection to which this Media
 *             Selection Object relates.
 *  @param[in] vfile_locator The updated vfile locator
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
  *  @retval #MSM_SP_STATUS_ERROR on any error.
   */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_UpdateVfileLocator(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEMLOCATOR_Handle vfile_locator);


/*===========================================================================*/
/**  @brief Update Vfile locator for a specific mcon
 *
 *  @param[in] h_media_connection The media connection to which this Media
 *             Selection Object relates.
 *  @param[in] vfile_locator The updated vfile locator
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
  *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
   */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UpdateVfileLocator(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEMLOCATOR_Handle vfile_locator);

/* msm sp functions */
SYSTEM_STATUS msm_sp_module_init(unsigned long	MSMDispatcherTaskHandle);

#if 0
#define MSM_SEM_DBG

#ifdef MSM_SEM_DBG
#define MsmAcquireDispatcherSem() MsmAcquireDispatcherSem_t(__FILE__, __LINE__)
SYSTEM_STATUS MsmAcquireDispatcherSem_t(char *file, int line);

#define MsmReleaseDispatcherSem() MsmReleaseDispatcherSem_t(__FILE__, __LINE__)
SYSTEM_STATUS MsmReleaseDispatcherSem_t(char *file, int line);
#else
SYSTEM_STATUS MsmAcquireDispatcherSem(void);
SYSTEM_STATUS MsmReleaseDispatcherSem(void);
#endif /* MSM_SEM_DBG */
#endif

void notifyFsmAboutStop(MCM_MEDIACONN_HANDLE	h_media_connection);
void notifyFsmAboutRun(MCM_MEDIACONN_HANDLE	h_media_connection);
void notifyFsmAboutStopCallback(MCM_MEDIACONN_HANDLE	h_media_connection);
void notifyFsmAboutOpen(MCM_MEDIACONN_HANDLE h_media_connection, SYSTEMLOCATOR_Handle source_locator);
void notifyFsmAboutClose(MCM_MEDIACONN_HANDLE h_media_connection);


/* msm_rec_ca_offline */
SYSTEM_STATUS msm_rec_ca_offline_module_init(void);
/* msm_deviceman */
SYSTEM_STATUS msm_deviceman_module_init(unsigned long TaskHandle);
/* msm_services */
SYSTEM_STATUS msm_services_module_init(void);
/* msm_range */
SYSTEM_STATUS msm_range_module_init(void);
SYSTEM_STATUS MsmHandleMsmServicesControlNotify(const  MSM_IPC_MSG	 *pIpcMsg);

SYSTEM_STATUS MsmHandleResumeStreaming(MCM_MEDIACONN_HANDLE mcmHandle);
void handleMSDevicemanMsg ( MSM_DEVICEMAN_MSG_MS_DEVICEMAN *p_message);
/* functions on dispatcher context to check which msg has arrived
   and call the correct handle function*/

SYSTEM_STATUS getVfileLocatorByMCMcon(MCM_MEDIACONN_HANDLE	 h_media_connection,
											 SYSTEMLOCATOR_Handle    *vfile_locator);

/* below functions are generated from MCM , before despatching them to MS , change their
   context to use the MSM Dispatcher context. */
/*
SYSTEM_STATUS sendMSDevicemanOpen(
    MCM_MEDIACONN_HANDLE h_media_connection,
	MCM_MEDIACONN_HANDLE h_replace_mc,
    MCM_MEDIACONN_TYPE mc_type,
    SYSTEMLOCATOR_Handle source_locator,
    SYSTEMLOCATOR_Handle destination_locator,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG const *p_ms_media_connection_pbag);*/
void sendMSDevicemanClose(MCM_MEDIACONN_HANDLE h_media_connection);

SYSTEM_STATUS handleInternalDownloadSegmentSetPosition(MCM_MEDIACONN_HANDLE h_media_connection,
										               MSM_UNITS			units,
										              const MSM_POSITION	*p_position);



#endif


