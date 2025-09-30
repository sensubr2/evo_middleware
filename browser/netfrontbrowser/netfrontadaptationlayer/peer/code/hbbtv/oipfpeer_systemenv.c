
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

void OIPFConfiguration_GetLocaleInfoPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFLocaleInfo *out_localeInfo)
{
	SLIM_DP(("Peer API call: OIPFConfiguration_GetLocaleInfoPeer"));
	if (out_localeInfo) {
		out_localeInfo->fCountryId = OIPF_AllocateString(SLIM_T("PeerDummy-CountryID"), 19);
		out_localeInfo->fPreferredAudioLanguage = OIPF_AllocateString(SLIM_T("PeerDummy-PreferredAudioLanguage"), 32);
		out_localeInfo->fPreferredSubtitleLanguage = OIPF_AllocateString(SLIM_T("PeerDummy-fPreferredSubtitleLanguage"), 36);
	}
}

slim_int HbbTVDiscInfo_GetFreePeer()
{
	SLIM_DP(("HbbTVDiscInfo_GetFreePeer"));
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER	
	return (slimMemoryAltTotalMemorySize() - slimMemoryAltTotalAllocatedMemory());
#else
	return 0x1000000;
#endif
}

slim_int HbbTVDiscInfo_GetTotalPeer()
{
	SLIM_DP(("HbbTVDiscInfo_GetTotalPeer"));
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER	
	return slimMemoryAltTotalMemorySize();
#else
	return 0x2000000;
#endif
}

slim_int HbbTVDiscInfo_GetReservedPeer()
{
	SLIM_DP(("HbbTVDiscInfo_GetReservedPeer"));
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER	
	return slimMemoryAltTotalAllocatedMemory();
#else
	return 0x0010000;
#endif
}

/* already defined in sourcecode\browserlib\src\slim\peer\hbbtv_test_peer\hbbtv_test_peer.c
*/
slim_int HbbTVApplicationPrivateData_GetFreeMemPeer()
{
	SLIM_DP(("HbbTVApplicationPrivateData_GetFreeMemPeer"));
#ifdef STB_CONFIG_USE_ALT_MEMORY_COUNTING_PEER	
	return (slimMemoryAltTotalMemorySize() - slimMemoryAltTotalAllocatedMemory());
#else
	return 0;
#endif
}
#endif /*SLIM_CONFIG_USE_HBBTV*/


