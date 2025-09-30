/*
	slim_token_dom822m0.c
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#include <slim/libcore.h>
#ifdef SLIM_CONFIG_LOOM
#include <sii/base.h>
#include <slim/private/jsglue/wchar_token.h>
#endif /* SLIM_CONFIG_LOOM */
#include <slim/private/www/dombind.h>
#include <slim/private/token/dom822m.h>

#include <slim/private/www/dombind.h>
#include <slim/private/token/domc.h>
#ifdef SLIM_CONFIG_DOM
SLIM_ROM TDOM822IFInfo gSlim_DOM822IFInfo[] = {
    {-1, -1, {0x00000001}},	/* Programme */
    {-1, -1, {0x00000002}},	/* ProgrammeCollection */
    {-1, -1, {0x00000004}},	/* Channel */
    {-1, -1, {0x00000008}},	/* ChannelList */
    {-1, -1, {0x00000010}},	/* ChannelConfig */
    {-1, -1, {0x00000020}},	/* ParentalRating */
    {-1, -1, {0x00000040}},	/* ParentalRatingCollection */
    {-1, -1, {0x00000080}},	/* ParentalRatingScheme */
    {-1, -1, {0x00000100}},	/* ParentalRatingSchemeCollection */
    {-1, -1, {0x00000200}},	/* Query */
    {-1, -1, {0x00000400}},	/* SearchResults */
    {-1, -1, {0x00000800}},	/* MetadataSearch */
    {-1, -1, {0x00001000}},	/* SearchManager */
    {-1, -1, {0x00002000}},	/* Download */
    {-1, -1, {0x00004000}},	/* DownloadCollection */
    {-1, -1, {0x00008000}},	/* Application */
    {-1, -1, {0x00010000}},	/* ApplicationPrivateData */
    {-1, -1, {0x00020000}},	/* KeySet */
    {-1, -1, {0x00040000}},	/* Keyset */
    {-1, -1, {0x00080000}},	/* Configuration */
    {-1, -1, {0x00100000}},	/* DiscInfo */
    {-1, -1, {0x00200000}},	/* DRMControlInformation */
    {-1, -1, {0x00400000}},	/* DRMControlInfoCollection */
    {-1, -1, {0x00800000}},	/* AVComponent */
    {-1, -1, {0x01000000}},	/* AVComponentArray */
    {-1, -1, {0x02000000}},	/* OipfObjectFactory */
    {-1, -1, {0x04000000}},	/* KeyEvent */
    {-1, SLIM_DOM0_IF_Event, {0x08000000}},	/* MetadataSearchEvent */
    {-1, SLIM_DOM0_IF_Event, {0x10000000}},	/* MetadataUpdateEvent */
};
slim_bool TDOM822MethodAttrInfo_CheckIF(slim_int* in_flags, slim_int in_iftype)
{
   return (in_flags[in_iftype>>5] & (1 << (in_iftype & 0x1f)));
}
#endif /* SLIM_CONFIG_DOM */

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
SLIM_ROM sii_wchar cSlim_TokenName_DOM822M[] = {
	 97, 98,111,114,116,  0, 97, 99,116,105,118, 97,116,101,  0, 97,
	100,100, 67,104, 97,110,110,101,108, 67,111,110,115,116,114, 97,
	105,110,116,  0, 97,100,100, 67,117,114,114,101,110,116, 82, 97,
	116,105,110,103, 67,111,110,115,116,114, 97,105,110,116,  0, 97,
	100,100, 82, 97,116,105,110,103, 67,111,110,115,116,114, 97,105,
	110,116,  0, 97,110,100,  0, 99,114,101, 97,116,101, 65,112,112,
	108,105, 99, 97,116,105,111,110,  0, 99,114,101, 97,116,101, 65,
	112,112,108,105, 99, 97,116,105,111,110, 77, 97,110, 97,103,101,
	114, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 67, 97,
	112, 97, 98,105,108,105,116,105,101,115, 79, 98,106,101, 99,116,
	  0, 99,114,101, 97,116,101, 67,111,110,102,105,103,117,114, 97,
	116,105,111,110, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,
	101, 68,111,119,110,108,111, 97,100, 77, 97,110, 97,103,101,114,
	 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 68,111,119,
	110,108,111, 97,100, 84,114,105,103,103,101,114, 79, 98,106,101,
	 99,116,  0, 99,114,101, 97,116,101, 68,114,109, 65,103,101,110,
	116, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 80, 97,
	114,101,110,116, 97,108, 67,111,110,116,114,111,108, 77, 97,110,
	 97,103,101,114, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,
	101, 81,117,101,114,121,  0, 99,114,101, 97,116,101, 83,101, 97,
	114, 99,104,  0, 99,114,101, 97,116,101, 83,101, 97,114, 99,104,
	 77, 97,110, 97,103,101,114, 79, 98,106,101, 99,116,  0, 99,114,
	101, 97,116,101, 86,105,100,101,111, 66,114,111, 97,100, 99, 97,
	115,116, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 86,
	105,100,101,111, 77,112,101,103, 79, 98,106,101, 99,116,  0,100,
	101, 97, 99,116,105,118, 97,116,101,  0,100,101,115,116,114,111,
	121, 65,112,112,108,105, 99, 97,116,105,111,110,  0,102,105,110,
	100, 80,114,111,103,114, 97,109,109,101,115, 70,114,111,109, 83,
	116,114,101, 97,109,  0,103,101,116, 67,104, 97,110,110,101,108,
	  0,103,101,116, 67,104, 97,110,110,101,108, 66,121, 84,114,105,
	112,108,101,116,  0,103,101,116, 67,104, 97,110,110,101,108, 67,
	111,110,102,105,103,  0,103,101,116, 70,114,101,101, 77,101,109,
	  0,103,101,116, 80, 97,114,101,110,116, 97,108, 82, 97,116,105,
	110,103, 83, 99,104,101,109,101,  0,103,101,116, 82,101,115,117,
	108,116,115,  0,103,101,116, 84,101,120,116,  0,104,105,100,101,
	  0,105, 99,111,110, 85,114,105,  0,105,110,100,101,120, 79,102,
	  0,105,115, 79, 98,106,101, 99,116, 83,117,112,112,111,114,116,
	101,100,  0,105,116,101,109,  0,110,111,116,  0,111,114,  0,111,
	114,100,101,114, 66,121,  0,115,101,116, 84,101,120,116,  0,115,
	101,116, 86, 97,108,117,101,  0,115,104,111,119,  0,116,111, 83,
	116,114,105,110,103,  0,117,112,100, 97,116,101,  0,118, 97,108,
	117,101, 79,102,  0,
};

