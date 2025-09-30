#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#include <slim/hbbtv/oipfpeer_capability.h>
#include <slim/hbbtv/oipfpeer_types.h>

extern slim_int OIPFCapabilities_HasCapabilityPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_char *in_profileName, slim_bool *out_result);

extern slim_int OIPFCapabilities_GetExtraSDVideoDecodesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes);

extern slim_int OIPFCapabilities_GetExtraHDVideoDecodesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes);

extern slim_int OIPFCapabilities_GetXMLCapabibitiesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, OIPFString *out_xmlCapabilities);

slim_bool HbbTVCapabilities_HasCapabilityCheckPeer(slim_char* in_capability)
{

#if 0
	SLIM_DP(("Peer API call: HbbTVCapabilities_HasCapabilityCheckPeer"));
	if (slim_strcmp(in_capability, SLIM_T(("OITF_SDEU_UIPROF"))) == 0) {
		return slim_true;
	}
	if (slim_strcmp(in_capability, SLIM_T(("OITF_SD60_UIPROF"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("OITF_SDUS_UIPROF"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("OITF_HD_UIPROF"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("OITF_FULL_HD_UIPROF"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+TRICKMODE"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+AVCAD"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DL"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+IPTV_SDS"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+IPTV_URI"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+ANA"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DVB_C"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DVB_T"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DVB_S"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DVB_C2"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DVB_T2"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DVB_S2"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+ISDB_C"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+ISDB_T"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+ISDB_S"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+META_BCG"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+META_EIT"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+META_SI"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+ITV_KEYS"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+CONTROLLED"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+PVR"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+DRM"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+IMS"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+SVG"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+POINTER"))) == 0) {
		return slim_true;
	}

	if (slim_strcmp(in_capability, SLIM_T(("+POLLNOTIF"))) == 0) {
		return slim_true;
	}

#endif

	return slim_false;
}

void HbbTVCapabilities_getCapabilitiesXMLStringPeer(slim_char** out_str)
{

#if 0
	slim_char* funWithXML = SLIM_T("\
<profilelist>\
<parentalcontrol schemes=\"dvb-si urn:mpeg:mpeg7:cs:MPAAParentalRatingCS:2001\">\
true\
</parentalcontrol>\
\
<video_profile type=\"application/vnd.oipf.ContentAccessStreaming+xml\"/>\
<video_profile\
name=\"TS_MPEG2_SD_25_AC3 TS_AVC_HD_25_HEAAC\"\
type=\"video/mpeg\" DRMSystemID=\"urn:dvb:casystemid:19188\"\
transport=\"rtsp-rtp-udp\"\
/>\
<video_profile\
name=\"MP4_MPEG2_SD_25_AC3 MP4_AVC_HD_25_HEAAC\"\
type=\"video/mp4\"\
transport=\"http-get\"\
/>\
<video_profile\
name=\"TS_AVC_HD_25_HEAAC\"\
type=\"application/x-dtcp1\"\
DRMSystemID=\"urn:dvb:casystemid:12348\"\
transport=\"http-get\"\
/>\
<audio_profile name=\"MPEG1_L3\" type=\"audio/mpeg\" transport=\"http-get\"/>\
</profilelist>");
	SLIM_DP(("Peer API call: HbbTVCapabilities_getCapabilitiesXMLStringPeer"));

	*out_str = (slim_char*)slim_memory_alloc(slim_strlen(funWithXML) + 1);
	if (slim_nil == *out_str) {
		return;
	}
	slim_strcpy(*out_str, funWithXML);
#endif

}

void HbbTVCapabilities_freeXMLStringPeer(slim_char* in_xmlstr)
{
#if 0
	SLIM_DP(("Peer API call: HbbTVCapabilities_freeXMLStringPeer"));
	if(in_xmlstr)
	{
		slim_memory_free(in_xmlstr);
	}

#endif
}

slim_int OIPFCapabilities_HasCapabilityPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_char *in_profileName, slim_bool *out_result)
{
    SLIM_DP(("OIPFCapabilities_HasCapabilityPeer: Not implemented"));
    return SLIM_E_GENERIC;
}

slim_int OIPFCapabilities_GetExtraSDVideoDecodesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes)
{
    SLIM_DP(("OIPFCapabilities_GetExtraSDVideoDecodesPeer: Not implemented"));
    return SLIM_E_GENERIC;
}

slim_int OIPFCapabilities_GetExtraHDVideoDecodesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int *out_amountOfDecodes)
{
    SLIM_DP(("OIPFCapabilities_GetExtraHDVideoDecodesPeer: Not implemented"));
    return SLIM_E_GENERIC;
}

slim_int OIPFCapabilities_GetXMLCapabibitiesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, OIPFString *out_xmlCapabilities)
{
    SLIM_DP(("OIPFCapabilities_GetXMLCapabibitiesPeer: Not implemented"));
    return SLIM_E_GENERIC;
}

#endif /*SLIM_CONFIG_USE_HBBTV*/


