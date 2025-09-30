#ifndef _OIPFPEER_CHANNEL_H_
#define _OIPFPEER_CHANNEL_H_

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/slim.h>
#include <libwww/dom/slim_dom_ext_private.h>
#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef __cplusplus
extern "C"
{
#endif

/*!
	\addtogroup videoBroadcast
	@{
*/


/*! 
Retrieves the number of channels available on the platform.
This is called before multiple calls to \ref OIPFChannelList_GetCcIDByIndexPeer.

\param in_ctx the global user-specified context object\param in_instance pointer to the instance of the oipf object - video broadcast in this case - whose list of channels is to be retrieved
\return number of channels or SLIM_E_GENERIC if not available
*/
slim_int OIPFChannelList_GetNumChannelsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
Asks the platform to return a channel ID for an index. The channel ID is equivalent to the ccid field defined in 7.13.11.2 of [OIPF].
This function is called to list the channels available on the platform after calling \ref OIPFChannelList_GetNumChannelsPeer.
The index ranges from 0 to the value returned by \ref OIPFChannelList_GetNumChannelsPeer minus 1.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - whose list of channels is to be retrieved
\param in_channelIndex index into the array of channels on the platform side (see \ref OIPFChannelList_GetNumChannelsPeer), 
ranging from 0 to the value returned by \ref OIPFChannelList_GetNumChannelsPeer minus 1
\param out_ccid pointer to an OIPFString is used here as out parameter, OIPFString needs to be allocated through \ref OIPF_AllocateString, then assigned to *out_ccid

\return SLIM_E_OK, when ccId for channel could be retrieved, SLIM_E_GENERIC on error
*/
slim_int OIPFChannelList_GetCcIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_channelIndex, OIPFString* out_ccid);

/*!
Asks the platform to fill in property information on the channel specified by the parameter channel index.
The channel structure is zero initialized, platform only needs to fill relevant values.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_ccid channel ID as returned by \ref OIPFChannelList_GetCcIDByIndexPeer
\param inout_property pointer to a \ref TOIPFChannelProperty that is to be filled, fPropertyType indicates which property value is requested, 
	prepare OIPFString members with \ref OIPF_AllocateString

\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFChannel_GetPropertyForCCIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid, TOIPFChannelProperty *inout_property);


/*!
Equivalent for getChannel() of 7.13.10.2 of [OIPF],
i.e. the HbbTV application specifies a ccId that is to be validated against the platform. If the channel ccid can be used
and is available on the platform, this function should return slim_true.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_ccid a channel unique identifier as used for the ccid of the Channel object as defined by [OIPF]

\return slim_true if ccid is available and usable, slim_false otherwise
*/
slim_bool OIPFChannelList_IsValidChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_ccid);

/*!
Equivalent for getChannelByTriplet() of 7.13.10.2 of [OIPF],
this function converts a channel specified by onid, tsid and sid into a ccid that can be used for referencing this channel and
can be used as the ccid property of a Channel object.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_onid original network ID of the channel to be mapped to a ccid
\param in_tsid transport stream ID of the channel to be mapped to a ccid (optional if onid and sid are given)
\param in_sid service ID of the channel to be mapped to a ccid
\param out_ccid a ccid as OIPFString allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFChannelList_GetCcIDByTripletPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_onid, slim_int in_tsid, slim_int in_sid, OIPFString* out_ccid);

/*!
@}
*/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*SLIM_CONFIG_USE_HBBTV*/

#endif /* _OIPFPEER_CHANNEL_H_ */
