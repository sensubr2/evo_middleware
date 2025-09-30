/*
	oipf_peerwrapper.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

void OIPFAppMgr_notifyApplicationPeerWrapper(TOIPFContext in_ctx, OIPFAppMgrNotificationEnum in_notificationType, uTOIPFPeerNotificationTarget* in_target);
slim_bool OIPFAppMgr_isBroadbandOperationalPeerWrapper(TOIPFContext in_ctx);
slim_word OIPFAppMgr_getPlatformAvailableKeySetPeerWrapper(TOIPFContext in_ctx);
void OIPFAppMgr_setKeySetPeerWrapper(TOIPFContext in_ctx, slim_word in_keyset);
slim_int OIPFAVControl_UpdateScreenRectanglePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height);
slim_int OIPFAVControl_SetSourcePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid);
slim_int OIPFAVControl_GetMimeTypeForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid, OIPFString* out_mimetype);
slim_int OIPFAVControl_PlayPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed);
slim_int OIPFAVControl_StopPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFAVControl_SeekPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_pos);
slim_int OIPFAVControl_GetPositionAndDurationPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_curposition, slim_int *out_totaltime);
OIPFAVControlPlayStateEnum OIPFAVControl_GetPlayStatePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
OIPFAVControlErrorEnum OIPFAVControl_GetErrorPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFAVControl_GetTrackPropertiesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_curtrack, slim_int *out_totaltracks);
slim_int OIPFAVControl_ChangeTrackPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_track);
slim_int OIPFAVControl_SetVolumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume);
slim_double OIPFAVControl_GetCurrentSpeedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFAVControl_SetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen);
slim_int OIPFAVControl_GetNumPlaybackSpeedsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_double OIPFAVControl_GetPlaybackSpeedForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index);
void OIPFAVControl_SetPersistAfterDiscardInstancePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_persist);
slim_int OIPFAVControl_GetNumAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);
slim_int OIPFAVControl_GetAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID);
slim_int OIPFAVControl_GetPropertyForAVComponentIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property);
slim_int OIPFAVControl_GetNumActiveAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);
slim_int OIPFAVControl_GetActiveAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString* out_avComponentID);
slim_int OIPFAVControl_SelectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);
slim_int OIPFAVControl_UnselectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);
slim_bool OIPFAVControl_GetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFCapabilities_GetXMLCapabibitiesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_xmlCapabilities);
slim_int OIPFCapabilities_GetExtraHDVideoDecodesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes);
slim_int OIPFCapabilities_GetExtraSDVideoDecodesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes);
slim_int OIPFCapabilities_HasCapabilityPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_profileName, slim_bool *out_result);
slim_int OIPFChannelList_GetNumChannelsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFChannelList_GetCcIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_channelIndex, OIPFString* out_ccid);
slim_int OIPFChannel_GetPropertyForCCIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid, TOIPFChannelProperty *inout_property);
slim_bool OIPFChannelList_IsValidChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid);
slim_int OIPFChannelList_GetCcIDByTripletPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_onid, slim_int in_tsid, slim_int in_sid, OIPFString* out_ccid);
slim_int OIPFApplicationPrivateData_GetCurrentChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, OIPFString *out_ccID);
void OIPFConfiguration_GetLocaleInfoPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFLocaleInfo *out_localeInfo);
slim_int HbbTVDiscInfo_GetFreePeerWrapper();
slim_int HbbTVDiscInfo_GetTotalPeerWrapper();
slim_int HbbTVDiscInfo_GetReservedPeerWrapper();
slim_int HbbTVApplicationPrivateData_GetFreeMemPeerWrapper();
slim_int OIPFDownloadTrigger_RegisterDownloadCADPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_CADescriptor, slim_time in_downloadStart, OIPFString *out_downloadID);
slim_int OIPFDownloadTrigger_RegisterDownloadURLPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_URL, slim_char *in_contentType, slim_time in_downloadStart, OIPFString *out_downloadID);
slim_bool OIPFDownloadManager_PausePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid);
slim_bool OIPFDownloadManager_ResumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid);
slim_bool OIPFDownloadManager_RemovePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid);
slim_int OIPFDownloadCollection_GetNumDownloadsForQueryIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_queryid);
slim_int OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_queryid, slim_int in_index, OIPFString* out_downloadid);
slim_int OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask);
slim_int OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask, OIPFString* out_downloadid);
slim_int OIPFDownload_GetPropertyForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, TOIPFDownloadProperty *inout_property);
slim_int OIPFDownload_GetDrmControlInformationForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, slim_int in_index, TOIPFDRMControlInfo *out_drmControlInfo);
slim_int OIPFDownloadManager_GetDiscInfoPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFDiscInfoProperty *inout_discInfo);
slim_int OIPFDRMAgent_SendDRMMessagePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_msgType, slim_char *in_msg, slim_char *in_DRMSystemID, OIPFString* out_msgID);
slim_int OIPFDRMAgent_SendContentPurchaseMessagePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_messageNb, slim_char *in_messageBytes, slim_char *in_DRMSystemID);
/*OIPFParentalControlPINResult OIPFConfiguration_SetParentalControlPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_oldPcPIN, slim_char *in_newPcPIN);
OIPFParentalControlPINResult OIPFConfiguration_EnablePcPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_bool in_enable, slim_char *in_PcPIN);
slim_bool OIPFConfiguration_GetPcPINEnabledPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);
slim_bool OIPFConfiguration_GetPINEntryLockedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);
OIPFParentalControlPINResult OIPFConfiguration_UnlockWithParentalControlPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id, slim_char* in_PcPIN, slim_int in_duration);
OIPFParentalControlPINResult OIPFConfiguration_VerifyPcPINPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_PcPIN);
OIPFParentalControlPINResult OIPFConfiguration_SetBlockUnratedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_PcPIN, slim_bool in_blocked);
*/
slim_bool OIPFConfiguration_GetBlockUnratedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);
slim_int OIPFParentalRatingSchemeCollection_GetNumRatingSchemesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);
slim_int OIPFParentalRatingSchemeCollection_GetRatingSchemeNameForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, OIPFString* out_name);
slim_bool OIPFParentalRatingSchemeCollection_VerifyRatingSchemeNamePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_name);
slim_int OIPFParentalRatingScheme_GetPropertyForNamePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeProperty *inout_property);
slim_int OIPFParentalRatingScheme_GetValueByKeyForNamePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_name, TOIPFParentalRatingSchemeItemProperty *inout_property);
slim_int OIPFParentalRatingCollection_GetNumRatingsForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id);
/*slim_int OIPFParentalRatingCollection_AddRatingForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_id, slim_char* in_scheme, slim_char* in_name, slim_int in_value, slim_int in_labels, slim_char *in_region); */
slim_int OIPFParentalRatingCollection_GetRatingForIDIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_int in_index, slim_char* in_id, OIPFString *out_id);
slim_int OIPFParentalRating_GetPropertyForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ratingid, TOIPFParentalRatingProperty *inout_property);
slim_int OIPFVideoBroadcast_UpdateScreenRectanglePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height);
void OIPFVideoBroadcast_SetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen);
slim_bool OIPFVideoBroadcast_GetFullScreenPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
OIPFVideoBroadCastPlaystateEnum OIPFVideoBroadcast_GetPlayStatePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_CreateChannelCCIDDirectPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_dsd, slim_int in_sid, OIPFString *out_ccid);
slim_int OIPFVideoBroadcast_CreateChannelCCIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_idType, slim_int in_onid, slim_int in_tsid, slim_int in_sid, slim_int in_sourceId, slim_char* in_ipBroadcastID, OIPFString* out_ccid);
void OIPFVideoBroadcast_SetChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFSetChannelMethodEnum in_method,
    slim_char* in_ccid, slim_bool in_trickplay, slim_char* in_contentAccessDescriptorURL, slim_int in_offset);
