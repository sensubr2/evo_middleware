
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

slim_int OIPFDRMAgent_SendDRMMessagePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_msgType, slim_char *in_msg, slim_char *in_DRMSystemID, OIPFString* out_msgID)
{
	return SLIM_E_GENERIC;
}

slim_int OIPFDRMAgent_SendContentPurchaseMessagePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_messageNb, slim_char *in_messageBytes, slim_char *in_DRMSystemID)
{
	SLIM_DP(("Peer API call: OIPFDRMAgent_SendContentPurchaseMessagePeer"));
	return SLIM_E_GENERIC;
}

#endif /*SLIM_CONFIG_USE_HBBTV*/

