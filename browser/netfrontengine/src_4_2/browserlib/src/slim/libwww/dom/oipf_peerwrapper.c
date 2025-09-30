#include <slim/slim.h>
#include <slim/hbbtv/oipf_externalevents.h>
#include <libwww/dom/slim_dom_ext_framework.h>
#include <libwww/dom/slim_dom_ext_private.h>
#include <slim/hbbtv/oipfpeer.h>

void OIPFAppMgr_notifyApplicationPeerWrapper(TOIPFContext in_ctx, OIPFAppMgrNotificationEnum in_notificationType, uTOIPFPeerNotificationTarget* in_target) {
 OIPFAppMgr_notifyApplicationPeer(in_ctx, in_notificationType, in_target);
}

slim_bool OIPFAppMgr_isBroadbandOperationalPeerWrapper(TOIPFContext in_ctx) {
 return OIPFAppMgr_isBroadbandOperationalPeer(in_ctx);
}

slim_word OIPFAppMgr_getPlatformAvailableKeySetPeerWrapper(TOIPFContext in_ctx) {
 return OIPFAppMgr_getPlatformAvailableKeySetPeer(in_ctx);
}

void OIPFAppMgr_setKeySetPeerWrapper(TOIPFContext in_ctx, slim_word in_keyset) {
 OIPFAppMgr_setKeySetPeer(in_ctx, in_keyset);
}

slim_int OIPFAVControl_UpdateScreenRectanglePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height) {
 return OIPFAVControl_UpdateScreenRectanglePeer( in_ctx, in_instance,  in_x,  in_y,  in_width,  in_height);
}

slim_int OIPFAVControl_SetSourcePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid) {
 return OIPFAVControl_SetSourcePeer( in_ctx, in_instance, in_sourceid);
}

slim_int OIPFAVControl_GetMimeTypeForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid, OIPFString* out_mimetype) {
 return OIPFAVControl_GetMimeTypeForIDPeer( in_ctx, in_instance, in_sourceid,  out_mimetype);
}

slim_int OIPFAVControl_PlayPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed) {
 return OIPFAVControl_PlayPeer( in_ctx, in_instance,  in_speed);
}

slim_int OIPFAVControl_StopPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFAVControl_StopPeer( in_ctx, in_instance);
}

slim_int OIPFAVControl_SeekPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_pos) {
 return OIPFAVControl_SeekPeer( in_ctx, in_instance,  in_pos);
}

slim_int OIPFAVControl_GetPositionAndDurationPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_curposition, slim_int *out_totaltime) {
 return OIPFAVControl_GetPositionAndDurationPeer( in_ctx, in_instance, out_curposition, out_totaltime);
}

OIPFAVControlPlayStateEnum OIPFAVControl_GetPlayStatePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFAVControl_GetPlayStatePeer(in_ctx, in_instance);
}

OIPFAVControlErrorEnum OIPFAVControl_GetErrorPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFAVControl_GetErrorPeer( in_ctx, in_instance);
}

slim_int OIPFAVControl_GetTrackPropertiesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_curtrack, slim_int *out_totaltracks) {
 return OIPFAVControl_GetTrackPropertiesPeer( in_ctx, in_instance, out_curtrack, out_totaltracks);
}

slim_int OIPFAVControl_ChangeTrackPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_track) {
 return OIPFAVControl_ChangeTrackPeer( in_ctx, in_instance,  in_track);
}

slim_int OIPFAVControl_SetVolumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume) {
 return OIPFAVControl_SetVolumePeer(in_ctx, in_instance,  in_volume);
}

slim_double OIPFAVControl_GetCurrentSpeedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFAVControl_GetCurrentSpeedPeer( in_ctx, in_instance);
}

slim_int OIPFAVControl_SetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen) {
 return OIPFAVControl_SetFullScreenPeer( in_ctx, in_instance,  in_fullscreen);
}

