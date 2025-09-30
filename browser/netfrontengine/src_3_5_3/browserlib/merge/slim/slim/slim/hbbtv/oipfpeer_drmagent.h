#ifndef _OIPFPEER_DRMAGENT_H_
#define _OIPFPEER_DRMAGENT_H_

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer_types.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup oipfDRMAgent
@{
*/

/*! Sends a message to the DRM Agent

Corresponds to the sendDRMMessage function as defined in 7.6.1.2 of [OIPF]

This function is called when an HbbTV application calls the sendDRMMessage 
on a OIPF DRM agent object that was previously placed on the page.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDrmAgent in this case.
\param in_msgType the msgType, e.g. the mimeType for the Marlin DRM system
\param in_msg the msg to be delivered to the platform's DRM agent.
\param in_DRMSystemID the DRM system id as specified in 7.6.1.2 of [OIPF]
\param out_msgID an OIPF string allocated through \ref OIPF_AllocateString returned by the platform for identifying this new message. 
  This msgId is used in \ref OIPFDRMAgent_GenerateDRMMessageResult for identifying the original message that the response relates to

\return SLIM_E_OK, or SLIM_E_GENERIC if the message could not be sent
*/
slim_int OIPFDRMAgent_SendDRMMessagePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_msgType, slim_char *in_msg, slim_char *in_DRMSystemID, OIPFString* out_msgID);


/*! Sends a content purchase message to the DRM Agent

Corresponds to the sendContentPurchaseMessage function as defined in 8.2.3.2 of [HbbTV].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object, oipfDrmAgent in this case.
\param in_messageNb message number which maps to message_nb in SAS_async_msg() of CI Plus
\param in_messageBytes message bytes encoded in hexadecimal theat map to message_byte() in SAS_async_msg() of CI Plus
\param in_DRMSystemID URN indicating the CASystemID to send the message to,

\return Result of sending the content purchase message, codes as defined in 8.2.3.2 of [HbbTV], one of \ref OIPFDRMCPResultEnum
*/
slim_int OIPFDRMAgent_SendContentPurchaseMessagePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_messageNb, slim_char *in_messageBytes, slim_char *in_DRMSystemID);

/*! @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*SLIM_CONFIG_USE_HBBTV*/
#endif /* _OIPFPEER_DRMAGENT_H_ */