#endif /* SLIM_CONFIG_LOOM */
#ifdef SLIM_CONFIG_LOOM
SLIM_ROM slim_char cSlim_OriginalTokenName_DOM822M[] = {
#else /* start !SLIM_CONFIG_LOOM */
SLIM_ROM slim_char cSlim_TokenName_DOM822M[] = {
#endif /* end !SLIM_CONFIG_LOOM */ 
	 97, 98,111,114,116,  0, 97, 99,116,105,118, 97,116,101,  0, 97,
	100,100, 67,104, 97,110,110,101,108, 67,111,110,115,116,114, 97,
	105,110,116,  0, 97,100,100, 67,117,114,114,101,110,116, 82, 97,
	116,105,110,103, 67,111,110,115,116,114, 97,105,110,116,  0, 97,
	100,100, 82, 97,116,105,110,103, 67,111,110,115,116,114, 97,105,
	110,116,  0, 97,110,100,  0, 99,114,101, 97,116,101, 65,112,112,
	108,105, 99, 97,116,105,111,110,  0, 99,114,101, 97,116,101, 65,
	112,112,108,105, 99, 97,116,105,111,110, 77, 97,110, 97,103,101,
	114, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 67, 97,
	112, 97, 98,105,108,105,116,105,101,115, 79, 98,106,101, 99,116,
	  0, 99,114,101, 97,116,101, 67,111,110,102,105,103,117,114, 97,
	116,105,111,110, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,
	101, 68,111,119,110,108,111, 97,100, 77, 97,110, 97,103,101,114,
	 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 68,111,119,
	110,108,111, 97,100, 84,114,105,103,103,101,114, 79, 98,106,101,
	 99,116,  0, 99,114,101, 97,116,101, 68,114,109, 65,103,101,110,
	116, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 80, 97,
	114,101,110,116, 97,108, 67,111,110,116,114,111,108, 77, 97,110,
	 97,103,101,114, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,
	101, 81,117,101,114,121,  0, 99,114,101, 97,116,101, 83,101, 97,
	114, 99,104,  0, 99,114,101, 97,116,101, 83,101, 97,114, 99,104,
	 77, 97,110, 97,103,101,114, 79, 98,106,101, 99,116,  0, 99,114,
	101, 97,116,101, 86,105,100,101,111, 66,114,111, 97,100, 99, 97,
	115,116, 79, 98,106,101, 99,116,  0, 99,114,101, 97,116,101, 86,
	105,100,101,111, 77,112,101,103, 79, 98,106,101, 99,116,  0,100,
	101, 97, 99,116,105,118, 97,116,101,  0,100,101,115,116,114,111,
	121, 65,112,112,108,105, 99, 97,116,105,111,110,  0,102,105,110,
	100, 80,114,111,103,114, 97,109,109,101,115, 70,114,111,109, 83,
	116,114,101, 97,109,  0,103,101,116, 67,104, 97,110,110,101,108,
	  0,103,101,116, 67,104, 97,110,110,101,108, 66,121, 84,114,105,
	112,108,101,116,  0,103,101,116, 67,104, 97,110,110,101,108, 67,
	111,110,102,105,103,  0,103,101,116, 70,114,101,101, 77,101,109,
	  0,103,101,116, 80, 97,114,101,110,116, 97,108, 82, 97,116,105,
	110,103, 83, 99,104,101,109,101,  0,103,101,116, 82,101,115,117,
	108,116,115,  0,103,101,116, 84,101,120,116,  0,104,105,100,101,
	  0,105, 99,111,110, 85,114,105,  0,105,110,100,101,120, 79,102,
	  0,105,115, 79, 98,106,101, 99,116, 83,117,112,112,111,114,116,
	101,100,  0,105,116,101,109,  0,110,111,116,  0,111,114,  0,111,
	114,100,101,114, 66,121,  0,115,101,116, 84,101,120,116,  0,115,
	101,116, 86, 97,108,117,101,  0,115,104,111,119,  0,116,111, 83,
	116,114,105,110,103,  0,117,112,100, 97,116,101,  0,118, 97,108,
	117,101, 79,102,  0,
};

SLIM_ROM TDOM822MethodInfo cSlim_Token_DOM822M[] = {
{ { SLIM_TKOFF_DOM822M_abort, 22570, SLIM_TKID_DOM822M_iconUri, SLIM_TKID_DOM822M_abort, SLIM_TKLEN_DOM822M_abort },
	0, {0x00000400} /* SearchResults */ },
{ { SLIM_TKOFF_DOM822M_activate, 11534, SLIM_TKID_DOM822M_createDrmAgentObject, SLIM_TKID_DOM822M_activate, SLIM_TKLEN_DOM822M_activate },
	0, {0x00008000} /* Application */ },
{ { SLIM_TKOFF_DOM822M_addChannelConstraint, 47411, SLIM_TKID_DOM822M_deactivate, SLIM_TKID_DOM822M_addChannelConstraint, SLIM_TKLEN_DOM822M_addChannelConstraint },
	1, {0x00000800} /* MetadataSearch, MetadataSearch */ },
{ { SLIM_TKOFF_DOM822M_addCurrentRatingConstraint, 65381, SLIM_TKID_DOM822M_update, SLIM_TKID_DOM822M_addCurrentRatingConstraint, SLIM_TKLEN_DOM822M_addCurrentRatingConstraint },
	0, {0x00000800} /* MetadataSearch */ },
{ { SLIM_TKOFF_DOM822M_addRatingConstraint, 3690, SLIM_TKID_DOM822M_createCapabilitiesObject, SLIM_TKID_DOM822M_addRatingConstraint, SLIM_TKLEN_DOM822M_addRatingConstraint },
	2, {0x00000800} /* MetadataSearch */ },
{ { SLIM_TKOFF_DOM822M_and, 55170, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_and, SLIM_TKLEN_DOM822M_and },
	1, {0x00000200} /* Query */ },
{ { SLIM_TKOFF_DOM822M_createApplication, 33217, SLIM_TKID_DOM822M_item, SLIM_TKID_DOM822M_createApplication, SLIM_TKLEN_DOM822M_createApplication },
	2, {0x00008000} /* Application */ },
{ { SLIM_TKOFF_DOM822M_createApplicationManagerObject, 11789, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_createApplicationManagerObject, SLIM_TKLEN_DOM822M_createApplicationManagerObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createCapabilitiesObject, 2618, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_createCapabilitiesObject, SLIM_TKLEN_DOM822M_createCapabilitiesObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createConfigurationObject, 24638, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_createConfigurationObject, SLIM_TKLEN_DOM822M_createConfigurationObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createDownloadManagerObject, 62740, SLIM_TKID_DOM822M_createSearch, SLIM_TKID_DOM822M_createDownloadManagerObject, SLIM_TKLEN_DOM822M_createDownloadManagerObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createDownloadTriggerObject, 62859, SLIM_TKID_DOM822M_toString, SLIM_TKID_DOM822M_createDownloadTriggerObject, SLIM_TKLEN_DOM822M_createDownloadTriggerObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createDrmAgentObject, 56218, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_createDrmAgentObject, SLIM_TKLEN_DOM822M_createDrmAgentObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createParentalControlManagerObject, 45502, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_createParentalControlManagerObject, SLIM_TKLEN_DOM822M_createParentalControlManagerObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createQuery, 8870, SLIM_TKID_DOM822M_createSearchManagerObject, SLIM_TKID_DOM822M_createQuery, SLIM_TKLEN_DOM822M_createQuery },
	3, {0x00000800} /* MetadataSearch */ },
{ { SLIM_TKOFF_DOM822M_createSearch, 59858, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_createSearch, SLIM_TKLEN_DOM822M_createSearch },
	1, {0x00001000} /* SearchManager */ },
{ { SLIM_TKOFF_DOM822M_createSearchManagerObject, 50037, SLIM_TKID_DOM822M_getChannel, SLIM_TKID_DOM822M_createSearchManagerObject, SLIM_TKLEN_DOM822M_createSearchManagerObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createVideoBroadcastObject, 27255, SLIM_TKID_DOM822M_getChannelByTriplet, SLIM_TKID_DOM822M_createVideoBroadcastObject, SLIM_TKLEN_DOM822M_createVideoBroadcastObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_createVideoMpegObject, 34220, SLIM_TKID_DOM822M_destroyApplication, SLIM_TKID_DOM822M_createVideoMpegObject, SLIM_TKLEN_DOM822M_createVideoMpegObject },
	0, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_deactivate, 40892, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_deactivate, SLIM_TKLEN_DOM822M_deactivate },
	0, {0x00008000} /* Application */ },
{ { SLIM_TKOFF_DOM822M_destroyApplication, 60749, SLIM_TKID_DOM822M_getText, SLIM_TKID_DOM822M_destroyApplication, SLIM_TKLEN_DOM822M_destroyApplication },
	0, {0x00008000} /* Application */ },
{ { SLIM_TKOFF_DOM822M_findProgrammesFromStream, 42314, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_findProgrammesFromStream, SLIM_TKLEN_DOM822M_findProgrammesFromStream },
	3, {0x00000800} /* MetadataSearch */ },
{ { SLIM_TKOFF_DOM822M_getChannel, 13204, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_getChannel, SLIM_TKLEN_DOM822M_getChannel },
	1, {0x00000008} /* ChannelList */ },
{ { SLIM_TKOFF_DOM822M_getChannelByTriplet, 46049, SLIM_TKID_DOM822M_or, SLIM_TKID_DOM822M_getChannelByTriplet, SLIM_TKLEN_DOM822M_getChannelByTriplet },
	3, {0x00000008} /* ChannelList */ },
{ { SLIM_TKOFF_DOM822M_getChannelConfig, 24645, SLIM_TKID_DOM822M_getFreeMem, SLIM_TKID_DOM822M_getChannelConfig, SLIM_TKLEN_DOM822M_getChannelConfig },
	0, {0x00001000} /* SearchManager */ },
{ { SLIM_TKOFF_DOM822M_getFreeMem, 49616, SLIM_TKID_DOM822M_not, SLIM_TKID_DOM822M_getFreeMem, SLIM_TKLEN_DOM822M_getFreeMem },
	0, {0x00010000} /* ApplicationPrivateData */ },
{ { SLIM_TKOFF_DOM822M_getParentalRatingScheme, 10861, SLIM_TKID_DOM822M_valueOf, SLIM_TKID_DOM822M_getParentalRatingScheme, SLIM_TKLEN_DOM822M_getParentalRatingScheme },
	1, {0x00000100} /* ParentalRatingSchemeCollection */ },
{ { SLIM_TKOFF_DOM822M_getResults, 1504, SLIM_TKID_DOM822M_isObjectSupported, SLIM_TKID_DOM822M_getResults, SLIM_TKLEN_DOM822M_getResults },
	2, {0x00000400} /* SearchResults */ },
{ { SLIM_TKOFF_DOM822M_getText, 19533, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_getText, SLIM_TKLEN_DOM822M_getText },
	1, {0x00080000} /* Configuration */ },
{ { SLIM_TKOFF_DOM822M_hide, 30041, SLIM_TKID_DOM822M_setValue, SLIM_TKID_DOM822M_hide, SLIM_TKLEN_DOM822M_hide },
	0, {0x00008000} /* Application */ },
{ { SLIM_TKOFF_DOM822M_iconUri, 55840, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_iconUri, SLIM_TKLEN_DOM822M_iconUri },
	1, {0x00000080} /* ParentalRatingScheme */ },
{ { SLIM_TKOFF_DOM822M_indexOf, 13357, SLIM_TKID_DOM822M_setText, SLIM_TKID_DOM822M_indexOf, SLIM_TKLEN_DOM822M_indexOf },
	1, {0x00000080} /* ParentalRatingScheme */ },
{ { SLIM_TKOFF_DOM822M_isObjectSupported, 18780, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_isObjectSupported, SLIM_TKLEN_DOM822M_isObjectSupported },
	1, {0x02000000} /* OipfObjectFactory */ },
{ { SLIM_TKOFF_DOM822M_item, 65434, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_item, SLIM_TKLEN_DOM822M_item },
	1, {0x014045ca} /* ProgrammeCollection, ChannelList, ParentalRatingCollection, ParentalRatingScheme, ParentalRatingSchemeCollection, SearchResults, DownloadCollection, DRMControlInfoCollection, AVComponentArray */ },
{ { SLIM_TKOFF_DOM822M_not, 56043, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_not, SLIM_TKLEN_DOM822M_not },
	0, {0x00000200} /* Query */ },
{ { SLIM_TKOFF_DOM822M_or, 43552, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_or, SLIM_TKLEN_DOM822M_or },
	1, {0x00000200} /* Query */ },
{ { SLIM_TKOFF_DOM822M_orderBy, 42573, SLIM_TKID_DOM822M_show, SLIM_TKID_DOM822M_orderBy, SLIM_TKLEN_DOM822M_orderBy },
	2, {0x00000800} /* MetadataSearch */ },
{ { SLIM_TKOFF_DOM822M_setText, 20450, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_setText, SLIM_TKLEN_DOM822M_setText },
	2, {0x00080000} /* Configuration */ },
{ { SLIM_TKOFF_DOM822M_setValue, 17113, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_setValue, SLIM_TKLEN_DOM822M_setValue },
	2, {0x00060000} /* KeySet, Keyset */ },
{ { SLIM_TKOFF_DOM822M_show, 5005, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_show, SLIM_TKLEN_DOM822M_show },
	0, {0x00008000} /* Application */ },
{ { SLIM_TKOFF_DOM822M_toString, 54543, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_toString, SLIM_TKLEN_DOM822M_toString },
	0, {0x1fffffff} /* Programme, ProgrammeCollection, Channel, ChannelList, ChannelConfig, ParentalRating, ParentalRatingCollection, ParentalRatingScheme, ParentalRatingSchemeCollection, Query, SearchResults, MetadataSearch, SearchManager, Download, DownloadCollection, Application, ApplicationPrivateData, KeySet, Keyset, Configuration, DiscInfo, DRMControlInformation, DRMControlInfoCollection, AVComponent, AVComponentArray, OipfObjectFactory, KeyEvent, MetadataSearchEvent, MetadataUpdateEvent */ },
{ { SLIM_TKOFF_DOM822M_update, 65249, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_update, SLIM_TKLEN_DOM822M_update },
	0, {0x00000400} /* SearchResults */ },
{ { SLIM_TKOFF_DOM822M_valueOf, 39912, SLIM_TOKEN_NONEXT, SLIM_TKID_DOM822M_valueOf, SLIM_TKLEN_DOM822M_valueOf },
	0, {0x1fffffff} /* Programme, ProgrammeCollection, Channel, ChannelList, ChannelConfig, ParentalRating, ParentalRatingCollection, ParentalRatingScheme, ParentalRatingSchemeCollection, Query, SearchResults, MetadataSearch, SearchManager, Download, DownloadCollection, Application, ApplicationPrivateData, KeySet, Keyset, Configuration, DiscInfo, DRMControlInformation, DRMControlInfoCollection, AVComponent, AVComponentArray, OipfObjectFactory, KeyEvent, MetadataSearchEvent, MetadataUpdateEvent */ },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DOM822M[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_createQuery,
	SLIM_TKID_DOM822M_addRatingConstraint,
	SLIM_TKID_DOM822M_getParentalRatingScheme,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_addCurrentRatingConstraint,
	SLIM_TKID_DOM822M_findProgrammesFromStream,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_createConfigurationObject,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_createVideoMpegObject,
	SLIM_TKID_DOM822M_indexOf,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_activate,
	SLIM_TKID_DOM822M_createVideoBroadcastObject,
	SLIM_TKID_DOM822M_createApplicationManagerObject,
	SLIM_TKID_DOM822M_createDownloadManagerObject,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_createApplication,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_createParentalControlManagerObject,
	SLIM_TKID_DOM822M_getResults,
	SLIM_TKID_DOM822M_abort,
	SLIM_TKID_DOM822M_hide,
	SLIM_TKID_DOM822M_addChannelConstraint,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_DOM822M_getChannelConfig,
	SLIM_TKID_DOM822M_createDownloadTriggerObject,
	SLIM_TKID_DOM822M_orderBy,
	SLIM_TKID_DOM822M_and,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DOM822M = {
	sizeof(TDOM822MethodInfo), 37, 0
};

#ifdef SLIM_CONFIG_LOOM
TDOM822MethodInfo *
DOM822MethodInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFind_UC_SS((TTokenDict *)&cSlim_TokenDict_DOM822M,
		(sii_wchar *)cSlim_TokenName_DOM822M, (slim_byte *)cSlim_Token_DOM822M,
		(slim_short *)cSlim_TokenHashTable_DOM822M, in_s, in_slen);
}

TDOM822MethodInfo *
DOM822MethodInfo_CaseFindAsciiSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM822M,
		(slim_char *)cSlim_OriginalTokenName_DOM822M, (slim_byte *)cSlim_Token_DOM822M,
		(slim_short *)cSlim_TokenHashTable_DOM822M, in_s, in_slen);
}
#else /* start !SLIM_CONFIG_LOOM */
TDOM822MethodInfo *
DOM822MethodInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM822M,
		(slim_char *)cSlim_TokenName_DOM822M, (slim_byte *)cSlim_Token_DOM822M,
		(slim_short *)cSlim_TokenHashTable_DOM822M, in_s, in_slen);
}
#endif /* end !SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */

