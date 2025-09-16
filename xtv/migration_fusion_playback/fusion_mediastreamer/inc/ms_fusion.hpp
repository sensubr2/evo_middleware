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

/**
 * @brief Defines function to be used in MediaStreamer only in Fusion
 *
 */

#ifndef MS_FUSION_HPP_
#define MS_FUSION_HPP_
#ifdef __cplusplus
extern "C"
{
#endif
#include "ms.h"
#include "systemlocator.h" /* needed for SYSTEMLOCATOR_Handle */
#include "mcm_mediaconn.h"
#include "msm_common.h"
#include "msm_deviceman.h"
#include "msm_network.h"
#include "msm_params_bag.h"
#ifdef ENABLE_TRANSCODING
#include "msm_transcoding.h"
#endif /*ENABLE_TRANSCODING*/
#include "systemlocator.h"
#include "systemobject.h"
#include "ms_deviceman.h"
#include "ms_sp.h"
#include "frontend_server.h"
#ifndef ENABLE_HTTP_SERVER_SIMULATOR
#include "httpserver_api.h"
#endif /* ENABLE_HTTP_SERVER_SIMULATOR */
#ifdef ENABLE_DYNAMIC
#include "msm_splicer.h"
#endif
#ifdef ENABLE_ABR
#include "systemobject_abri.h"
#endif /* ENABLE_ABR */
#include "fusion_connection_parameters.h"

#if defined(ENABLE_UDP_CLIENT)
/* MS wil use NCM to achieve the local
    interface address for multicat network connections.
    For more info refer to WP1801 */
#include "ncm_types.h"
#endif /* ENABLE_UDP_CLIENT*/

#define MSAD_JSON_LABEL_I_BUFFER_LEVEL_BYTES                    "bufferLevelBytes"
#define MSAD_JSON_LABEL_I_BUFFER_DURATION                       "bufferDuration"
#define MSAD_JSON_LABEL_I_BUFFER_FULLNESS_PERCENTAGE            "bufferFullnessPercentage"
#define MSAD_JSON_LABEL_I_OBSERVED_BITRATE                      "observedBitrate"
#define MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_NO                   "downloadedChunkNo"
#define MSAD_JSON_LABEL_I_DECODER_CHUNK_NO                      "decoderChunkNo"
#define MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_SIZE                 "downloadedChunkSize"
#define MSAD_JSON_LABEL_I_DECODER_CHUNK_SIZE                    "decoderChunkSize"
#define MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_BITRATE              "downloadedChunkBitrate"
#define MSAD_JSON_LABEL_I_DECODER_CHUNK_BITRATE                 "decoderChunkBitrate"
#define MSAD_JSON_LABEL_I_DOWNLOADED_CHUNK_OBSERVED_BITRATE     "downloadedChunkObservedBitrate"
#define MSAD_JSON_LABEL_I_DECODER_CHUNK_OBSERVED_BITRATE        "decoderChunkObservedBitrate"
#define MSAD_JSON_LABEL_I_INITIAL_BUFFERING_AMOUNT_MS           "initialBufferingAmountMs"
#define MSAD_JSON_LABEL_I_ACQUIRED_BYTE_COUNT                   "acquiredByteCount"
#define MSAD_JSON_LABEL_OA_SUBCHANNELS                          "Subchannels"
#define MSAD_JSON_LABEL_I_SUBCHANNEL_MANIFEST_BITRATE           "manifestBitrate"
#define MSAD_JSON_LABEL_S_SUBCHANNEL_MANIFEST_NAME              "manifestName"
#define MSAD_JSON_LABEL_S_SUBCHANNEL_MANIFEST_URI               "manifestURI"


#ifdef __cplusplus
}
#endif

#include "event_mgr.hpp"
#include "net_requests_mgr.hpp"

#ifdef __cplusplus
#ifdef ENABLE_DYNAMIC
#include "splicer.hpp"
#endif
#endif


#ifdef MS_TEST_HOOKS_ENABLED
#define HIJACK_PB_CHAIN

#endif


#ifdef __cplusplus
namespace MSCPP
{
    class MS_FUSION
    {

    public:

/*===========================================================================*/
/**  @brief Inits MediaStreamer's APIs for Fusion
 *
 *  @return MS_STATUS_OK upon successful completion
 *  @return MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
	static MS_STATUS InitInternal(void);

/**
 * @brief Initialization depends on other components.

 * this function will be called in Active level of the STB,
 *  so any PVR related calls should not be called from this function
 *  @return MS_STATUS_OK upon successful completion
 *  @return MS_STATUS_ERROR on any error
 */
	static MS_STATUS InitExternalActiveLevel(void);

/**
 * @brief Initialization depends on other components.
 *  This function will be called in PVR kevel of the STB init,
 *  so PVR related calles should be performed in this function
 *  @return MS_STATUS_OK upon successful completion
 *  @return MS_STATUS_ERROR on any error
 */
	static MS_STATUS InitExternalPVRLevel(void);
	static MS_STATUS InitExternal(void);

	static SYSTEM_STATUS Init(void);
/*===========================================================================*/
/**  @brief Terminate MediaStreamer's APIs for Fusion
 *
 *  @return #MS_STATUS_OK upon successful completion
 *  @return #MS_STATUS_ERROR on any error
 */
/*===========================================================================*/

	static MS_STATUS Term(void);
/*===========================================================================*/
/**  @brief (Utility in Fusion) Parse a file name from a Shrec locator
 *  @param[in] locator - shrec locator from which to get the file name
 *  @param[in] buf_size - max size of accepted file size. If file size is
 *             more than that, it will be truncated. Includes terminator.
 *  @param[out] file_name - file name as extracted from shrec locator
 *
 *  @return #MS_STATUS_OK upon successful completion
 *  @return #MS_STATUS_ERROR on any error
 */
/*===========================================================================*/
	static MS_STATUS ParseFullFileNameFromShrecLocator(
	    _in_ SYSTEMLOCATOR_Handle  locator,
	    _in_ unsigned int          buf_size,
	    _out_ char                 *file_name);


static const char *SkipWhitespace(_in_ const char *string_begin);

static MS_STATUS GetNextVal(_in_  const char 	 *extra_params,
			     _in_  const char 	 *var,
			     _out_ const char 	**p_val,
			     _out_ unsigned int  *p_val_len);

static void ParseParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params);

static void ParseVideoEncoding(
    _in_ const MS_COMPONENT_ENCODING_TYPE enc_type,
    _in_ ITEM_PARAMS *p_item_params);


/*===========================================================================*/
static void SetStreamPlayInfo(
    _in_ MCM_MEDIACONN_HANDLE 	 h_media_connection,
    _in_ XI64                    stream_offset,
    _in_ SYSTEMLOCATOR_Handle    vfile_locator);



/*===========================================================================*/
	static SYSTEM_STATUS Open(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MCM_MEDIACONN_HANDLE h_replace_mc,
	    MCM_MEDIACONN_TYPE mc_type,
	    SYSTEMLOCATOR_Handle source_locator,
	    SYSTEMLOCATOR_Handle destination_locator/*,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);

/*===========================================================================*/
	static SYSTEM_STATUS Prepare(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MSM_DEVICEMAN_Activity activity,
	    const char *item_ext_info/*,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);

/*============================================================================*/
    static SYSTEM_STATUS ItemConfigComponent (
        MCM_MEDIACONN_HANDLE              h_media_connection,
        MS_COMPONENT_CONFIG_OPERATION     operation,
        MS_COMPONENT_TYPE                 component,
        MS_COMPONENT_PARAMS_BAG          *p_component_params_bag);

/*============================================================================*/
    static SYSTEM_STATUS ItemControlComponent (
        MCM_MEDIACONN_HANDLE    h_media_connection,
        XBOOL                   is_enabled,
        MS_COMPONENT_TYPE       component);

/*============================================================================*/
    static void SendNfyConfigComponent(_in_ MCM_MEDIACONN_HANDLE h_media_connection,
                        _in_ MS_COMPONENT_CONFIG_OPERATION operation,
                        _in_ MS_COMPONENT_TYPE             component,
                        _in_ MS_STATUS                     status);

/*============================================================================*/
    static void SendNfyControlComponent(_in_ MCM_MEDIACONN_HANDLE h_media_connection,
                        _in_ XBOOL              is_enabled,
                        _in_ MS_COMPONENT_TYPE  component,
                        _in_ MS_STATUS          status);

/*============================================================================*/
	static SYSTEM_STATUS Run(
	    MCM_MEDIACONN_HANDLE h_media_connection/*,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS Stop(
	    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS Free(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MSM_DEVICEMAN_Activity activity);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS Close(MCM_MEDIACONN_HANDLE h_media_connection);
/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS TruncateSegmentedDownload(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type);
/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS RegisterListenerSegmentedDownloadTruncate(
	    MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER listener);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS UnRegisterListenerSegmentedDownloadTruncate();

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS RegisterActivityResponseListener(
	    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS UnRegisterActivityResponseListener(
	    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS RegisterListenerMso(
	    MS_DEVICEMAN_MSO_LISTENER listener);

/*===========================================================================*/
	static MSM_DEVICEMAN_STATUS UnRegisterListenerMso(
	    MS_DEVICEMAN_MSO_LISTENER listener);

/*===========================================================================*/
	static SYSTEM_STATUS UpdateMediaSelectionObject(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE mso_handle);

/*===========================================================================*/
    static MSM_DEVICEMAN_STATUS RegisterNfyConfigComponent(MSNFY_ConfigComponent func);

/*===========================================================================*/
    static MSM_DEVICEMAN_STATUS RegisterNfyControlComponent(MSNFY_ControlComponent func);

/*===========================================================================*/
	static SYSTEM_STATUS SetSpeed(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    int32_t       speed);

/*===========================================================================*/
	static SYSTEM_STATUS GetSpeed(
	    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
	static SYSTEM_STATUS SetPosition(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MS_SP_REF_POINT     reference_point,
	    xint64_t             offset_in_milli);

/*===========================================================================*/
	static SYSTEM_STATUS GetPosition(
	    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
	static SYSTEM_STATUS GetDuration(
	    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
	static SYSTEM_STATUS AdvaceFrames(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    int32_t              num_frames);

/*===========================================================================*/
	static SYSTEM_STATUS CreateMonitor(
	    MCM_MEDIACONN_HANDLE          h_media_connection,
	    MS_SP_MONITOR_EVENT_LISTENER  callback,
	    MS_SP_MONITOR                *p_monitor,
	    uint32_t                  	  user_data,
	    uint32_t                  	 *p_monitor_id);

/*===========================================================================*/
	static SYSTEM_STATUS StartMonitor(
	    uint32_t             monitor_id);

/*===========================================================================*/
	static SYSTEM_STATUS StopMonitor(
	    uint32_t             monitor_id);

/*===========================================================================*/
	static SYSTEM_STATUS DestroyMonitor(
	    uint32_t             monitor_id);

/*===========================================================================*/
	static SYSTEM_STATUS RegisterSpeedListener(
	    MS_SP_SPEED_LISTENER speed_listener);

/*===========================================================================*/
	static SYSTEM_STATUS UnregisterSpeedListener(
	    MS_SP_SPEED_LISTENER speed_listener);

/*===========================================================================*/
	static SYSTEM_STATUS RegisterPositionListener(
	    MS_SP_POSITION_LISTENER position_listener);

/*===========================================================================*/
	static SYSTEM_STATUS UnregisterPositionListener(
	    MS_SP_POSITION_LISTENER position_listener);
/*===========================================================================*/
	static SYSTEM_STATUS RegisterDurationListener(
	    MS_SP_DURATION_LISTENER duration_listener);
/*===========================================================================*/
	static SYSTEM_STATUS UnregisterDurationListener(
	    MS_SP_DURATION_LISTENER duration_listener);
/*===========================================================================*/
	static SYSTEM_STATUS RegisterFramesAdvancedListener(
	    MS_SP_FRAMES_ADVANCED_LISTENER frames_advanced_listener);

/*===========================================================================*/
	static SYSTEM_STATUS UnregisterFramesAdvancedListener(
	    MS_SP_FRAMES_ADVANCED_LISTENER frames_advanced_listener);

	static void NfyFatalError(_in_ MS_STATUS   status,
				  _in_ const char *explanation);
/*===========================================================================*/
#ifdef ENABLE_STREAM_TO_NETWORK
	static SYSTEM_STATUS MsmNetworkInit(void);

/*===========================================================================*/
	static SYSTEM_STATUS MsmNetworkTerm(void);

/*===========================================================================*/
	static SYSTEM_STATUS NotifyStatus(
	    HTTPSERVER_API_Connection_t conn,
	    void * cookie,
	    SYSTEM_STATUS status);
#ifdef ENABLE_TRANSCODING
static SYSTEM_STATUS RegisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC,
	MSM_TIMING_NOTIFY_FUNC pfn_transcode_timing);
static SYSTEM_STATUS UnregisterTranscodeOutputTimingHandler(
	MCM_MEDIACONN_HANDLE hMC);
static SYSTEM_STATUS GetNextDRMSubLicense(
	MCM_MEDIACONN_HANDLE			h_media_connection,
	MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC  pfn_next_sublicense);
static SYSTEM_STATUS SetTranscoderSourceGrowingStatus(
    MCM_MEDIACONN_HANDLE hMC,
    bool is_growing);
static SYSTEM_STATUS UpdateAppInfo(
	MCM_MEDIACONN_HANDLE hMC,
	MS_APP_INFO* p_AppInfo);
static void NetAppInfoUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void NextDRMSubLicenseUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
#endif /**/

#endif /*ENABLE_STREAM_TO_NETWORK*/
/*===========================================================================*/

#ifdef ENABLE_SMOOTH_STREAMING
static SYSTEM_STATUS UpdateHSSProxyInfo(MS_HSS_PROXY_INFO* p_HSSProxyInfo);
#endif

#ifdef ENABLE_DYNAMIC
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_SwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
						    MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_SubstitutionReset(MCM_MEDIACONN_HANDLE main_asset_mcon);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_Init(void);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_Term(void);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_Halt(MCM_MEDIACONN_HANDLE main_asset_mcon,
					  MSM_SPLICER_HALT_CALLBACK halt_callback,
					  const void *p_private_data);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_Resume(MCM_MEDIACONN_HANDLE main_asset_mcon);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_RegisterEventListener(MSM_SPLICER_EVENT_LISTENER listener);
/*===========================================================================*/
        static SYSTEM_STATUS SPLICER_CancelSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
							  uint32_t             from_playlist_entry_id,
							  uint32_t             to_playlist_entry_id);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_IsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE             main_asset_mcon,
							     uint32_t                         from_playlist_entry_id,
							     uint32_t                         to_playlist_entry_id,
							     MSM_SHREC_POSITION_MSEC          shrec_msec_position,
							     MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number,
							     MSM_SPLICER_IS_TOO_LATE_CALLBACK callback);
/*===========================================================================*/
	static SYSTEM_STATUS SPLICER_SetStartLiveInSubstitionParameters(MCM_MEDIACONN_HANDLE     main_asset_mcon,
									uint32_t                 starting_subst_entry_id,
									XBOOL                    is_start_subst_offset_valid,
									MSM_SHREC_POSITION_MSEC  shrec_msec_position);

#endif
#if defined(ENABLE_UDP_CLIENT)
	static void NCMSessionListener(
	    _in_ NCM_SESSION_Handle_t sHandle,
	    _in_ NCM_SESSION_Event_t *sEvents,
	    _in_ void *sUserContext);

	static MS_STATUS GetUDPMulticastBindAddressFromNCM(
	    _in_ MCM_MEDIACONN_HANDLE h_media_connection,
	    _out_ char *interface_address);
#endif /* ENABLE_UDP_CLIENT*/

        static 	MS_STATUS ParseCMidAndCBIdentifierFromNetworkLocator(
	    SYSTEMLOCATOR_Handle         locator,
	    XULONG                      *p_cm_id,
	    int                         *p_cb_identifier);

	static  MS_STATUS ParseDestUDNFromNetworkLocator(
	    SYSTEMLOCATOR_Handle         locator,
	    char                        *p_dest_UDN);

	static MS_STATUS GetStringFromNetworkLocator(_in_  SYSTEMLOCATOR_Handle locator,
						     _in_  SYSTEMLOCATOR_Propid property_id,
						     _in_  uint32_t max_size,
						     _out_ uint8_t *out_property_value);

	static MS_STATUS GetIntFromNetworkLocator(_in_  SYSTEMLOCATOR_Handle locator,
						  _in_  SYSTEMLOCATOR_Propid property_id,
						  _out_ uint32_t *out_property_value);


/*#############################################################
   PUBLIC notification methods- for the use of the delegated
   functions
 *##############################################################*/

	static void SendActivityResponseNfy(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
	    MSM_DEVICEMAN_Activity activity,
	    MSM_DEVICEMAN_STATUS msm_devman_status);

        static void CreateAndSendMSSIObjectWithGivenParameters(
	    _in_ XCONNECTION           xcon,
	    _in_ SYSTEM_EXCEPTION_Type exception_type,
	    _in_ uint32_t              streaming_status);

/*#############################################################
   PUBLIC conversion methods- for the use of the delegated
   functions
 *##############################################################*/

	static SYSTEM_STATUS         Convert2MSMDevicemanStatus(MS_STATUS ms_stat);
	static SYSTEM_EXCEPTION_Type Convert2SystemException(MS_STATUS ms_stat);


/*#############################################################
   PUBLIC general - for the use of the delegated functions
 *##############################################################*/

	static void ObjectHanldeDone(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

        static void SetItemParamShouldRejectClientRequest(
	    ITEM_PARAMS      *p_params,
	    bool             should_reject);

/*#############################################################
   PUBLIC MSO parsing - for the use of the delegated functions
 *##############################################################*/


	static MS_STATUS ParseDtiObject(_in_ SYSTEMOBJECT_HANDLE  mso_handle,
					_in_ ITEM                *p_item,
					_out_ ITEM_PARAMS 	*p_params);

	static void ParseCASIObject(_in_ SYSTEMOBJECT_HANDLE 	 mso_handle,
				    _out_ bool 			*p_should_not_encrypt,
				    _out_ bool                  *p_drm_error,
				    _out_ ITEM_PARAMS 		*p_params);


/*#############################################################
   PUBLIC CALLBACKS - for the use of the delegated functions
 *##############################################################*/
	static void ConnectionPreparedOpenedChunkInput(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ConnectionPreparedOpenedDRMDevices(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ConnectionPreparedOpenMDI(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ConnectionPreparedOpenedDemuxOutput(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ConnectionStopped(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static void ConnectionFreedClosedDemuxOutput(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static void ConnectionFreedClosedDRMDevices(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static void ConnectionFreedOpenMDI(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

/*#############################################################
   end of PUBLIC CALLBACKS - for the use of the delegated functions
 *##############################################################*/


    private:

#ifdef MS_TEST_HOOKS_ENABLED

	static void HijackConnectionForTestingIfNeeded(MCM_MEDIACONN_TYPE *p_mc_type,
						       SYSTEMLOCATOR_Handle *p_source_locator,
						       SYSTEMLOCATOR_Handle *p_destination_locator);
	static void NotifyMDIandOverrideSCIIfNeeded(ITEM *p_item);
	static void HijackSetSpeedToSendIPTVDSIObject(int speed,MCM_MEDIACONN_HANDLE h_media_connection);
	static void HijackPlaybackIfNeeded(MCM_MEDIACONN_TYPE *p_mc_type,
					   SYSTEMLOCATOR_Handle *p_source_locator,
					   SYSTEMLOCATOR_Handle *p_destination_locator);
#ifdef ENABLE_STREAM_TO_NETWORK
	static void RaiseStreamingResumedMSSIIfNeeded(ITEM *p_item);
#endif  /* ENABLE_STREAM_TO_NETWORK */
#endif /* MS_TEST_HOOKS_ENABLED */
#ifdef HIJACK_PB_CHAIN
	static void raiseSCIObject(    MCM_MEDIACONN_HANDLE h_media_connection);
	static void UpdatePidsInSCI(uint8_t* SCIObj);

#endif /* HIJACK_PB_CHAIN */

#if defined (HIJACK_ABR) || defined (HIJACK_ABR_VOD)
	static MS_STATUS raiseSCIObject_ABR(MCM_MEDIACONN_HANDLE h_media_connection);
#endif

#ifdef HIJACK_PB_CHAIN_TO_STREAM_FROM_NETWORK
	static void raiseSCIObject(    MCM_MEDIACONN_HANDLE h_media_connection);
#endif

	//static MS_CONNECTION_ENCRYPTION_TYPE ParseConnectionEncryptionType(MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag);



	enum MS_REQUEST_TYPE
	{
	    E_MS_REQ_TYPE_INVALID,
	    E_MS_REQ_TYPE_OPEN,
	    E_MS_REQ_TYPE_PREPARE,
	    E_MS_REQ_TYPE_RUN,
	    E_MS_REQ_TYPE_STOP,
	    E_MS_REQ_TYPE_FREE,
	    E_MS_REQ_TYPE_CLOSE,
	    E_MS_REQ_TYPE_UPDATE_MSO,
	    E_MS_REQ_TYPE_SET_SPEED,
	    E_MS_REQ_TYPE_GET_SPEED,
	    E_MS_REQ_TYPE_SET_POSITION,
	    E_MS_REQ_TYPE_GET_POSITION,
	    E_MS_REQ_TYPE_GET_DURATION,
	    E_MS_REQ_TYPE_ADVANCE_FRAMES,
	    E_MS_REQ_TYPE_VERTICAL_HTTP_GET,
	    E_MS_REQ_TYPE_HORIZONTAL_HTTP_GET,
	    E_MS_REQ_TYPE_SWITCH_DEF,
	    E_MS_REQ_TYPE_CANCEL_SWITCH_DEF,
	    E_MS_REQ_TYPE_HALT,
	    E_MS_REQ_TYPE_RESUME,
	    E_MS_REQ_TYPE_SUBSTITUTION_RESET,
	    E_MS_REQ_TYPE_IS_SWITCH_POINT_DEF_TOO_LATE,
	    E_MS_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS,
	    E_MS_REQ_TYPE_SP_PLAY_INFO,
	    E_MS_REQ_TYPE_TRUNCATE_SEGMENTED_DOWNLOAD,
	    E_MS_REQ_TYPE_HTTP_REQ_STATUS,
	    E_MS_REQ_TYPE_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER,
	    E_MS_REQ_TYPE_UNREGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER,
        E_MS_REQ_TYPE_GET_NEXT_DRM_SUBLICENSE,
	    E_MS_REQ_TYPE_UPDATE_APP_INFO,
	    E_MS_REQ_TYPE_UPDATE_HSS_PROXY_INFO,
	    E_MS_REQ_TYPE_SET_TRANSCODER_SOURCE_GROWING_STATUS,
	    E_MS_REQ_ITEM_CONFIG_COMPONENT,
	    E_MS_REQ_ITEM_CONTROL_COMPONENT,
	    E_MS_REQ_TYPE_LAST
	};

	typedef struct _MS_REQUEST_OPEN
	{
	    MCM_MEDIACONN_TYPE                       mc_type;
	    ITEM_PARAMS	                             item_param;
	    NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY  *p_associated_client_request;
	    MS_CONNECTION_ENCRYPTION_TYPE            encryption_type;
	} MS_REQUEST_OPEN;

	typedef struct _MS_REQUEST_PREPARE
	{
	    MSM_DEVICEMAN_Activity activity;
	    ITEM_PARAMS	        item_param;
	} MS_REQUEST_PREPARE;

	typedef struct _MS_REQUEST_FREE
	{
	    MSM_DEVICEMAN_Activity activity;
	} MS_REQUEST_FREE;

	typedef struct _MS_REQUEST_ITEM_CONFIG_COMPONENT
	{
	    MS_COMPONENT_CONFIG_OPERATION     operation;
	    MS_COMPONENT_TYPE                 component;
	    uint32_t                          pid;
	    MS_COMPONENT_ENCODING_TYPE        enc_type;
	} MS_REQUEST_ITEM_CONFIG_COMPONENT;

	typedef struct _MS_REQUEST_ITEM_CONTROL_COMPONENT
	{
	    MS_COMPONENT_TYPE   component;
	    XBOOL               is_enabled;
	} MS_REQUEST_ITEM_CONTROL_COMPONENT;

	typedef struct _MS_REQUEST_UPDATE_MSO
	{
	    SYSTEMOBJECT_HANDLE mso_handle;
	} MS_REQUEST_UPDATE_MSO;

	typedef struct _MS_REQUEST_SET_SPEED
	{
	    uint32_t speed;
	} MS_REQUEST_SET_SPEED;

	typedef struct _MS_REQUEST_SET_POSITION
	{
	    MS_SP_REF_POINT     reference_point;
	    xint64_t             offset_in_milli;
	} MS_REQUEST_SET_POSITION;


	typedef struct _MS_REQUEST_ADVANCE_FRAMES
	{
	    int32_t              num_frames;
	} MS_REQUEST_ADVANCE_FRAMES;

#ifdef ENABLE_STREAM_TO_NETWORK

	typedef struct _MS_REQUEST_HTTP_REQ_INFO
	{
	    int socket_fd;
	    HTTPSERVER_API_Connection_t http_server_conn;
	} MS_REQUEST_HTTP_REQ_INFO;

	struct MS_VERTICAL_HTTP_REQ_INFO
	{
	    int cm_connection_id;
	    int channel_type;
	    NETWORK_PROTOCOL_VERSION protocol_ver;
	    int                        http_callback_identifier;
	};

	typedef struct _MS_REQUEST_HTTP_REQ_STATUS_FROM_LISTENER
	{
	    SYSTEM_STATUS               req_status;
	    HTTPSERVER_API_Connection_t httpserver_handle;
	    void                        *cookie;

	} MS_REQUEST_HTTP_REQ_STATUS_FROM_LISTENER;
#endif
#ifdef ENABLE_TRANSCODING
     	typedef struct _MS_REQUEST_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER
	{
	    void                        *listener_func;
	} MS_REQUEST_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER;

     	typedef struct _MS_REQUEST_GET_NEXT_DRM_SUBLICENSE
	{
	    void                        *listener_func;
	} MS_REQUEST_GET_NEXT_DRM_SUBLICENSE;

     	typedef struct _MS_REQUEST_UPDATE_APP_INFO
	{
	    MS_APP_INFO                 app_info;
	} MS_REQUEST_UPDATE_APP_INFO;

	typedef struct _MS_REQUEST_SET_TRANSCODER_SOURCE_GROWING_STATUS
	{
	    bool                        is_growing;
	} MS_REQUEST_SET_TRANSCODER_SOURCE_GROWING_STATUS;
#endif
#ifdef ENABLE_DYNAMIC
	typedef struct _MS_REQUEST_SWITCH_POINT_DEF
	{
	    MSM_SPLICER_SWITCH_DEFINITION switch_point_def;
	} MS_REQUEST_SWITCH_POINT_DEF;

	typedef struct _MS_REQUEST_CANCEL_SWITCH_POINT_DEF
    {
        uint32_t from_playlist_entry_id ;
        uint32_t to_playlist_entry_id ;
    } MS_REQUEST_CANCEL_SWITCH_POINT_DEF;

    typedef struct _MS_REQUEST_HALT
    {
        MSM_SPLICER_HALT_CALLBACK halt_callback;
        const void                *p_private_data ;
        ITEM_PARAMS	          item_params;
    } MS_REQUEST_HALT;

    typedef struct _MS_REQUEST_RESUME
    {
        ITEM_PARAMS	          item_params;
    } MS_REQUEST_RESUME;

   typedef struct _MS_REQUEST_IS_SWITCH_POINT_DEF_TOO_LATE
   {
       MCM_MEDIACONN_HANDLE             main_asset_mcon;
       uint32_t                         from_playlist_entry_id;
       uint32_t                         to_playlist_entry_id;
       MSM_SHREC_POSITION_MSEC          shrec_msec_position;
       MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number;
       MSM_SPLICER_IS_TOO_LATE_CALLBACK callback;
   } MS_REQUEST_IS_SWITCH_POINT_DEF_TOO_LATE;

   typedef struct _MS_REQUEST_SET_START_LIVE_IN_SUBST_PARAMS
   {
       uint32_t                         starting_subst_entry_id;
       XBOOL                            is_start_subst_offset_valid;
       XI64                             shrec_msec_position;
   }  MS_REQUEST_SET_START_LIVE_IN_SUBST_PARAMS ;

	typedef struct _MS_MSG_NFY_SPLICER_EVENT_NOTIFY
	{
	    MCM_MEDIACONN_HANDLE   main_asset_media_connection;
	    SYSTEM_STATUS          status;
	    int32_t                speed;
	    MSM_SPLICER_EVENT      event_type;
	    SYSTEMTIME_TIMEDATE    systemtime;
	    uint32_t               milliseconds;

	    uint32_t               cur_displayed_playlist_entry_id;
	    MCM_MEDIACONN_HANDLE   cur_media_connection;
	    xint64_t               position_in_cur_entry;

	    uint32_t               previous_displayed_play_list_entry_id;
	    MCM_MEDIACONN_HANDLE   previous_media_connection;
	    xint64_t               position_in_prev_entry;

	uint32_t               from_playlist_entry_id_too_late;
	uint32_t               to_playlist_entry_id_too_late;
	} MS_MSG_NFY_SPLICER_EVENT_NOTIFY;

	typedef struct _MS_MSG_NFY_HALTED
    {
        SYSTEM_STATUS			    status;
        MSM_SPLICER_HALT_CALLBACK		    halt_callback;
        const void                              *p_private_data ;
    } MS_MSG_NFY_HALTED;

    typedef struct _MS_MSG_NFY_IS_SWITCH_DEF_TOO_LATE
    {
	uint32_t                            from_playlist_entry_id_too_late;
	uint32_t                            to_playlist_entry_id_too_late;
	XBOOL                               is_valid;
	int32_t                             speed;
        SYSTEM_STATUS			    status;
	MSM_SPLICER_IS_TOO_LATE_CALLBACK    callback;
    } MS_MSG_NFY_IS_SWITCH_DEF_TOO_LATE;
#endif

#ifdef MS_STREAM_IMPORT_FUSION
typedef struct _MS_REQUEST_SP_PLAY_INFO
{
    XI64                  stream_offset;
    SYSTEMLOCATOR_Handle  vfile_locator;
} MS_REQUEST_SP_PLAY_INFO;
#endif

#ifdef ENABLE_SMOOTH_STREAMING
typedef struct _MS_REQUEST_UPDATE_HSS_PROXY_INFO
{
    MS_HSS_PROXY_INFO hss_proxy_info;
} MS_REQUEST_UPDATE_HSS_PROXY_INFO;
#endif

typedef struct _MS_REQ_TRUNCATE_SEGMENTED_DOWNLOAD
{
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type ;
} MS_REQ_TRUNCATE_SEGMENTED_DOWNLOAD ;

	typedef struct _MS_REQUEST
	{
	    MS_REQUEST_TYPE type;
	    MCM_MEDIACONN_HANDLE h_media_connection;
	    MCM_MEDIACONN_HANDLE h_replace_mcon;
	    //MSM_PARAMS_BAG_CONN_PARAMS_BAG ms_media_connection_pbag;
	    union
	    {
		MS_REQUEST_OPEN        	  open;
		MS_REQUEST_PREPARE     	  prepare;
		MS_REQUEST_FREE        	  free;
		MS_REQUEST_ITEM_CONFIG_COMPONENT  item_config_component;
		MS_REQUEST_ITEM_CONTROL_COMPONENT item_control_component;
		MS_REQUEST_UPDATE_MSO  	  update_mso;
		MS_REQUEST_SET_SPEED   	  set_speed;
		MS_REQUEST_SET_POSITION   set_position;
		MS_REQUEST_ADVANCE_FRAMES advance_frames;
#ifdef ENABLE_STREAM_TO_NETWORK
		MS_REQUEST_HTTP_REQ_INFO  http_get_request;
		MS_REQUEST_HTTP_REQ_STATUS_FROM_LISTENER http_req_status;
#endif
#ifdef MS_STREAM_IMPORT_FUSION
        MS_REQUEST_SP_PLAY_INFO   sp_play_info;
#endif
		MS_REQ_TRUNCATE_SEGMENTED_DOWNLOAD truncate_segmented_download ;
#ifdef ENABLE_DYNAMIC
		MS_REQUEST_SWITCH_POINT_DEF	           switch_point_def;
		MS_REQUEST_CANCEL_SWITCH_POINT_DEF         cancel_switch_point_def;
		MS_REQUEST_HALT                            halt;
		MS_REQUEST_RESUME                          resume;
		MS_REQUEST_IS_SWITCH_POINT_DEF_TOO_LATE	   is_switch_point_def_too_late;
		MS_REQUEST_SET_START_LIVE_IN_SUBST_PARAMS  set_start_live_params ;
#endif
#ifdef ENABLE_TRANSCODING
                        MS_REQUEST_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER register_transcoder_output_timing_handler;
                        MS_REQUEST_UPDATE_APP_INFO                           update_app_info;
                        MS_REQUEST_SET_TRANSCODER_SOURCE_GROWING_STATUS   set_transcoder_source_growing_status;
                MS_REQUEST_GET_NEXT_DRM_SUBLICENSE next_drm_sublicense;
#endif
#ifdef ENABLE_SMOOTH_STREAMING
        MS_REQUEST_UPDATE_HSS_PROXY_INFO update_hss_proxy_info;
#endif
	    } u;
	} MS_REQUEST;

	typedef enum _MS_MSG_TYPE
	{
	    E_MS_MSG_TYPE_INVALID,
	    E_MS_MSG_TYPE_NFY_ACTIVITY_RESPONSE,
	    E_MS_MSG_TYPE_NFY_CONFIG_COMPONENT,
	    E_MS_MSG_TYPE_NFY_CONTROL_COMPONENT,
	    E_MS_MSG_TYPE_NFY_MSO,
	    E_MS_MSG_TYPE_NFY_SPEED,
	    E_MS_MSG_TYPE_NFY_POSITION,
	    E_MS_MSG_TYPE_NFY_DURATION,
	    E_MS_MSG_TYPE_NFY_FRAMES_ADVANCED,
	    E_MS_MSG_TYPE_NFY_SPLICER_EVENT_NOTIFY,
	    E_MS_MSG_TYPE_NFY_HALTED,
	    E_MS_MSG_TYPE_NFY_IS_SWITCH_POINT_DEF_TOO_LATE,
	    E_MS_MSG_TYPE_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE,
	    E_MS_MSG_TYPE_NFY_NEW_CLIENT,
	    E_MS_MSG_TYPE_NFY_TRANSCODED_TIMING,
	    E_MS_MSG_TYPE_NFY_NEXT_SUBLICENSE,
	    E_MS_MSG_TYPE_LAST
	} MS_MSG_TYPE;

	typedef struct _MS_MSG_NFY_ACTIVITY_RESPONSE
	{
	    MCM_MEDIACONN_ACTIVITY_TYPE activity_type;
	    MSM_DEVICEMAN_Activity      activity;
	    MSM_DEVICEMAN_STATUS         msm_devman_status;
	} MS_MSG_NFY_ACTIVITY_RESPONSE;

	typedef struct _MS_MSG_NFY_MSO
	{
	    SYSTEMOBJECT_TYPE mso_type;
	    SYSTEM_STATUS mso_status;
	    SYSTEMOBJECT_HANDLE mso_handle;
	} MS_MSG_NFY_MSO;

	typedef struct _MS_MSG_NFY_SPEED
	{
	    MSM_SP_NFY_REASON      nfy_reason;
	    MSM_SP_STATUS          status;
	    uint32_t               speed;
	} MS_MSG_NFY_SPEED;

	typedef struct _MS_MSG_NFY_CONFIG_COMPONENT
	{
	    MS_COMPONENT_CONFIG_OPERATION operation;
	    MS_COMPONENT_TYPE             component;
	    MS_STATUS                     ms_status;
	} MS_MSG_NFY_CONFIG_COMPONENT;

	typedef struct _MS_MSG_NFY_CONTROL_COMPONENT
	{
	    XBOOL                  is_enabled;
	    MS_COMPONENT_TYPE      component;
	    MS_STATUS              ms_status;
	} MS_MSG_NFY_CONTROL_COMPONENT;

	typedef struct _MS_MSG_NFY_POSITION
	{
	    MSM_SP_NFY_REASON      nfy_reason;
	    MSM_SP_STATUS          status;
	    xint64_t               position_in_milli;
	} MS_MSG_NFY_POSITION;

	typedef struct _MS_MSG_NFY_DURATION
	{
	    MSM_SP_NFY_REASON      nfy_reason;
	    MSM_SP_STATUS          status;
	    uint32_t               duration;
	} MS_MSG_NFY_DURATION;

	typedef struct _MS_MSG_NFY_FRAMES_ADVANCED
	{
	    MSM_SP_STATUS          status;
	} MS_MSG_NFY_FRAMES_ADVANCED;

	typedef struct _MS_MSG_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE
	{
	    MSM_DEVICEMAN_STATUS          status;
	} MS_MSG_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE;

	typedef struct _MS_MSG_NFY_NEW_CLIENT
	{
	    HTTPSERVER_API_Connection_t httpserver_handle;
	    void*                       cookie;
        XBOOL                       is_sideloading;
	} MS_MSG_NFY_NEW_CLIENT;
#ifdef ENABLE_TRANSCODING
        typedef struct _MS_MSG_NFY_TRANSCODED_TIMING
        {
            MSM_DEVICEMAN_STATUS status;
            XI64 rx_PTS;
            XI64 tx_PTS;
            XI64 tx_offset;
            MSM_TIMING_NOTIFY_FUNC callback;
        }MS_MSG_NFY_TRANSCODED_TIMING;

	typedef struct _MS_MSG_NFY_NEXT_SUBLICENSE
	{
            MSM_TRANSCODING_STATUS msm_status;
            XI64        next_sublicense_position;
            uint32_t    sublicense_len;
            uint8_t     sublicense_buffer[DRM_CLIENT_SUBLICENSE_INDEX_LEN];
            MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC callback;
	} MS_MSG_NFY_NEXT_SUBLICENSE;

#endif /*ENABLE_TRANSCODING*/
	typedef struct _MS_MSG
	{
	    MS_MSG_TYPE             type;
	    MCM_MEDIACONN_HANDLE    h_media_connection;
	    union
	    {
		MS_MSG_NFY_ACTIVITY_RESPONSE      nfy_activity_response;
		MS_MSG_NFY_MSO                    nfy_mso;
		MS_MSG_NFY_SPEED                  nfy_speed;
		MS_MSG_NFY_POSITION               nfy_position;
		MS_MSG_NFY_FRAMES_ADVANCED        nfy_frames_advanced;
		MS_MSG_NFY_DURATION               nfy_duration;
#ifdef ENABLE_DYNAMIC
		MS_MSG_NFY_SPLICER_EVENT_NOTIFY   nfy_splicer_event;
		MS_MSG_NFY_HALTED                 nfy_halted;
		MS_MSG_NFY_IS_SWITCH_DEF_TOO_LATE nfy_is_switch_point_def_too_late;
#endif
		MS_MSG_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE nfy_segmeted_download_truncate_done ;
#ifdef ENABLE_TRANSCODING
		MS_MSG_NFY_TRANSCODED_TIMING      nfy_transcoded_timing;
                MS_MSG_NFY_NEXT_SUBLICENSE        nfy_next_sublicense;
#endif
		MS_MSG_NFY_NEW_CLIENT             nfy_new_client;
		MS_MSG_NFY_CONFIG_COMPONENT       nfy_config_component;
		MS_MSG_NFY_CONTROL_COMPONENT      nfy_control_component;
	    } u;
	} MS_MSG;


/* MS DEVICEMAN client callback functions - initialized to null */
	static MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER ActivityResponseListener;
	static MSNFY_ConfigComponent NfyConfigComponent;
	static MSNFY_ControlComponent NfyControlComponent;
	static MS_DEVICEMAN_MSO_LISTENER               MsoListener;

/* MSM SP client callback functions - initialized to null */
	static MS_SP_SPEED_LISTENER       	   SpeedListener;
	static MS_SP_POSITION_LISTENER    	   PositionListener;
	static MS_SP_DURATION_LISTENER             DurationListener;
	static MS_SP_FRAMES_ADVANCED_LISTENER  FramesAdvancedListener;
#ifdef ENABLE_DYNAMIC
	static MSM_SPLICER_EVENT_LISTENER    SplicerEventsListener ;
#endif
#ifdef ENABLE_TRANSCODING
#define MAX_TRANSCODING_JOBS (2)
typedef struct _TIMING_LISTENER{
	uint32_t hMC;
	MSM_TIMING_NOTIFY_FUNC TranscodeTimingListener;
}TIMING_LISTENER;
static MSM_TIMING_NOTIFY_FUNC TranscodeTimingListener;
#endif /*ENABLE_TRANSCODING*/
	static MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER  SegmentedDownloadTruncateListener;
/* other globals */

	static int WasInitialized;
	static int WereExternalPVRInitialized;
	static int WereExternalActiveInitialized;

#ifdef ENABLE_SMOOTH_STREAMING
	static MS_HSS_PROXY_INFO                       HSSProxyInfo;
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*
  Variable from MS.CFG that defines the skip done in reinjection for
  audio pid change. The skip should be forward so that the suer won't
  see picture which were already displayed. Once PlayFromPTS is available,
  the skip should be backwards to ensure we start from the I-frame of the
  GOP which is currently displayed
*/
	static XLONG AudioChangeReinjectionSkip;




/*
  @hack CQ416431 XI64 to store the current position before stopping playback.
  This is required since set position from current after stop does
  not work due to a driver issue.

  Otherwise, at run item, we could get the position, and set it immediatelly.
*/
	static XBOOL 	IsInAudioPIDChange;
	static XBOOL 	IsInVideoPIDChange;

	static XBOOL    PlayIsStoppedAndPositionSaved;

	static XBOOL        IsPlaybackRunning;
	static XBOOL 	WasDisplayPositionSaved;
	static XI64 	CurrentDisplayPosition64;

#ifdef HIJACK_PB_CHAIN
	static int          ms_test_should_hijack_playback;
	static int          ms_test_enable_av;
	static int          ms_test_con_type_to_hijack;

	static XLONG        VideoPidForTestApp;
	static XLONG        AudioPidForTestApp;
	static int          ms_test_should_hijack_recording;
	static int          ms_test_should_override_pids;
	static int          ms_test_video_pid_override;
	static int          ms_test_audio_pid_override;
	static int          ms_test_video_encoding_override;
	static int          ms_test_audio_encoding_override;
	static int          ms_test_is_abr_vod;

#endif

#ifdef ENABLE_STREAM_TO_NETWORK
#define MAX_HTTP_PATH_PREFIX  100

	static char transcoding_uri_str[MAX_HTTP_PATH_PREFIX];
	static uint16_t  transcoding_port_number;
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
	static MSM_DEVICEMAN_STATUS UpdateItemFromSCIObject(
	    _in_ MCM_MEDIACONN_HANDLE h_media_connection,
	    _in_ SYSTEMOBJECT_HANDLE  mso_handle,
	    _in_ uint32_t *p_esi_ids_array,
	    _in_ int esi_ids_array_length);

	static void FusionAPIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);
	static void FusionAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data);
	static void FinalizeInit(void);

/* handle CONN PBAG functions */
	/*static void CheckCloneConnParamsBag(
	    const MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_clone_bag);
	static void HandleParseConnParamsBagToItem(
	    ITEM *p_item,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag);
	static void ParseRecordConnParamsBag(
	    ITEM_PARAMS *p_item_params,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag);*/

/* handling api calls on the reactor thread */
	static void HandleOpen(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MCM_MEDIACONN_HANDLE h_replace_mcon,
	    MCM_MEDIACONN_TYPE mc_type,
	    NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY *p_associated_client_request,
	    MS_CONNECTION_ENCRYPTION_TYPE           encryption_type,
	    ITEM_PARAMS *p_params/*,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);
	static void HandlePrepare(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MSM_DEVICEMAN_Activity activity,
	    ITEM_PARAMS	        item_param/*,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);
	static void HandleItemConfigComponent (
	    MCM_MEDIACONN_HANDLE              h_media_connection,
	    MS_COMPONENT_CONFIG_OPERATION     operation,
	    MS_COMPONENT_TYPE                 component,
	    uint32_t                          pid,
	    MS_COMPONENT_ENCODING_TYPE        enc_type);
	static void HandleItemControlComponent (
	    MCM_MEDIACONN_HANDLE    h_media_connection,
	    XBOOL                   is_enabled,
	    MS_COMPONENT_TYPE       component);
	static MS_STATUS HandlePreparePlayback(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MSM_DEVICEMAN_Activity  activity,
	    ITEM_PARAMS	        item_param);
	static MS_STATUS HandlePrepareRecord(
	    XCONNECTION             xcon,
	    MSM_DEVICEMAN_Activity  activity);
#ifdef ENABLE_BDL
	static MS_STATUS HandlePrepareBDLRecord(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#endif /* ENABLE_BDL */
	static MS_STATUS HandlePrepareServerExport(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareLiveToNet(
	    XCONNECTION             xcon,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePreparePlaybackToNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
	static MS_STATUS HandlePreparePlaybackCAToNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#endif /* (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED)) */

	static MS_STATUS HandlePrepareTranscodePlayToNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareVOD(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareStreamFromNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareUDPClient(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareIPTVLive(
            ITEM                   *p_item,
            MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareIPTVRecord(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandlePrepareClientImport(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#ifdef ENABLE_ABR
	static MS_STATUS HandlePrepareAdaptiveBitrateStreaming(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static void HandlePrepareBufferStream_Abr(
	    _in_ ITEM   *p_item);
	static void HandlePrepareDRM_Abr(
	    _in_ ITEM *p_item);
	static void ConfigVgcAbrVodSession(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void MsVgcActionDoneCallback(
	    ITEM                   *p_item,
	    int                     action_type);
#endif /*#ifdef ENABLE_ABR*/

	static void HandleRun(
	    MCM_MEDIACONN_HANDLE h_media_connection/*,
	    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);
	static void HandleStop(
	    MCM_MEDIACONN_HANDLE h_media_connection);
	static void HandleFree(
	    MCM_MEDIACONN_HANDLE   h_media_connection,
	    MSM_DEVICEMAN_Activity activity);
	static MS_STATUS HandleFreePlayback(
	    MCM_MEDIACONN_HANDLE   h_media_connection,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeRecord(
	    XCONNECTION             xcon,
	    MSM_DEVICEMAN_Activity  activity);
#ifdef ENABLE_BDL
	static MS_STATUS HandleFreeBDLRecord(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#endif /* ENABLE_BDL */
	static MS_STATUS HandleFreeServerExport(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeLiveToNet(
	    XCONNECTION             xcon,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreePlaybackToNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
	static MS_STATUS HandleFreePlaybackCAToNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
#endif /* (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED)) */
	static MS_STATUS HandleFreeTranscodePlayToNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeVOD(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeStreamFromNet(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeClientImport(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeUDPClient(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeIPTVLive(
            ITEM                   *p_item,
            MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeIPTVRecord(
            ITEM                   *p_item,
            MSM_DEVICEMAN_Activity  activity);

#ifdef ENABLE_ABR
	static void SmoothStreamingGetPositionBeforeStopCallback(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static MS_STATUS HandleFreeAbrLive(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);
	static MS_STATUS HandleFreeSmoothStreaming(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);

	static void CreateAndSendABRIObject(
		ITEM *p_item,
		ITEM_EVENT_ABR_ABRI *p_event);

	static MS_STATUS createABRIassetType(
		_in_ ABR_ASSET_TYPE asset_type,
		uint32_t *sys_object_asset_type);

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
	static MS_STATUS  ParseAssetIdFromDsiAndRaisEaAbrMSO(ITEM    *p_item,
							     XBOOL  should_parse_asset_id_from_dsi,
							     SYSTEMOBJECT_HANDLE  mso_handle,
							     ITEM_PARAMS    *p_item_params);
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/

#endif /*ENABLE_ABR*/

	static void HandleClose(
	    MCM_MEDIACONN_HANDLE h_media_connection);
        static void HandleTruncateSegmentedDownload(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type);
	static void HandleUpdateMSO(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE mso_handle);
	static MSM_DEVICEMAN_STATUS HandleSCIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle,
	    XBOOL *should_delete_object);
	static MSM_DEVICEMAN_STATUS HandleDSIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle);
	static MSM_DEVICEMAN_STATUS HandleSCSIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle,
	    XBOOL * p_should_delete_object);
	static MSM_DEVICEMAN_STATUS HandleScsiForNonTs(
	    ITEM              		*p_item,
	    SYSTEMOBJECT_HANDLE  	 scsi_handle);
	    static MSM_DEVICEMAN_STATUS HandleCASIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle);
	static MSM_DEVICEMAN_STATUS HandleDTIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle);

	static MSM_DEVICEMAN_STATUS HandleRTIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle);
	static MSM_DEVICEMAN_STATUS GetRecordTargetInfoAndUpdateItemParams(
	    SYSTEMOBJECT_HANDLE  mso_handle,
	    ITEM * p_item);

	static MSM_DEVICEMAN_STATUS HandlePSIUpdateRequest(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    SYSTEMOBJECT_HANDLE  mso_handle,
	    XBOOL * should_delete_object);
	static void SetPatPmtObjParam(
	    SYSTEMOBJECT_HANDLE  mso_handle,
	    ITEM_PARAMS * p_params);
	/* callback function. see ITEM_GET_OBJ_DATA_CB prototype  */
	static MS_STATUS ExtractPatPmtFromHandleCallback(
	    _in_ int                    handle,
	    _out_ char			*pat_data,
	    _in_out_ XULONG		*pat_section_size,
	    _out_ char			*pmt_data,
	    _in_out_ XULONG		*pmt_section_size);
	/* callback function. see ITEM_DELEET_OBJ_HANDLE_CB prototype  */
	static void DeleteObjHandleCallback(
	    _in_ int            handle);

    static MSM_DEVICEMAN_STATUS HandleCONTIUpdateRequest(
            MCM_MEDIACONN_HANDLE h_media_connection,
            SYSTEMOBJECT_HANDLE  mso_handle,
            XBOOL               *should_delete_object);

#if  defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (ENABLE_ABR)
    static MSM_DEVICEMAN_STATUS HandleCAPIUpdateRequest(
            MCM_MEDIACONN_HANDLE h_media_connection,
            SYSTEMOBJECT_HANDLE  mso_handle);
#endif

    /* callback function. see ITEM_GET_OBJ_DATA_CB prototype  */
    static MS_STATUS ExtractContentInfoFromHandleCallback(
            _in_     int            handle,
            _out_    char           *content_format_data,
            _in_out_ XULONG         *content_format_size,
            _out_    char           *content_feature_data,
            _in_out_ XULONG         *content_feature_size);

    static MS_STATUS GetStringFromSystemObject(
            _in_ int                    handle,
            _in_ SYSTEMOBJECT_PROPID    property_id,
            _out_ char                  *p_buff,
            _in_out_ XULONG             *length /* In - buff Length, Out - actual Length */);

#ifdef ENABLE_STREAM_TO_NETWORK
	static void UndoStreamToNet(ITEM *p_item);
#endif
	static void HandleSetSpeed(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    int32_t       speed);
	static void HandleGetSpeed(
	    MCM_MEDIACONN_HANDLE h_media_connection);
	static void HandleSetPosition(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    MS_SP_REF_POINT     reference_point,
	    xint64_t             offset_in_milli);
	static void HandleGetPosition(
	    MCM_MEDIACONN_HANDLE h_media_connection);
	static void HandleGetDuration(
	    MCM_MEDIACONN_HANDLE h_media_connection);
	static void HandleAdvanceFrames(
	    MCM_MEDIACONN_HANDLE h_media_connection,
	    int32_t              num_frames);

#ifdef MS_STREAM_IMPORT_FUSION
    static void HandleUpdateSpPlayInfo(
        MCM_MEDIACONN_HANDLE h_media_connection,
        const XI64*          stream_offset,
        SYSTEMLOCATOR_Handle vfile_locator);
#endif /* MS_STREAM_IMPORT_FUSION */

#if defined (MS_STREAM_EXPORT_FUSION) || defined (ENABLE_STREAM_TO_NETWORK)
    static MS_STATUS ParseDestIpAndUriFromSystemLocator(
        SYSTEMLOCATOR_Handle   locator,
        char *uri,
        char *ip);
#endif /* MS_STREAM_EXPORT_FUSION */

/* callbacks */
	static void ConnectionPreparedOpenedTranscodeOutputBuffer(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void HandlePrepareBufferStreamWithItemParams(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
		static void HandlePrepareBufferStreamWithItemParams_Transcoding(
			_in_ ITEM             *p_item,
			_in_ ITEM_PARAMS      *p_params,
			_in_ MS_STATUS         result);

	static void HandlePrepareBufferStreamWithItemParams_StreamFromNet(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void HandlePrepareBufferStreamWithItemParams_ClientImport(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);

        static void PrepareRunPlaybackActionListByItemParams(ITEM_ACTION_LIST *action_list,
                                                             ITEM_PARAMS  *p_params);
	static void HandleRunWithItemParams(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void HandleRunWithItemParams_ClientImport(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void HandleRunWithItemParams_StreamFromNet(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void HandlePrepareOpenChunkInputResolvedDevice_StreamFromNet(
	    _in_ void                  *p_user_data,
	    _in_ XCONNECTION            xconn,
	    _in_ RESOLVE_DEVICE_RESULT *p_results,
	    _in_ int                    num_results);

#if (defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))
        static void HandlePrepareOpenChunkInputResolvedDevice_PlaybackCAToNet(
            _in_ void                  *p_user_data,
            _in_ XCONNECTION            xconn,
            _in_ RESOLVE_DEVICE_RESULT *p_results,
            _in_ int                    num_results);

        static void HandlePrepareDemuxOutputResolvedDevice_PlaybackCAToNet(
            _in_ void                  *p_user_data,
            _in_ XCONNECTION            xconn,
            _in_ RESOLVE_DEVICE_RESULT *p_results,
            _in_ int                    num_results);
#endif /*(defined(ENABLE_STREAM_TO_NETWORK) && defined(FUSION_LEGACY_SUPPORTED))*/

	static void HandlePrepareOpenChunkInputResolvedDevice_IPTV(
            _in_ void                  *p_user_data,
            _in_ XCONNECTION            xconn,
            _in_ RESOLVE_DEVICE_RESULT *p_results,
            _in_ int                    num_results);
	static void HandleRunWithItemParams_Abr(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);

	static void HandleRunWithSetPosition_SmoothStreaming(ITEM *p_item);

	static void HandleRunWithItemParams_SmoothStreaming(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void SmoothStreamingPositionSetBeforeRunningConnection(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void SmoothStreamingHandleStop(
            _in_ ITEM             *p_item,
            _in_ ITEM_PARAMS      *p_params,
            _in_ MS_STATUS         result);

	static void HandleUpdateHSSProxyInfo(
	    _in_ void *a_pHSSProxyInfo);

#ifdef ENABLE_TRANSCODING
	static void NetTranscodeGrowingStatusUpdated(
        _in_ ITEM             *p_item,
        _in_ ITEM_ACTION_LIST *p_action_list,
        _in_ ITEM_PARAMS      *p_out_params,
        _in_ MS_STATUS         result);
#endif

	static void ConnectionPreparedBufferStream(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ComponentConfigured(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ComponentUnconfigured(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static void ComponentEnabled(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void ComponentDisabled(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static void ConnectionPreparedBufferStreamIPTV(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

#ifdef MS_STREAM_EXPORT_FUSION
	static void ConnectionPreparedExportToNetwork(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
#endif /*MS_STREAM_EXPORT_FUSION*/
	static void ConnectionPreparedStartedSIStreaming(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

#ifdef MS_ENABLE_PLAY_FROM_NON_TS

	static void HandleRunWithItemParams_UserContent(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);

	static void UserContentHandleRunWithSetPosition(ITEM *p_item);

	static void HandlePrepareBufferStreamWithItemParams_UserContent(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);

	static void ConnectionFreedUserContentOpenContext(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static MS_STATUS HandlePreparePlayUserContent(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);

	static MS_STATUS HandleFreePlayUserContent(
	    ITEM                   *p_item,
	    MSM_DEVICEMAN_Activity  activity);

	static void ConnectionPreparedUserContentContextOpen(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void UserContentGetPositionBeforeStopCallback(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);

	static void UserContentPositionSetBeforeRunningConnection(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

	static int MsEncodingToStreamType(MS_COMPONENT_ENCODING_TYPE  ms_enc_type);

	static ITEM_VIDEO_ENCODING_TYPE MsEncodingTypeToItemEncodingType(MS_COMPONENT_ENCODING_TYPE ms_comp_enc_type);

	static int SampleRateToSystemObjectDefine(uint32_t sample_rate);

	static int SampleSizeToSystemObjectDefine(uint32_t sample_size);

	static void HandleRunWithSetPosition(MCM_MEDIACONN_HANDLE h_media_connection);

	static MS_USER_CONTENT_COMPONENT_DESCRIPTION* GetMsNonTsComponentFromStreamId(ITEM *p_item,
										      int stream_id);

	static void PositionSetBeforeRunningConnection(
	    _in_ ITEM	          *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS	  *p_out_params,
	    _in_ MS_STATUS	   result);
	static void ClientImpPositionSetBeforeRunningConnection(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void ClearPositionFlags(void);
	static void ClientImportHandleRunWithSetPosition(ITEM *p_item);
	static void ConnectionRunning(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void RunStreamToNetCallback(_in_ ITEM             *p_item,
					   _in_ ITEM_ACTION_LIST *p_action_list,
					   _in_ ITEM_PARAMS      *p_out_params,
					   _in_ MS_STATUS         result);
	static void GetPositionDoneB4StoppingPlayback(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void GetPositionDoneB4StoppingClientImport(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void ConnectionStoppedInternally(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void ConnectionFreedBufferStream(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void ConnectionFreedClosedTranscodeOutputBuffer(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void ConnectionFreedClosedChunkInput(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);


#ifdef MS_STREAM_EXPORT_FUSION
	static void ConnectionFreedExportToNetwork(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
#endif /*MS_STREAM_EXPORT_FUSION*/
	static void ConnectionFreedStoppedSIStreaming(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SpeedSet(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void SpeedRetrieved(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void PositionSet(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void PositionRetrieved(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void DurationRetrieved(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void FramesAdvanced(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void CwReadyIndicationDone(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
	static void ItemEventCallback(
	    _in_ ITEM            *p_item,
	    _in_ ITEM_EVENT      *p_event);

	static void UpdateSelectionDone(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);


	static void CreateAndSendNSIObject(
	    _in_ ITEM                      *p_item,
	    _in_ const ITEM_EVENT_NET_SRC_EVENT  *p_net_src_event);


	static void CreateAndSendMSSIObject(
	    _in_ ITEM                   *p_item,
	    _in_ SYSTEM_EXCEPTION_Type  exception_type);

	static void CreateAndSendEOCIObject(
	    _in_ ITEM    *p_item,
	    _in_ XBOOL   is_end_of_file);

#if defined(ENABLE_ABR) || defined(ENABLE_IPTV_LIVE)
	static void CreateAndSendPSIObject(
	    _in_ ITEM    *p_item,
	    _in_ ITEM_EVENT_PMT   pmt_event);

	static void RaiseEcmBlob(
	    _in_ ITEM    	*p_item,
	    _in_ ITEM_EVENT_ECM *p_ecm_event);
#endif

	static void CreateAndSendMSCIObject(_in_ ITEM    			    *p_item,
					    _in_ MS_USER_CONTENT_COMPONENTS         *p_components,
					    _in_ const MS_NON_TS_RESOLUTION_BITRATE       *p_bit_res,
					    _in_ uint32_t                     stream_tm_caps,
					    _in_ bool should_raise_stream_tm_caps);
#ifdef ENABLE_ABR
	static void CreateAndSendMSRIObject(_in_ ITEM *p_item,
	                                    _in_ ITEM_EVENT_ABR_DIAGNOSTIC *p_event);

	static SYSTEM_STATUS PopulateMSADObject(_in_ SYSTEMOBJECT_HANDLE msad_handle,
	                                                   _in_ ITEM_EVENT_ABR_DIAGNOSTIC *p_event);
#endif

	static void RaiseItemError(
	    _in_ ITEM            *p_item,
	    _in_ MS_STATUS        ms_error_status);

/* send notifications back to client */
	static void SendMSONfy(
	    _in_ MCM_MEDIACONN_HANDLE h_media_connection,
	    _in_ SYSTEMOBJECT_TYPE    mso_type,
	    _in_ SYSTEM_STATUS        mso_status,
	    _in_ SYSTEMOBJECT_HANDLE  mso_handle);

    static void SendNewClientNfy(
	    _in_ HTTPSERVER_API_Connection_t h_httpserver,
	    _in_ void*                cookie,
	    _in_ XBOOL                is_sideloading);


/* conversion functions */
	static SYSTEM_STATUS         Convert2MSMSpStatus(MS_STATUS ms_stat);

/* parsing functions */
	static MS_STATUS ParseFullFileNameFromVFileLocator(
	    SYSTEMLOCATOR_Handle  locator,
	    char                 *file_name,
	    unsigned int          buf_size);

#if defined ENABLE_STREAM_FROM_NETWORK ||	\
    defined ENABLE_UDP_CLIENT ||		\
    defined MS_STREAM_IMPORT_FUSION
	static MS_STATUS ParseURLFromNetworkLocator(
	    SYSTEMLOCATOR_Handle  locator,
	    char                 *url_path,
	    unsigned int          buf_size);
#endif

#ifdef ENABLE_ABR
	static MS_STATUS ParseABRURLFromNetworkLocator(
	    SYSTEMLOCATOR_Handle  	 locator,
	    char                 	*url_path,
	    unsigned int          	 buf_size,
	    ITEM_PARAMS  		*p_item_params,
	    MCM_MEDIACONN_TYPE 		 mc_type);

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
    static void ParseDrmParamsFromAbrURL(char *p_url, ITEM_PARAMS  *p_item_params, MCM_MEDIACONN_TYPE mc_type);
#endif /*MS_ENABLE_DRM_WITH_CRYPTO_DMA*/

#endif /*ENABLE_ABR*/

	/**
	 * @brief params in URL are being concatenated to the URL and separated eacj from other by "?"
	          this function get name of variable to param to search in the url and returns a pointer and length to its value in the URL
	 * @pre
	 *
	 * @param p_url in param - the given URL to seartch the params in
	 * @param var in param - the name of the param to search in the given URL
	 * @param p_val out param - a pointer to the param value
	 * @param p_val_len out param - a length of the param value
	 *
	 * @temporal synchronous/asynchronous, immediate/long
	 * @sa
	 */
	static MS_STATUS GetNextUrlParam(char 	      *p_url,
					 const char   *var,
					 const char   **p_val,
					 unsigned int *p_val_len);

	static void HandlePrepareOpenChunkInputResolvedDevice_Playback(
	    _in_ void                  *p_user_data,
	    _in_ XCONNECTION            xconn,
	    _in_ RESOLVE_DEVICE_RESULT *p_results,
	    _in_ int                    num_results);
#ifdef ENABLE_DYNAMIC
	static void SetMSMSpliceEventMessage(MSM_SPLICER_EVENT_MESSAGE *p_splice_event_message, MCM_MEDIACONN_HANDLE h_media_connection, const MS_MSG_NFY_SPLICER_EVENT_NOTIFY *p_nfy_splicer_event);
	static void HandleSpliceEventNotificationCallback(SPLICER_EVENT_NOTIFICATION_PARAMETERS * p_notification_params) ;
	static void HandleCloseDynamic(MCM_MEDIACONN_HANDLE h_media_connection);
	static void HandleOpenDynamic(
	    MCM_MEDIACONN_HANDLE           h_media_connection,
	    MCM_MEDIACONN_HANDLE           h_replace_mcon,
	    MCM_MEDIACONN_TYPE             mc_type,
	    MS_CONNECTION_ENCRYPTION_TYPE  encryption_type,
	    ITEM_PARAMS                   *p_params);
	static MSM_SPLICER_EVENT Convert2MSMSplicerEventType(MS_SPLICER_EVENT splicer_event);
	static SYSTEM_STATUS Convert2MSMSplicerStatus(MS_STATUS ms_stat);
	static XBOOL IsSubstitutionMCon(_in_ MCM_MEDIACONN_HANDLE h_media_connection);
/* callbacks */
	static void SplicerConnectionStopped(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SplicerConnectionResumed(
        _in_ SPLICER			*p_this,
        _in_ XCONNECTION        xcon,
        _in_ ITEM_ACTION_LIST	*p_action_list,
        _in_ ITEM_PARAMS		*p_out_params,
        _in_ MS_STATUS			result);
    static void SplicerConnectionHalted(
	    _in_ SPLICER		  *p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SplicerPositionSetBeforeRunningConnection(
	    _in_ SPLICER*p_splicer,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST*  p_action_list,
	    _in_ ITEM_PARAMS*       p_out_params,
	    _in_ MS_STATUS          result);
        static  void SplicerHandleResumeWithItemParams(
            _in_ SPLICER      *p_splicer,
            _in_ XCONNECTION   xcon,
            _in_ ITEM_PARAMS  *p_params,
            _in_ MS_STATUS     result);
	static void SplicerHandleRunWithItemParams(
	    _in_ SPLICER* p_splicer,
	    _in_ XCONNECTION   xcon,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void SplicerGetPositionDoneB4StoppingPlayback(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerHandlePrepareBufferStreamWithItemParams(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void SplicerConnectionPreparedOpenMDI(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerConnectionPreparedOpenedDRMDevices(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerConnectionPreparedOpenedChunkInput(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerConnectionPreparedBufferStream(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_params,
	    _in_ MS_STATUS         result);
	static void SplicerConnectionRunning(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerConnectionFreedBufferStream(
	    _in_ SPLICER		  *p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SplicerConnectionFreedClosedChunkInput(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SplicerConnectionFreedOpenMDI(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SplicerConnectionFreedClosedDRMDevices(
	    _in_ SPLICER			*p_splicer,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void SplicerSpeedSet(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerSpeedRetrieved(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerPositionSet(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerPositionRetrieved(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void SplicerEventCallback(
	    _in_ SPLICER *p_this,
	    _in_ ITEM *p_item,
	    _in_ XCONNECTION xcon,
	    _in_ ITEM_EVENT *p_event);
	static void SplicerLiveEventCallback(
	    _in_ SPLICER *p_this,
	    _in_ ITEM *p_item,
	    _in_ XCONNECTION xcon,
	    _in_ ITEM_EVENT *p_event);
	static void StartRunLiveCallback(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION        xcon,
	    _in_ ITEM_ACTION_LIST	*p_action_list,
	    _in_ ITEM_PARAMS		*p_out_params,
	    _in_ MS_STATUS			result);
	static void StopRunLiveCallback(
	    _in_ SPLICER			*p_this,
	    _in_ XCONNECTION	   xcon,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);
	static void HandleSubstitutionReset(MCM_MEDIACONN_HANDLE main_asset_mcon);
	static void HandleIsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE             main_asset_mcon,
						  uint32_t                         from_playlist_entry_id,
						  uint32_t                         to_playlist_entry_id,
						  MSM_SHREC_POSITION_MSEC          shrec_msec_position,
						  MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number,
						  MSM_SPLICER_IS_TOO_LATE_CALLBACK callback);
	static void HandleSwitchPointDef(_in_ MCM_MEDIACONN_HANDLE main_asset_mcon,
					 _in_ MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def);
	static void HandleCancelSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon,
					       uint32_t from_playlist_entry_id,
					       uint32_t to_playlist_entry_id);
	static void HandleHalt(MCM_MEDIACONN_HANDLE main_asset_mcon,
			       MSM_SPLICER_HALT_CALLBACK halt_callback,
			       ITEM_PARAMS *p_params,
			       const void *p_private_data) ;
	static void HandleResume(MCM_MEDIACONN_HANDLE main_asset_mcon,
				 ITEM_PARAMS *p_params) ;
	static void HandleSetStartLiveInSubstParams(MCM_MEDIACONN_HANDLE     main_asset_mcon,
						    uint32_t                 starting_subst_entry_id,
						    XBOOL                    is_start_subst_offset_valid,
						    XI64                     shrec_msec_position);

	static void IsSwitchPointDefTooLate(XCONNECTION main_asset_mcon,
					    uint32_t   from_playlist_entry_id,
					    uint32_t   to_playlist_entry_id,
					    MS_STATUS  status,
					    int32_t    speed,
					    XBOOL      is_valid);

	static void CopyMsmSwichDefToSplicerSwitchDef(const MSM_SPLICER_SWITCH_DEFINITION *p_msm_switch_def,
						      SPLICER_SWITCH_POINT_DEFINITION	 *p_splicer_switch_def);
	static void CopyMsmTrasitionPointToSplicerTransitionPoint(
	    const MSM_SPLICER_TRANSITION_POINT_DEFINITION *p_msm_trans_point,
	    SPLICER_TRANSITION_POINT_DEFINITION	*p_splicer_trans_point);
#endif
	static void TruncateSegmentedDownloadCB(_in_ ITEM             *p_item,
						_in_ ITEM_ACTION_LIST *p_action_list,
						_in_ ITEM_PARAMS      *p_out_params,
						_in_ MS_STATUS         result);
#if defined (ENABLE_STREAM_TO_NETWORK)
	static MS_STATUS GetStreamingPath(char *buffer, size_t max_length);
	static MS_STATUS GetTranscodingConfigValues(uint16_t *port, char *buffer, size_t max_length);
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_TRANSCODING
        static void HandleRegisterTranscoderOutputTimingHandler(MCM_MEDIACONN_HANDLE h_media_connection, void *listener_func);
        static void HandleUnregisterTranscoderOutputTimingHandler(MCM_MEDIACONN_HANDLE h_media_connection);
        static void HandleGetNextDRMSubLicense(MCM_MEDIACONN_HANDLE h_media_connection, void *listener_func);
        static void HandleUpdateAppInfo(MCM_MEDIACONN_HANDLE h_media_connection, void *a_pAppInfo);
        static void HandleSetTranscoderSourceGrowingStatus(MCM_MEDIACONN_HANDLE h_media_connection, bool is_growing);
#endif

#ifdef NOT_DEFINED
	static MS_STATUS ParseNetSrcFromSystemLocator(
	    SYSTEMLOCATOR_Handle   locator,
	    MS_NET_SRC            *p_net_src);
	static void IPIntToString(int ip_address, char *ip_address_str);
	static void NumToString(int num, char *str, int max_digits);
#endif



        struct VIDEO_AUDIO_INFO
        {
	    XBOOL                  video_found;
	    XBOOL                  audio_found;
	    XBOOL                  pcr_found;
	    uint32_t               video_pid;
	    uint32_t               audio_pid;
	    uint32_t               pcr_pid;
	    uint32_t               video_enc_type;
	    uint32_t               audio_enc_type;
	};

        static void InitVideoAudioInfo(_out_ VIDEO_AUDIO_INFO  *p_info);

        /* parsing of SCI info */
        static SYSTEM_STATUS GetVideoAudioInfoFromSciObject(
	    _in_ SYSTEMOBJECT_HANDLE     mso_handle,
	    _in_ const uint32_t          *p_esi_array,
	    _in_ int                     esi_array_length,
	    _out_ VIDEO_AUDIO_INFO       *p_component_info);

#ifdef ENABLE_TRANSCODING
static bool IsAffectedByPmtChange(
        _in_ MCM_MEDIACONN_HANDLE h_media_connection,
        _in_ MSM_SCI_SCSI_CACHE   sci_scsi_cache,
        _in_ uint32_t             *new_esi_ids_array,
        _in_ uint32_t             new_esi_ids_array_length);

static MSM_DEVICEMAN_STATUS HandleSCSIForTranscoding(
        MCM_MEDIACONN_HANDLE h_media_connection,
        SYSTEMOBJECT_HANDLE  scsi_handle,
	XBOOL                *p_should_delete_object);
#endif

	static XBOOL IsESIObjectCompliantWithESIArray(_in_ SYSTEMOBJECT_HANDLE child_handle,
						      _in_ const uint32_t* p_esi_array,
						      _in_ int esi_array_length);
#ifdef ENABLE_STREAM_TO_NETWORK

	static void HttpRequestCallback(HTTPSERVER_API_Connection_t connection,
					HTTPSERVER_API_CB_STATUS_t cb_status,
					HTTPSERVER_API_UserData_t user_data);

static void HandleVerticalHttpRequestCallback(_in_ int 			  *p_socket_fd,
					      _in_ HTTPSERVER_API_Connection_t *p_http_server_conn);

static MS_STATUS ParseVerticalRequest( _in_ HTTPSERVER_API_Connection_t http_server_conn,
				       _out_ MS_VERTICAL_HTTP_REQ_INFO *p_request_info);

static void HandleHorizontalHttpRequestCallback(_in_ int                          *p_socket_fd,
						_in_ HTTPSERVER_API_Connection_t *p_http_server_conn);

static void DoGetRequestTransitionActions( _in_ ITEM*           p_item,
					   _in_ ITEM_PARAMS*    p_item_params);

static void DoHeadRequestAction( _in_ ITEM*           p_item,
				 _in_ ITEM_PARAMS*    p_item_params);

	static void HttpRequestCallbackConnectionStopped(_in_ ITEM             *p_item,
							 _in_ ITEM_ACTION_LIST *p_action_list,
							 _in_ MS_STATUS         result);

	static void ProcessHttpRequestCallbackDone(_in_ ITEM             *p_item,
					    _in_ ITEM_ACTION_LIST *p_action_list,
					    _in_ ITEM_PARAMS      *p_out_params,
					    _in_ MS_STATUS         result);

	static void HorizontalClientInitItemParams(_out_	ITEM_PARAMS	*p_params);

	static void HandleHttpReqStatus(
	    _in_ MS_REQUEST_HTTP_REQ_STATUS_FROM_LISTENER req_status_msg);

        static void HorizontalClientGetRequestState(_in_ ITEM  *p_item,
						    _in_ const char *request_type,
						    _out_ NET_REQUEST_STATE *p_request_state);

        static void HorizontalClientUpdateRequestState(_in_ ITEM  *p_item,
						       _in_ const char* request_type,
						       _in_ NET_REQUEST_STATE request_state);
        static void HorizontalClientHandlePendingGetRequest(_in_ ITEM  *p_item);

        static MS_STATUS HorizontalClientPrepareItemParamsWithRequest(
            _in_ XCONNECTION      xcon,
            _out_ ITEM_PARAMS     *p_params);

        static uint32_t HorizontalClientHandleCreateMSSI(
	    _in_ ITEM  *p_item,
	    _in_ SYSTEM_EXCEPTION_Type exception_type);
#endif

        static void PrepareTranscodingDrmInternallyDone(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ ITEM_PARAMS      *p_out_params,
	    _in_ MS_STATUS         result);
        static void FreeTranscodingDrmInternallyDone(
	    _in_ ITEM             *p_item,
	    _in_ ITEM_ACTION_LIST *p_action_list,
	    _in_ MS_STATUS         result);

	static MS_STATUS PrepareIptvLiveParams(ITEM_PARAMS *p_params);

	/*static MS_STATUS PrepareRecordParams(ITEM_PARAMS *p_params,
					     SYSTEMLOCATOR_Handle destination_locator,
					     MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag,
					     const char* p_dest_string);*/


	/* parse String from DSI object */
	static MS_STATUS GetStringFromDSIObject(SYSTEMOBJECT_HANDLE sys_object_handle,
						SYSTEMOBJECT_PROPID prop_id,
					 char*    dest,
					 uint32_t dest_len);

/* for relevant connections - fill the sharing criteria in the given item param */
        static MS_STATUS GetSharingCriteria(MCM_MEDIACONN_TYPE mc_type,
					    MCM_MEDIACONN_HANDLE h_media_connection,
					    ITEM_PARAMS *p_params);

        static void CreateItemInSession(MS_XCON_TYPE                     xcon_type,
					MS_CONNECTION_ENCRYPTION_TYPE    encryption_type,
					MCM_MEDIACONN_HANDLE             h_media_connection,
					ITEM_PARAMS                     *p_params);


/* to string functions */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	static const char* SystemStreamTypeToString(int stream_type);
#ifdef ENABLE_DYNAMIC
	static const char* SplicerEventTypeToString(MSM_SPLICER_EVENT splicer_event);
#endif
	static const char* MsmActivityToString(MSM_DEVICEMAN_Activity activity);
	static const char* ReferencePointToString(MS_SP_REF_POINT ref_point);
	static const char* SystemExceptionToString(SYSTEM_EXCEPTION_Type exception_type);
	static const char* McmActivityTypeToString(int activity_type);
#endif


    };
};
#endif /* __cplusplus */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
MS_STATUS MS_FUSION_ParseFullFileNameFromShrecLocator(
    _in_ SYSTEMLOCATOR_Handle  locator,
    _in_ unsigned int          buf_size,
    _out_ char                 *file_name);

/*===========================================================================*/
/**
 * @brief This API is relevant for Shared-Planner client. It informs MS on the offset of the streamed-data inside the NFF file, and the name of the vfile.
 * @pre
 *
 * @param h_media_connection Media connection handle.
 * @param stream_offset      The offset of the AV-streamed-data in the NFF file [= (-vfile_offset+TOC_size)].
 * @param vfile_locator      includes the name of the vfile.
 *
 * @temporal synchronous, immediate/long
 * @sa
 */
/*===========================================================================*/
PUBFUNC void MS_FUSION_SetStreamPlayInfo(
    _in_ MCM_MEDIACONN_HANDLE 	 h_media_connection,
    _in_ XI64                    stream_offset,
    _in_ SYSTEMLOCATOR_Handle    vfile_locator);

PUBFUNC MS_STATUS MS_FUSION_Term(void);

PUBFUNC MS_STATUS MS_FUSION_InitInternal(void);

PUBFUNC MS_STATUS MS_FUSION_InitExternalActiveLevel(void);

PUBFUNC MS_STATUS MS_FUSION_InitExternalPVRLevel(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif  /* MS_FUSION_H_ */