slim_int OIPFAVControl_GetNumPlaybackSpeedsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFAVControl_GetNumPlaybackSpeedsPeer( in_ctx, in_instance);
}

slim_double OIPFAVControl_GetPlaybackSpeedForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index) {
 return OIPFAVControl_GetPlaybackSpeedForIndexPeer( in_ctx, in_instance,  in_index);
}

void OIPFAVControl_SetPersistAfterDiscardInstancePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_persist) {
 OIPFAVControl_SetPersistAfterDiscardInstancePeer( in_ctx, in_instance,  in_persist);
}

slim_int OIPFAVControl_GetNumAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType) {
 return OIPFAVControl_GetNumAVComponentsPeer( in_ctx, in_instance, in_componentType);
}

slim_int OIPFAVControl_GetAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID) {
 return OIPFAVControl_GetAVComponentIDByIndexPeer( in_ctx, in_instance,  in_componentType,  in_index, out_avComponentID);
}

slim_int OIPFAVControl_GetPropertyForAVComponentIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property) {
 return OIPFAVControl_GetPropertyForAVComponentIDPeer( in_ctx, in_instance, in_AVComponentID, inout_property);
}

slim_int OIPFAVControl_GetNumActiveAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType) {
 return OIPFAVControl_GetNumActiveAVComponentsPeer( in_ctx, in_instance,  in_componentType);
}

slim_int OIPFAVControl_GetActiveAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString* out_avComponentID) {
 return OIPFAVControl_GetActiveAVComponentIDByIndexPeer( in_ctx, in_instance,  in_componentType, in_index,  out_avComponentID);
}

slim_int OIPFAVControl_SelectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID) {
 return OIPFAVControl_SelectComponentPeer( in_ctx, in_instance,  in_componentID);
}

slim_int OIPFAVControl_UnselectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID) {
 return OIPFAVControl_UnselectComponentPeer( in_ctx, in_instance,  in_componentID);
}

slim_bool OIPFAVControl_GetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFAVControl_GetFullScreenPeer( in_ctx, in_instance);
}

slim_int OIPFCapabilities_GetXMLCapabibitiesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_xmlCapabilities) {
 return OIPFCapabilities_GetXMLCapabibitiesPeer( in_ctx, in_instance, out_xmlCapabilities);
}

slim_int OIPFCapabilities_GetExtraHDVideoDecodesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes) {
 return OIPFCapabilities_GetExtraHDVideoDecodesPeer( in_ctx, in_instance, out_amountOfDecodes);
}

slim_int OIPFCapabilities_GetExtraSDVideoDecodesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes) {
 return OIPFCapabilities_GetExtraSDVideoDecodesPeer(in_ctx, in_instance, out_amountOfDecodes);
}

slim_int OIPFCapabilities_HasCapabilityPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_profileName, slim_bool *out_result) {
 return OIPFCapabilities_HasCapabilityPeer( in_ctx, in_instance, in_profileName, out_result);
}

slim_int OIPFChannelList_GetNumChannelsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFChannelList_GetNumChannelsPeer( in_ctx, in_instance);
}

slim_int OIPFChannelList_GetCcIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_channelIndex, OIPFString* out_ccid) {
 return OIPFChannelList_GetCcIDByIndexPeer( in_ctx, in_instance,  in_channelIndex,  out_ccid);
}

slim_int OIPFChannel_GetPropertyForCCIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid, TOIPFChannelProperty *inout_property) {
 return OIPFChannel_GetPropertyForCCIDPeer( in_ctx, in_instance,  in_ccid, inout_property);
}

slim_bool OIPFChannelList_IsValidChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid) {
 return OIPFChannelList_IsValidChannelPeer( in_ctx, in_instance,  in_ccid);
}

slim_int OIPFChannelList_GetCcIDByTripletPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_onid, slim_int in_tsid, slim_int in_sid, OIPFString* out_ccid) {
 return OIPFChannelList_GetCcIDByTripletPeer( in_ctx, in_instance, in_onid,  in_tsid,  in_sid,  out_ccid);
}

