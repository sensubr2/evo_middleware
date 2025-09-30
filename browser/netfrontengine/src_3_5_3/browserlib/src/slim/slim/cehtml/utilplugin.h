/*
	utilplugin.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_UTIL_UTILPLUGIN_H
#define SLIM_UTIL_UTILPLUGIN_H

#ifdef SLIM_CONFIG_USE_HBBTV

SLIM_BEGIN_C_LINKAGE

SLIM_API TString NFPlugin_MakeCallBackString(TString in_function_str);
SLIM_API TString NFPlugin_MakeCallBackStringWithObjectName(slim_char *in_object_id, slim_char *in_callback_name);


/*!
UGH, TEMPORARY, implementations in slim_npp_cehtml_av.c and slim_dom_avstream.c need to be adjusted to not use this struct anymore,
instead rely on OIPFAVControl_GetPropertyForAVComponentIDPeer and OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer
AV component information as defined in 7.13.4.2 of [OIPF]
*/
#include <slim/hbbtv/oipfpeer.h>
typedef struct TOIPFAVComponentInfo_ {
	OIPFComponentTypeEnum fType; /*!< component type, one of \ref OIPFComponentTypeEnum */
	slim_int fAudioChannels; /*!< component audio channels */	
	OIPFString fEncoding; /*!< component encoding*/
	slim_bool fEncrypted; /*!< component encrypted or not*/
	slim_double fAspectRatio; /*!< component aspect ratio*/
	OIPFString fLanguage; /*!< component language*/
	slim_bool fAudioDescription; /*!< is there audio description in the component */
	slim_bool fHearingImpaired;	/*!< is hearing impaired?*/
} TOIPFAVComponentInfo;

SLIM_END_C_LINKAGE
#endif /*SLIM_CONFIG_USE_HBBTV*/

#endif /* SLIM_UTIL_UTILPLUGIN_H */
