/*
	loom_dom822_attr_resolve.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom822bind.h>


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

typedef slim_bool (*TDOM822AttrProc)(TScriptEngine, TDOMBind*, TDOMObj, slim_int, struct TDOM822AttrInfo_ *, TDOMValue*, slim_bool);

SLIM_PRIVATE SLIM_ROM TDOM822AttrProc cSlim_DOM822Attr_Proc[SLIM_TOKEN_DOM822A_TOKENS] =
{
	DOM822_ROAttr_unsignedlong,	/* ALPHA */
	DOM822_ROAttr_unsignedlong,	/* BLUE */
	DOM822_ROAttr_unsignedlong,	/* GREEN */
	DOM822_ROAttr_unsignedlong,	/* ID_ANALOG */
	DOM822_ROAttr_unsignedlong,	/* ID_ATSC_T */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_C */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_C2 */
	DOM822_ROAttr_unsignedshort,	/* ID_DVB_EVENT */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_S */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_S2 */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_SI_DIRECT */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_T */
	DOM822_ROAttr_unsignedlong,	/* ID_DVB_T2 */
	DOM822_ROAttr_unsignedlong,	/* ID_IPTV_SDS */
	DOM822_ROAttr_unsignedlong,	/* ID_IPTV_URI */
	DOM822_ROAttr_unsignedlong,	/* ID_ISDB_C */
	DOM822_ROAttr_unsignedlong,	/* ID_ISDB_S */
	DOM822_ROAttr_unsignedlong,	/* ID_ISDB_T */
	DOM822_ROAttr_unsignedshort,	/* ID_TVA_CRID */
	DOM822_ROAttr_unsignedlong,	/* INFO */
	DOM822_ROAttr_unsignedlong,	/* NAVIGATION */
	DOM822_ROAttr_unsignedlong,	/* NUMERIC */
	DOM822_ROAttr_unsignedlong,	/* OTHER */
	DOM822_ROAttr_unsignedlong,	/* RED */
	DOM822_ROAttr_unsignedlong,	/* SCROLL */
	DOM822_ROAttr_unsignedlong,	/* TYPE_OTHER */
	DOM822_ROAttr_unsignedlong,	/* TYPE_RADIO */
	DOM822_ROAttr_unsignedlong,	/* TYPE_TV */
	DOM822_ROAttr_unsignedlong,	/* VCR */
	DOM822_ROAttr_unsignedlong,	/* YELLOW */
	DOM822_ROAttr_long,	/* action */
	DOM822_ROAttr_long,	/* amountDownloaded */
	DOM822_ROAttr_float,	/* aspectRatio */
	DOM822_ROAttr_long,	/* audioChannels */
	DOM822_ROAttr_boolean,	/* audioDescription */
	DOM822_ROAttr_DOMString,	/* ccid */
	DOM822_ROAttr_DOMString,	/* channelID */
	DOM822_ROAttr_SimpleObj,	/* channelList */
	DOM822_ROAttr_long,	/* channelType */
	DOM822_ROAttr_long,	/* comparison */
	DOM822_ROAttr_DOMString,	/* contentID */
	DOM822_ROAttr_DOMString,	/* contentURL */
	DOM822_RWAttr_DOMString,	/* countryId */
	DOM822_ROAttr_SimpleObj,	/* currentChannel */
	DOM822_ROAttr_DOMString,	/* description */
	DOM822_ROAttr_boolean,	/* doNotRecord */
	DOM822_ROAttr_boolean,	/* doNotTimeShift */
	DOM822_ROAttr_DOMString,	/* drmContentID */
	DOM822_ROAttr_SimpleObj,	/* drmControl */
	DOM822_ROAttr_DOMString,	/* drmPrivateData */
	DOM822_ROAttr_DOMString,	/* drmType */
	DOM822_ROAttr_DOMString,	/* dsd */
	DOM822_ROAttr_long,	/* duration */
	DOM822_ROAttr_DOMString,	/* encoding */
	DOM822_ROAttr_boolean,	/* encrypted */
	DOM822_ROAttr_DOMString,	/* field */
	DOM822_ROAttr_long,	/* free */
	DOM822_ROAttr_long,	/* guideDaysAvailable */
	DOM822_ROAttr_boolean,	/* hearingImpaired */
	DOM822_ROAttr_DOMString,	/* iconURL */
	DOM822_ROAttr_DOMString_long,	/* id */
	DOM822_ROAttr_long,	/* info */
	DOM822_ROAttr_boolean,	/* isPINEntryLocked */
	DOM822_ROAttr_SimpleObj,	/* keyset */
	DOM822_ROAttr_long,	/* labels */
	DOM822_ROAttr_DOMString,	/* language */
	DOM822_ROAttr_long_unsignedlong,	/* length */
	DOM822_ROAttr_long,	/* maximumValue */
	DOM822_ROAttr_DOMString,	/* name */
	DOM822_ROAttr_long,	/* nid */
	DOM822_ROAttr_DOMObject,	/* object */
	DOM822_ROAttr_long,	/* offset */
	DOM822_RWAttr_DOMFunction_script,	/* onApplicationLoadError */
	DOM822_RWAttr_DOMFunction_script,	/* onMetadataSearch */
	DOM822_RWAttr_DOMFunction_script,	/* onMetadataUpdate */
	DOM822_ROAttr_long,	/* onid */
	DOM822_ROAttr_DOMString,	/* originSite */
	DOM822_ROAttr_DOMString,	/* originSiteName */
	DOM822_ROAttr_SimpleObj,	/* parentalRating */
	DOM822_ROAttr_SimpleObj,	/* parentalRatings */
	DOM822_RWAttr_DOMString,	/* preferredAudioLanguage */
	DOM822_RWAttr_DOMString,	/* preferredSubtitleLanguage */
	DOM822_ROAttr_DOMString,	/* previewRightsURL */
	DOM822_ROAttr_SimpleObj,	/* private */
	DOM822_ROAttr_SimpleObj,	/* privateData */
	DOM822_RWAttr_SimpleObj,	/* query */
	DOM822_ROAttr_DOMString,	/* region */
	DOM822_ROAttr_long,	/* reserved */
	DOM822_ROAttr_SimpleObj,	/* result */
	DOM822_ROAttr_DOMString,	/* rightsIssuerURL */
	DOM822_ROAttr_DOMString,	/* scheme */
	DOM822_ROAttr_long,	/* searchTarget */
	DOM822_ROAttr_long,	/* sid */
	DOM822_ROAttr_DOMString,	/* silentRightsURL */
	DOM822_ROAttr_Date_long,	/* startTime */
	DOM822_ROAttr_long,	/* state */
	DOM822_ROAttr_SimpleObj,	/* threshold */
	DOM822_ROAttr_long,	/* timeElapsed */
	DOM822_ROAttr_long,	/* timeRemaining */
	DOM822_ROAttr_long,	/* total */
	DOM822_ROAttr_long,	/* totalSize */
	DOM822_ROAttr_DOMString,	/* transferType */
	DOM822_ROAttr_long,	/* tsid */
	DOM822_ROAttr_long,	/* type */
	DOM822_ROAttr_DOMString_long,	/* value */
};

void
TDOMModuleEntry_SetDOM822AttrProcTable(TDOMModuleEntry *self)
{
	self->fAttrProcTable = (TDOMAttrProc *)cSlim_DOM822Attr_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