slim_int OIPFApplicationPrivateData_GetCurrentChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, OIPFString *out_ccID) {
 return OIPFApplicationPrivateData_GetCurrentChannelPeer( in_ctx,  in_instance, out_ccID);
}

void OIPFConfiguration_GetLocaleInfoPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFLocaleInfo *out_localeInfo) {
 OIPFConfiguration_GetLocaleInfoPeer( in_ctx, in_instance, out_localeInfo);
}

slim_int HbbTVDiscInfo_GetFreePeerWrapper() {
 return HbbTVDiscInfo_GetFreePeer();
}

slim_int HbbTVDiscInfo_GetTotalPeerWrapper() {
 return HbbTVDiscInfo_GetTotalPeer();
}

slim_int HbbTVDiscInfo_GetReservedPeerWrapper() {
 return HbbTVDiscInfo_GetReservedPeer();
}

slim_int HbbTVApplicationPrivateData_GetFreeMemPeerWrapper() {
 return HbbTVApplicationPrivateData_GetFreeMemPeer();
}

slim_int OIPFDownloadTrigger_RegisterDownloadCADPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_CADescriptor, slim_time in_downloadStart, OIPFString *out_downloadID) {
 return OIPFDownloadTrigger_RegisterDownloadCADPeer( in_ctx, in_instance, in_CADescriptor,  in_downloadStart, out_downloadID);
}

slim_int OIPFDownloadTrigger_RegisterDownloadURLPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_URL, slim_char *in_contentType, slim_time in_downloadStart, OIPFString *out_downloadID) {
 return OIPFDownloadTrigger_RegisterDownloadURLPeer( in_ctx, in_instance, in_URL, in_contentType,  in_downloadStart, out_downloadID);
}

slim_bool OIPFDownloadManager_PausePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid) {
 return OIPFDownloadManager_PausePeer( in_ctx, in_instance,  in_downloadid);
}

slim_bool OIPFDownloadManager_ResumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid) {
 return OIPFDownloadManager_ResumePeer( in_ctx, in_instance,  in_downloadid);
}

slim_bool OIPFDownloadManager_RemovePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid) {
 return OIPFDownloadManager_RemovePeer( in_ctx, in_instance,  in_downloadid);
}

slim_int OIPFDownloadCollection_GetNumDownloadsForQueryIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_queryid) {
 return OIPFDownloadCollection_GetNumDownloadsForQueryIDPeer( in_ctx, in_instance, in_queryid);
}

slim_int OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_queryid, slim_int in_index, OIPFString* out_downloadid) {
 return OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeer( in_ctx, in_instance, in_queryid,  in_index,  out_downloadid);
}

slim_int OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask) {
 return OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer( in_ctx, in_instance,  in_domain,  in_statesMask);
}

slim_int OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask, OIPFString* out_downloadid) {
 return OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer(in_ctx, in_instance,  in_index, in_domain,  in_statesMask,  out_downloadid);
}

slim_int OIPFDownload_GetPropertyForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, TOIPFDownloadProperty *inout_property) {
 return OIPFDownload_GetPropertyForIDPeer( in_ctx, in_instance,  in_downloadid, inout_property);
}

slim_int OIPFDownload_GetDrmControlInformationForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, slim_int in_index, TOIPFDRMControlInfo *out_drmControlInfo) {
 return OIPFDownload_GetDrmControlInformationForIndexPeer( in_ctx, in_instance, in_downloadid, in_index, out_drmControlInfo);
}

slim_int OIPFDownloadManager_GetDiscInfoPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFDiscInfoProperty *inout_discInfo) {
 return OIPFDownloadManager_GetDiscInfoPeer( in_ctx, in_instance, inout_discInfo);
}

slim_int OIPFDRMAgent_SendDRMMessagePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_msgType, slim_char *in_msg, slim_char *in_DRMSystemID, OIPFString* out_msgID) {
 return OIPFDRMAgent_SendDRMMessagePeer( in_ctx, in_instance, in_msgType, in_msg, in_DRMSystemID,  out_msgID);
}

slim_int OIPFDRMAgent_SendContentPurchaseMessagePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_messageNb, slim_char *in_messageBytes, slim_char *in_DRMSystemID) {
 return OIPFDRMAgent_SendContentPurchaseMessagePeer( in_ctx, in_instance,  in_messageNb, in_messageBytes, in_DRMSystemID);
}

/*OIPFParentalControlPINResult OIPFConfiguration_SetParentalControlPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_oldPcPIN, slim_char *in_newPcPIN) {
 return OIPFConfiguration_SetParentalControlPINPeer( in_ctx,  in_instance, in_oldPcPIN, in_newPcPIN);
}

OIPFParentalControlPINResult OIPFConfiguration_EnablePcPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_bool in_enable, slim_char *in_PcPIN) {
 return OIPFConfiguration_EnablePcPINPeer( in_ctx, in_instance,  in_enable, in_PcPIN);
}

slim_bool OIPFConfiguration_GetPcPINEnabledPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance) {
 return OIPFConfiguration_GetPcPINEnabledPeer( in_ctx,  in_instance);
}

slim_bool OIPFConfiguration_GetPINEntryLockedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance) {
 return OIPFConfiguration_GetPINEntryLockedPeer( in_ctx,  in_instance);
}

OIPFParentalControlPINResult OIPFConfiguration_UnlockWithParentalControlPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id, slim_char* in_PcPIN, slim_int in_duration) {
 return OIPFConfiguration_UnlockWithParentalControlPINPeer( in_ctx,  in_instance,  in_id,  in_PcPIN,  in_duration);
}

OIPFParentalControlPINResult OIPFConfiguration_VerifyPcPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_PcPIN) {
 return OIPFConfiguration_VerifyPcPINPeer( in_ctx,  in_instance, in_PcPIN);
}

OIPFParentalControlPINResult OIPFConfiguration_SetBlockUnratedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_PcPIN, slim_bool in_blocked) {
 return OIPFConfiguration_SetBlockUnratedPeer( in_ctx, in_instance, in_PcPIN,  in_blocked);
}
*/
slim_bool OIPFConfiguration_GetBlockUnratedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance) {
 return OIPFConfiguration_GetBlockUnratedPeer( in_ctx,  in_instance);
}

slim_int OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance) {
 return OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeer( in_ctx,  in_instance);
}

slim_int OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, OIPFString* out_name) {
 return OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeer( in_ctx,  in_instance,  in_index,  out_name);
}

slim_bool OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_name) {
 return OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeer( in_ctx,  in_instance,  in_name);
}

slim_int OIPFParentalRatingScheme_GetPropertyForNamePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeProperty *inout_property) {
 return OIPFParentalRatingScheme_GetPropertyForNamePeer( in_ctx, in_instance,  in_name, inout_property);
}

slim_int OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeItemProperty *inout_property) {
 return OIPFParentalRatingScheme_GetValueByKeyForNamePeer( in_ctx, in_instance,  in_name, inout_property);
}

slim_int OIPFParentalRatingCollection_GetNumRatingsForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id) {
 return OIPFParentalRatingCollection_GetNumRatingsForIDPeer( in_ctx,  in_instance,  in_id);
}

/*slim_int OIPFParentalRatingCollection_AddRatingForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_id, slim_char* in_scheme, slim_char* in_name, slim_int in_value, slim_int in_labels, slim_char *in_region) {
 return OIPFParentalRatingCollection_AddRatingForIDPeer( in_ctx,  in_instance, in_id,  in_scheme,  in_name,  in_value,  in_labels, in_region);
}*/

slim_int OIPFParentalRatingCollection_GetRatingForIDIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, slim_char* in_id, OIPFString *out_id) {
 return OIPFParentalRatingCollection_GetRatingForIDIndexPeer( in_ctx,  in_instance,  in_index, in_id, out_id);
}

slim_int OIPFParentalRating_GetPropertyForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ratingid, TOIPFParentalRatingProperty *inout_property) {
 return OIPFParentalRating_GetPropertyForIDPeer( in_ctx, in_instance,  in_ratingid, inout_property);
}

slim_int OIPFVideoBroadcast_UpdateScreenRectanglePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height) {
 return OIPFVideoBroadcast_UpdateScreenRectanglePeer( in_ctx, in_instance,  in_x,  in_y,  in_width,  in_height);
}

void OIPFVideoBroadcast_SetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen) {
 OIPFVideoBroadcast_SetFullScreenPeer( in_ctx, in_instance,  in_fullscreen);
}

slim_bool OIPFVideoBroadcast_GetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetFullScreenPeer( in_ctx, in_instance);
}

OIPFVideoBroadCastPlaystateEnum OIPFVideoBroadcast_GetPlayStatePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetPlayStatePeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_CreateChannelCCIDDirectPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_dsd, slim_int in_sid, OIPFString *out_ccid) {
 return OIPFVideoBroadcast_CreateChannelCCIDDirectPeer( in_ctx, in_instance,  in_dsd,  in_sid, out_ccid);
}

slim_int OIPFVideoBroadcast_CreateChannelCCIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_idType, slim_int in_onid, slim_int in_tsid, slim_int in_sid, slim_int in_sourceId, slim_char* in_ipBroadcastID, OIPFString* out_ccid) {
 return OIPFVideoBroadcast_CreateChannelCCIDPeer( in_ctx, in_instance,  in_idType,  in_onid,  in_tsid,  in_sid,  in_sourceId,  in_ipBroadcastID,  out_ccid);
}

void OIPFVideoBroadcast_SetChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFSetChannelMethodEnum in_method,
    slim_char* in_ccid, slim_bool in_trickplay, slim_char* in_contentAccessDescriptorURL, slim_int in_offset)
{
OIPFVideoBroadcast_SetChannelPeer( in_ctx, in_instance,  in_method,
     in_ccid,  in_trickplay, in_contentAccessDescriptorURL,  in_offset);
}

slim_int OIPFVideoBroadcast_GetCurrentChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_ccID) {
 return OIPFVideoBroadcast_GetCurrentChannelPeer( in_ctx, in_instance, out_ccID);
}

void OIPFVideoBroadcast_StopPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 OIPFVideoBroadcast_StopPeer(in_ctx, in_instance);
}

void OIPFVideoBroadcast_ReleasePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 OIPFVideoBroadcast_ReleasePeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_GetVolumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetVolumePeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_SetVolumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume) {
 return OIPFVideoBroadcast_SetVolumePeer( in_ctx, in_instance, in_volume);
}

slim_int OIPFProgrammeCollection_GetNumProgrammesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFProgrammeCollection_GetNumProgrammesPeer( in_ctx, in_instance);
}

slim_int OIPFProgrammeCollection_GetProgrammeIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFString *out_programmeid) {
 return OIPFProgrammeCollection_GetProgrammeIDByIndexPeer( in_ctx, in_instance,  in_index, out_programmeid);
}

slim_int OIPFProgramme_GetPropertyForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_programmeid, TOIPFProgrammeProperty *inout_property) {
 return OIPFProgramme_GetPropertyForIDPeer( in_ctx, in_instance,  in_programmeid, inout_property);
}

slim_int OIPFVideoBroadcast_GetNumAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType) {
 return OIPFVideoBroadcast_GetNumAVComponentsPeer( in_ctx, in_instance, in_componentType);
}

