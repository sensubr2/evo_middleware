
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

#if 0
struct _download_
{
	slim_int fAmountDownloaded;
	slim_char* fContentID;
	slim_char* fContentURL;
	slim_char* fDescription;
	slim_char* fIconURL;
	slim_char* fId;
	slim_char* fName;
	slim_char* fOriginSite;
	slim_char* fOriginSiteName;
	slim_int fDate;
	slim_int fState;
	slim_int fTimeElapsed;
	slim_int fTimeRemaining;
	slim_int fTotalSize;
	slim_char* fTransferType;
	slim_time fStartTime;
};

SLIM_ROM struct _download_ _DOWNLOADS_[] =
{
	{123434, SLIM_T("CID:1"), SLIM_T("http://google.com"), SLIM_T("Description1"), SLIM_T("http://"),
		SLIM_T("avatarid"), SLIM_T("Name1"), SLIM_T("originSite1"), SLIM_T("originSiteName1"),
		423, 1, 3212, 5434, 1000000, SLIM_T("transferType1"), { 2312, 42342} },
	{763434, SLIM_T("CID:2"), SLIM_T("http://yahoo.com"), SLIM_T("Description2"), SLIM_T("http://"),
		SLIM_T("avatarid"), SLIM_T("Name2"), SLIM_T("originSite2"), SLIM_T("originSiteName2"),
		423, 1, 32122, 54342, 1000002, SLIM_T("transferType2"), { 5312, 342} },
	{543434, SLIM_T("CID:3"), SLIM_T("http://example.com"), SLIM_T("Description3"), SLIM_T("http://"),
		SLIM_T("avatarid"), SLIM_T("Name3"), SLIM_T("originSite3"), SLIM_T("originSiteName3"),
		423, 1, 32123, 54343, 1000003, SLIM_T("transferType3"), { 7312, 7642} },
};

#define DOWNLOAD_MAX SLIM_ARRAYSIZE(_DOWNLOADS_)

#endif

slim_int OIPFDownloadTrigger_RegisterDownloadCADPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_CADescriptor, slim_time in_downloadStart, OIPFString *out_downloadID)
{
#if 0
	*out_downloadID = OIPF_AllocateString(SLIM_T(("peer dummy implementation return value")), 38);
	SLIM_DP(("Peer API call: OIPFDownloadTrigger_RegisterDownloadCADPeer"));
#endif

	return SLIM_E_GENERIC;
}

slim_int OIPFDownloadTrigger_RegisterDownloadURLPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_URL, slim_char *in_contentType, slim_time in_downloadStart, OIPFString *out_downloadID)
{
#if 0
	*out_downloadID = OIPF_AllocateString(SLIM_T(("peer dummy implementation return value")), 38);
	SLIM_DP(("Peer API call: OIPFDownloadTrigger_RegisterDownloadURLPeer"));
#endif

return SLIM_E_GENERIC;
}

slim_bool OIPFDownloadManager_PausePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid)
{
	SLIM_DP(("Peer API call: OIPFDownloadManager_PausePeer"));
	return slim_false;
}

slim_bool OIPFDownloadManager_ResumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid)
{
	SLIM_DP(("Peer API call: OIPFDownloadManager_ResumePeer"));
	return slim_false;
}

slim_bool OIPFDownloadManager_RemovePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid)
{
	SLIM_DP(("Peer API call: OIPFDownloadManager_RemovePeer"));
	return slim_false;
}

slim_int OIPFDownloadManager_GetDiscInfoPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFDiscInfoProperty *inout_discInfo)
{
	SLIM_DP(("Peer API call: OIPFDownloadManager_GetDiscInfoPeer"));
	return SLIM_E_GENERIC;
}

slim_int OIPFDownloadCollection_GetNumDownloadsForQueryIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_id)
{
	return 0;
}

slim_int OIPFDownloadCollection_GetDownloadIDForQueryIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  slim_char *in_id, slim_int in_index, OIPFString* out_downloadid)
{
#if 0
	slim_int i = in_index;
	if ((i>=0) && (i<DOWNLOAD_MAX))
	{
		*out_downloadid = OIPF_AllocateString(_DOWNLOADS_[i].fId, slim_strlen(_DOWNLOADS_[i].fId));
		return SLIM_E_OK;
	}
    #endif

	return SLIM_E_GENERIC;

}

