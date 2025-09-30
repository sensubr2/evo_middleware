
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

extern slim_int OIPFParentalControlMgr_getNumParentalRatingSchemesPeer(
    TOIPFContext in_ctx, TOIPFInstanceID in_instance);

slim_int OIPFParentalControlMgr_getNumParentalRatingSchemesPeer(
    TOIPFContext in_ctx, TOIPFInstanceID in_instance)
{
    SLIM_DP(("Peer API call: OIPFParentalControlMgr_getNumParentalRatingSchemesPeer"));
    return 0;
}

OIPFParentalControlPINResult OIPFConfiguration_UnlockWithParentalControlPINPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char* in_id, slim_char* in_PcPIN, slim_int in_duration)
{
	SLIM_DP(("Peer API call: OIPFConfiguration_UnlockWithParentalControlPINPeer"));
	return OIPF_PARENTALCONTROL_PINRESULT_CORRECT;
}

slim_bool OIPFConfiguration_GetPINEntryLockedPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance)
{
	SLIM_DP(("Peer API call: OIPFConfiguration_GetPINEntryLockedPeer"));
	return slim_false;
}

slim_bool OIPFConfiguration_GetBlockUnratedPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance)
{
	SLIM_DP(("Peer API call: OIPFConfiguration_GetBlockUnratedPeer"));
	return slim_false;
}
#endif /*SLIM_CONFIG_USE_HBBTV*/ 