slim_int OIPFVideoBroadcast_GetAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID) {
 return OIPFVideoBroadcast_GetAVComponentIDByIndexPeer( in_ctx, in_instance,  in_componentType,  in_index, out_avComponentID);
}

slim_int OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property) {
 return OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer( in_ctx, in_instance, in_AVComponentID, inout_property);
}

slim_int OIPFVideoBroadcast_GetNumActiveAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType) {
 return OIPFVideoBroadcast_GetNumActiveAVComponentsPeer( in_ctx, in_instance,  in_componentType);
}

slim_int OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID) {
 return OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer( in_ctx, in_instance,  in_componentType,  in_index, out_avComponentID);
}

slim_int OIPFVideoBroadcast_SelectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID) {
 return OIPFVideoBroadcast_SelectComponentPeer( in_ctx, in_instance,  in_componentID);
}

slim_int OIPFVideoBroadcast_UnselectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID) {
 return OIPFVideoBroadcast_UnselectComponentPeer( in_ctx, in_instance,  in_componentID);
}

OIPFVideoBroadcastRecordingStateEnum OIPFVideoBroadcast_GetRecordingStatePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetRecordingStatePeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_GetPlaybackOffsetPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetPlaybackOffsetPeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_GetMaxOffsetPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetMaxOffsetPeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_GetPlayPostionPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetPlayPostionPeer( in_ctx, in_instance);
}

slim_double OIPFVideoBroadcast_GetPlaySpeedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetPlaySpeedPeer( in_ctx, in_instance);
}

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_bool OIPFVideoBroadcast_GetTimeShiftSynchronisedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	return OIPFVideoBroadcast_GetTimeShiftSynchronisedPeer( in_ctx, in_instance);
}
#endif

slim_int OIPFVideoBroadcast_GetNumPlaySpeedsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_GetNumPlaySpeedsPeer( in_ctx, in_instance);
}

slim_double OIPFVideoBroadcast_GetPlaySpeedForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index) {
 return OIPFVideoBroadcast_GetPlaySpeedForIndexPeer( in_ctx, in_instance, in_index);
}

slim_int OIPFVideoBroadcast_RecordNowPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_duration, OIPFString* out_recordingID) {
 return OIPFVideoBroadcast_RecordNowPeer( in_ctx, in_instance,  in_duration,  out_recordingID);
}

void OIPFVideoBroadcast_StopRecordingPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 OIPFVideoBroadcast_StopRecordingPeer( in_ctx, in_instance);
}

slim_bool OIPFVideoBroadcast_PausePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_PausePeer( in_ctx, in_instance);
}

slim_bool OIPFVideoBroadcast_ResumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_ResumePeer( in_ctx, in_instance);
}

slim_bool OIPFVideoBroadcast_SetSpeedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed) {
 return OIPFVideoBroadcast_SetSpeedPeer( in_ctx, in_instance,  in_speed);
}

slim_bool OIPFVideoBroadcast_SeekPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_offset, OIPFVideoBroadcastSeekOriginEnum in_reference) {
 return OIPFVideoBroadcast_SeekPeer( in_ctx, in_instance, in_offset, in_reference);
}

slim_bool OIPFVideoBroadcast_StopTimeshiftPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance) {
 return OIPFVideoBroadcast_StopTimeshiftPeer( in_ctx, in_instance);
}

slim_int OIPFVideoBroadcast_SetStreamEventFilterPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_targetUrl, slim_char *in_eventName, slim_bool in_enable) {
 return OIPFVideoBroadcast_SetStreamEventFilterPeer( in_ctx, in_instance, in_targetUrl, in_eventName,  in_enable);
}

slim_int Oipf_CreateOipfInstancePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId) {
 return Oipf_CreateOipfInstancePeer(in_ctx, inout_oipfInstanceId);
}

void Oipf_DiscardOipfInstancePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId) {
 Oipf_DiscardOipfInstancePeer(in_ctx, inout_oipfInstanceId);
 return;
}