slim_int OIPFDownloadCollection_GetNumFilterMatchesForDomainAndStatesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask)
{
	return 0;
}

slim_int OIPFDownloadCollection_GetDownloadIDForFilterMatchByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFDownloadDomainEnum in_domain, slim_int in_statesMask, OIPFString* out_downloadid)
{
	return SLIM_E_GENERIC;
}

slim_int OIPFDownload_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, TOIPFDownloadProperty *inout_property)
{
#if 0
	slim_int i;
	slim_char* pid;
	slim_char* pPropertyDownloadId;
	slim_bool found = slim_false;

	pPropertyDownloadId = in_downloadid;
	for(i=0;i<DOWNLOAD_MAX; i++)
	{
		pid = _DOWNLOADS_[i].fId;
		if (slim_strcmp(pid, pPropertyDownloadId) == 0)
		{
			switch(inout_property->fPropertyType)
			{
			case DOWNLOAD_PROPERTY_TOTALSIZE:
				inout_property->fPropertyValue.fTotalSize = _DOWNLOADS_[i].fTotalSize;
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_STATE:
				inout_property->fPropertyValue.fState = _DOWNLOADS_[i].fState;
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_AMOUNTDOWNLOADED:
				inout_property->fPropertyValue.fAmountDownloaded = _DOWNLOADS_[i].fAmountDownloaded;
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_NAME:
				inout_property->fPropertyValue.fName = OIPF_AllocateString(_DOWNLOADS_[i].fName, slim_strlen(_DOWNLOADS_[i].fName));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_STARTTIME:
				inout_property->fPropertyValue.fStartTime = _DOWNLOADS_[i].fStartTime;
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_TIMEELAPSED:
				inout_property->fPropertyValue.fTimeElapsed = _DOWNLOADS_[i].fTimeElapsed;
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_TIMEREMAINING:
				inout_property->fPropertyValue.fTimeRemaining = _DOWNLOADS_[i].fTimeRemaining;
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_TRANSFERTYPE:
				inout_property->fPropertyValue.fTransferType = OIPF_AllocateString(_DOWNLOADS_[i].fTransferType, slim_strlen(_DOWNLOADS_[i].fTransferType));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_ORIGINSITE:
				inout_property->fPropertyValue.fOriginSite = OIPF_AllocateString(_DOWNLOADS_[i].fOriginSite, slim_strlen(_DOWNLOADS_[i].fOriginSite));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_ORIGINSITENAME:
				inout_property->fPropertyValue.fOriginSiteName = OIPF_AllocateString(_DOWNLOADS_[i].fOriginSiteName, slim_strlen(_DOWNLOADS_[i].fOriginSiteName));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_CONTENTID:
				inout_property->fPropertyValue.fContentID = OIPF_AllocateString(_DOWNLOADS_[i].fContentID, slim_strlen(_DOWNLOADS_[i].fContentID));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_CONTENTURL:
				inout_property->fPropertyValue.fContentURL = OIPF_AllocateString(_DOWNLOADS_[i].fContentURL, slim_strlen(_DOWNLOADS_[i].fContentURL));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_DESCRIPTION:
				inout_property->fPropertyValue.fDescription = OIPF_AllocateString(_DOWNLOADS_[i].fDescription, slim_strlen(_DOWNLOADS_[i].fDescription));
				found = slim_true;
				break;
			case DOWNLOAD_PROPERTY_ICONURL:
				inout_property->fPropertyValue.fIconURL = OIPF_AllocateString(_DOWNLOADS_[i].fIconURL, slim_strlen(_DOWNLOADS_[i].fIconURL));
				found = slim_true;
				break;
			default:
				SLIM_DP(("OIPFDownload_GetPropertyForIDPeer %d value not handled", inout_property->fPropertyType));
				break;
			}
		}
	}
	if (found)
		return SLIM_E_OK;

    #endif
	return SLIM_E_GENERIC;

}

slim_int OIPFDownload_GetDrmControlInformationForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_downloadid, slim_int in_index, TOIPFDRMControlInfo *out_drmControlInfo) {
	return SLIM_E_GENERIC;
}
#endif /*SLIM_CONFIG_USE_HBBTV*/