slim_int OIPFVideoBroadcast_GetCurrentChannelPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_ccID);
void OIPFVideoBroadcast_StopPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
void OIPFVideoBroadcast_ReleasePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_GetVolumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_SetVolumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume);
slim_int OIPFProgrammeCollection_GetNumProgrammesPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFProgrammeCollection_GetProgrammeIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFString *out_programmeid);
slim_int OIPFProgramme_GetPropertyForIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_programmeid, TOIPFProgrammeProperty *inout_property);
slim_int OIPFVideoBroadcast_GetNumAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);
slim_int OIPFVideoBroadcast_GetAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID);
slim_int OIPFVideoBroadcast_GetPropertyForAVComponentIDPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property);
slim_int OIPFVideoBroadcast_GetNumActiveAVComponentsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);
slim_int OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID);
slim_int OIPFVideoBroadcast_SelectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);
slim_int OIPFVideoBroadcast_UnselectComponentPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);
OIPFVideoBroadcastRecordingStateEnum OIPFVideoBroadcast_GetRecordingStatePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_GetPlaybackOffsetPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_GetMaxOffsetPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_GetPlayPostionPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_double OIPFVideoBroadcast_GetPlaySpeedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_bool OIPFVideoBroadcast_GetTimeShiftSynchronisedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
#endif
slim_int OIPFVideoBroadcast_GetNumPlaySpeedsPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_double OIPFVideoBroadcast_GetPlaySpeedForIndexPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index);
slim_int OIPFVideoBroadcast_RecordNowPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_duration, OIPFString* out_recordingID);
void OIPFVideoBroadcast_StopRecordingPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_bool OIPFVideoBroadcast_PausePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_bool OIPFVideoBroadcast_ResumePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_bool OIPFVideoBroadcast_SetSpeedPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed);
slim_bool OIPFVideoBroadcast_SeekPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_offset, OIPFVideoBroadcastSeekOriginEnum in_reference);
slim_bool OIPFVideoBroadcast_StopTimeshiftPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFVideoBroadcast_SetStreamEventFilterPeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_targetUrl, slim_char *in_eventName, slim_bool in_enable);
slim_int Oipf_CreateOipfInstancePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId);
void Oipf_DiscardOipfInstancePeerWrapper(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId);/* missing newline added to satisfy ST20 compiler */

