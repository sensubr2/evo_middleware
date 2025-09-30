/*
	dom822m.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SLIM_TOKEN_DOM822M_H
#define SLIM_TOKEN_DOM822M_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/dom822mid.h>
#ifdef SLIM_CONFIG_LOOM
#include <sii/base.h>
#endif /* SLIM_CONFIG_LOOM */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */

void TDOMModuleEntry_SetDOM822IFNameTable(TDOMModuleEntry *self);
void TDOMModuleEntry_SetDOM822MethodProcTable(TDOMModuleEntry *self);

struct TDOM822IFInfo_ {
    slim_int fNodeType;
    slim_int fBaseIFType;
    slim_int fChildren[1];
};
typedef struct TDOM822IFInfo_ TDOM822IFInfo;
extern SLIM_ROM TDOM822IFInfo gSlim_DOM822IFInfo[];
struct TDOM822MethodInfo_ {
    TToken fBase;	/* must be the first field */
    slim_int fArgs;
    slim_int fFlags[1];
};
typedef struct TDOM822MethodInfo_ TDOM822MethodInfo;
slim_bool TDOM822MethodAttrInfo_CheckIF(slim_int* in_flags, slim_int in_iftype);

#define SLIM_TKOFF_BASE_DOM822M0	(0)
#ifdef SLIM_CONFIG_LOOM
#define SLIM_TKNAM_BASE_DOM822M0	((sii_wchar *)cSlim_TokenName_DOM822M)
#else /* start !SLIM_CONFIG_LOOM */
#define SLIM_TKNAM_BASE_DOM822M0	((slim_char *)cSlim_TokenName_DOM822M)
#endif /* end !SLIM_CONFIG_LOOM */
#define SLIM_TKOFF_DOM822M_abort	(SLIM_TKOFF_BASE_DOM822M0 + 0)
#define SLIM_TKNAM_DOM822M_abort	(SLIM_TKNAM_BASE_DOM822M0 + 0)
#define SLIM_TKLEN_DOM822M_abort	(5)
#define SLIM_TOKEN_DOM822M_abort	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_abort))
#define SLIM_TKOFF_DOM822M_activate	(SLIM_TKOFF_BASE_DOM822M0 + 6)
#define SLIM_TKNAM_DOM822M_activate	(SLIM_TKNAM_BASE_DOM822M0 + 6)
#define SLIM_TKLEN_DOM822M_activate	(8)
#define SLIM_TOKEN_DOM822M_activate	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_activate))
#define SLIM_TKOFF_DOM822M_addChannelConstraint	(SLIM_TKOFF_BASE_DOM822M0 + 15)
#define SLIM_TKNAM_DOM822M_addChannelConstraint	(SLIM_TKNAM_BASE_DOM822M0 + 15)
#define SLIM_TKLEN_DOM822M_addChannelConstraint	(20)
#define SLIM_TOKEN_DOM822M_addChannelConstraint	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_addChannelConstraint))
#define SLIM_TKOFF_DOM822M_addCurrentRatingConstraint	(SLIM_TKOFF_BASE_DOM822M0 + 36)
#define SLIM_TKNAM_DOM822M_addCurrentRatingConstraint	(SLIM_TKNAM_BASE_DOM822M0 + 36)
#define SLIM_TKLEN_DOM822M_addCurrentRatingConstraint	(26)
#define SLIM_TOKEN_DOM822M_addCurrentRatingConstraint	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_addCurrentRatingConstraint))
#define SLIM_TKOFF_DOM822M_addRatingConstraint	(SLIM_TKOFF_BASE_DOM822M0 + 63)
#define SLIM_TKNAM_DOM822M_addRatingConstraint	(SLIM_TKNAM_BASE_DOM822M0 + 63)
#define SLIM_TKLEN_DOM822M_addRatingConstraint	(19)
#define SLIM_TOKEN_DOM822M_addRatingConstraint	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_addRatingConstraint))
#define SLIM_TKOFF_DOM822M_and	(SLIM_TKOFF_BASE_DOM822M0 + 83)
#define SLIM_TKNAM_DOM822M_and	(SLIM_TKNAM_BASE_DOM822M0 + 83)
#define SLIM_TKLEN_DOM822M_and	(3)
#define SLIM_TOKEN_DOM822M_and	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_and))
#define SLIM_TKOFF_DOM822M_createApplication	(SLIM_TKOFF_BASE_DOM822M0 + 87)
#define SLIM_TKNAM_DOM822M_createApplication	(SLIM_TKNAM_BASE_DOM822M0 + 87)
#define SLIM_TKLEN_DOM822M_createApplication	(17)
#define SLIM_TOKEN_DOM822M_createApplication	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createApplication))
#define SLIM_TKOFF_DOM822M_createApplicationManagerObject	(SLIM_TKOFF_BASE_DOM822M0 + 105)
#define SLIM_TKNAM_DOM822M_createApplicationManagerObject	(SLIM_TKNAM_BASE_DOM822M0 + 105)
#define SLIM_TKLEN_DOM822M_createApplicationManagerObject	(30)
#define SLIM_TOKEN_DOM822M_createApplicationManagerObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createApplicationManagerObject))
#define SLIM_TKOFF_DOM822M_createCapabilitiesObject	(SLIM_TKOFF_BASE_DOM822M0 + 136)
#define SLIM_TKNAM_DOM822M_createCapabilitiesObject	(SLIM_TKNAM_BASE_DOM822M0 + 136)
#define SLIM_TKLEN_DOM822M_createCapabilitiesObject	(24)
#define SLIM_TOKEN_DOM822M_createCapabilitiesObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createCapabilitiesObject))
#define SLIM_TKOFF_DOM822M_createConfigurationObject	(SLIM_TKOFF_BASE_DOM822M0 + 161)
#define SLIM_TKNAM_DOM822M_createConfigurationObject	(SLIM_TKNAM_BASE_DOM822M0 + 161)
#define SLIM_TKLEN_DOM822M_createConfigurationObject	(25)
#define SLIM_TOKEN_DOM822M_createConfigurationObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createConfigurationObject))
#define SLIM_TKOFF_DOM822M_createDownloadManagerObject	(SLIM_TKOFF_BASE_DOM822M0 + 187)
#define SLIM_TKNAM_DOM822M_createDownloadManagerObject	(SLIM_TKNAM_BASE_DOM822M0 + 187)
#define SLIM_TKLEN_DOM822M_createDownloadManagerObject	(27)
#define SLIM_TOKEN_DOM822M_createDownloadManagerObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createDownloadManagerObject))
#define SLIM_TKOFF_DOM822M_createDownloadTriggerObject	(SLIM_TKOFF_BASE_DOM822M0 + 215)
#define SLIM_TKNAM_DOM822M_createDownloadTriggerObject	(SLIM_TKNAM_BASE_DOM822M0 + 215)
#define SLIM_TKLEN_DOM822M_createDownloadTriggerObject	(27)
#define SLIM_TOKEN_DOM822M_createDownloadTriggerObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createDownloadTriggerObject))
#define SLIM_TKOFF_DOM822M_createDrmAgentObject	(SLIM_TKOFF_BASE_DOM822M0 + 243)
#define SLIM_TKNAM_DOM822M_createDrmAgentObject	(SLIM_TKNAM_BASE_DOM822M0 + 243)
#define SLIM_TKLEN_DOM822M_createDrmAgentObject	(20)
#define SLIM_TOKEN_DOM822M_createDrmAgentObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createDrmAgentObject))
#define SLIM_TKOFF_DOM822M_createParentalControlManagerObject	(SLIM_TKOFF_BASE_DOM822M0 + 264)
#define SLIM_TKNAM_DOM822M_createParentalControlManagerObject	(SLIM_TKNAM_BASE_DOM822M0 + 264)
#define SLIM_TKLEN_DOM822M_createParentalControlManagerObject	(34)
#define SLIM_TOKEN_DOM822M_createParentalControlManagerObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createParentalControlManagerObject))
#define SLIM_TKOFF_DOM822M_createQuery	(SLIM_TKOFF_BASE_DOM822M0 + 299)
#define SLIM_TKNAM_DOM822M_createQuery	(SLIM_TKNAM_BASE_DOM822M0 + 299)
#define SLIM_TKLEN_DOM822M_createQuery	(11)
#define SLIM_TOKEN_DOM822M_createQuery	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createQuery))
#define SLIM_TKOFF_DOM822M_createSearch	(SLIM_TKOFF_BASE_DOM822M0 + 311)
#define SLIM_TKNAM_DOM822M_createSearch	(SLIM_TKNAM_BASE_DOM822M0 + 311)
#define SLIM_TKLEN_DOM822M_createSearch	(12)
#define SLIM_TOKEN_DOM822M_createSearch	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createSearch))
#define SLIM_TKOFF_DOM822M_createSearchManagerObject	(SLIM_TKOFF_BASE_DOM822M0 + 324)
#define SLIM_TKNAM_DOM822M_createSearchManagerObject	(SLIM_TKNAM_BASE_DOM822M0 + 324)
#define SLIM_TKLEN_DOM822M_createSearchManagerObject	(25)
#define SLIM_TOKEN_DOM822M_createSearchManagerObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createSearchManagerObject))
#define SLIM_TKOFF_DOM822M_createVideoBroadcastObject	(SLIM_TKOFF_BASE_DOM822M0 + 350)
#define SLIM_TKNAM_DOM822M_createVideoBroadcastObject	(SLIM_TKNAM_BASE_DOM822M0 + 350)
#define SLIM_TKLEN_DOM822M_createVideoBroadcastObject	(26)
#define SLIM_TOKEN_DOM822M_createVideoBroadcastObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createVideoBroadcastObject))
#define SLIM_TKOFF_DOM822M_createVideoMpegObject	(SLIM_TKOFF_BASE_DOM822M0 + 377)
#define SLIM_TKNAM_DOM822M_createVideoMpegObject	(SLIM_TKNAM_BASE_DOM822M0 + 377)
#define SLIM_TKLEN_DOM822M_createVideoMpegObject	(21)
#define SLIM_TOKEN_DOM822M_createVideoMpegObject	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_createVideoMpegObject))
#define SLIM_TKOFF_DOM822M_deactivate	(SLIM_TKOFF_BASE_DOM822M0 + 399)
#define SLIM_TKNAM_DOM822M_deactivate	(SLIM_TKNAM_BASE_DOM822M0 + 399)
#define SLIM_TKLEN_DOM822M_deactivate	(10)
#define SLIM_TOKEN_DOM822M_deactivate	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_deactivate))
#define SLIM_TKOFF_DOM822M_destroyApplication	(SLIM_TKOFF_BASE_DOM822M0 + 410)
#define SLIM_TKNAM_DOM822M_destroyApplication	(SLIM_TKNAM_BASE_DOM822M0 + 410)
#define SLIM_TKLEN_DOM822M_destroyApplication	(18)
#define SLIM_TOKEN_DOM822M_destroyApplication	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_destroyApplication))
#define SLIM_TKOFF_DOM822M_findProgrammesFromStream	(SLIM_TKOFF_BASE_DOM822M0 + 429)
#define SLIM_TKNAM_DOM822M_findProgrammesFromStream	(SLIM_TKNAM_BASE_DOM822M0 + 429)
#define SLIM_TKLEN_DOM822M_findProgrammesFromStream	(24)
#define SLIM_TOKEN_DOM822M_findProgrammesFromStream	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_findProgrammesFromStream))
#define SLIM_TKOFF_DOM822M_getChannel	(SLIM_TKOFF_BASE_DOM822M0 + 454)
#define SLIM_TKNAM_DOM822M_getChannel	(SLIM_TKNAM_BASE_DOM822M0 + 454)
#define SLIM_TKLEN_DOM822M_getChannel	(10)
#define SLIM_TOKEN_DOM822M_getChannel	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getChannel))
#define SLIM_TKOFF_DOM822M_getChannelByTriplet	(SLIM_TKOFF_BASE_DOM822M0 + 465)
#define SLIM_TKNAM_DOM822M_getChannelByTriplet	(SLIM_TKNAM_BASE_DOM822M0 + 465)
#define SLIM_TKLEN_DOM822M_getChannelByTriplet	(19)
#define SLIM_TOKEN_DOM822M_getChannelByTriplet	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getChannelByTriplet))
#define SLIM_TKOFF_DOM822M_getChannelConfig	(SLIM_TKOFF_BASE_DOM822M0 + 485)
#define SLIM_TKNAM_DOM822M_getChannelConfig	(SLIM_TKNAM_BASE_DOM822M0 + 485)
#define SLIM_TKLEN_DOM822M_getChannelConfig	(16)
#define SLIM_TOKEN_DOM822M_getChannelConfig	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getChannelConfig))
#define SLIM_TKOFF_DOM822M_getFreeMem	(SLIM_TKOFF_BASE_DOM822M0 + 502)
#define SLIM_TKNAM_DOM822M_getFreeMem	(SLIM_TKNAM_BASE_DOM822M0 + 502)
#define SLIM_TKLEN_DOM822M_getFreeMem	(10)
#define SLIM_TOKEN_DOM822M_getFreeMem	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getFreeMem))
#define SLIM_TKOFF_DOM822M_getParentalRatingScheme	(SLIM_TKOFF_BASE_DOM822M0 + 513)
#define SLIM_TKNAM_DOM822M_getParentalRatingScheme	(SLIM_TKNAM_BASE_DOM822M0 + 513)
#define SLIM_TKLEN_DOM822M_getParentalRatingScheme	(23)
#define SLIM_TOKEN_DOM822M_getParentalRatingScheme	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getParentalRatingScheme))
#define SLIM_TKOFF_DOM822M_getResults	(SLIM_TKOFF_BASE_DOM822M0 + 537)
#define SLIM_TKNAM_DOM822M_getResults	(SLIM_TKNAM_BASE_DOM822M0 + 537)
#define SLIM_TKLEN_DOM822M_getResults	(10)
#define SLIM_TOKEN_DOM822M_getResults	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getResults))
#define SLIM_TKOFF_DOM822M_getText	(SLIM_TKOFF_BASE_DOM822M0 + 548)
#define SLIM_TKNAM_DOM822M_getText	(SLIM_TKNAM_BASE_DOM822M0 + 548)
#define SLIM_TKLEN_DOM822M_getText	(7)
#define SLIM_TOKEN_DOM822M_getText	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_getText))
#define SLIM_TKOFF_DOM822M_hide	(SLIM_TKOFF_BASE_DOM822M0 + 556)
#define SLIM_TKNAM_DOM822M_hide	(SLIM_TKNAM_BASE_DOM822M0 + 556)
#define SLIM_TKLEN_DOM822M_hide	(4)
#define SLIM_TOKEN_DOM822M_hide	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_hide))
#define SLIM_TKOFF_DOM822M_iconUri	(SLIM_TKOFF_BASE_DOM822M0 + 561)
#define SLIM_TKNAM_DOM822M_iconUri	(SLIM_TKNAM_BASE_DOM822M0 + 561)
#define SLIM_TKLEN_DOM822M_iconUri	(7)
#define SLIM_TOKEN_DOM822M_iconUri	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_iconUri))
#define SLIM_TKOFF_DOM822M_indexOf	(SLIM_TKOFF_BASE_DOM822M0 + 569)
#define SLIM_TKNAM_DOM822M_indexOf	(SLIM_TKNAM_BASE_DOM822M0 + 569)
#define SLIM_TKLEN_DOM822M_indexOf	(7)
#define SLIM_TOKEN_DOM822M_indexOf	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_indexOf))
#define SLIM_TKOFF_DOM822M_isObjectSupported	(SLIM_TKOFF_BASE_DOM822M0 + 577)
#define SLIM_TKNAM_DOM822M_isObjectSupported	(SLIM_TKNAM_BASE_DOM822M0 + 577)
#define SLIM_TKLEN_DOM822M_isObjectSupported	(17)
#define SLIM_TOKEN_DOM822M_isObjectSupported	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_isObjectSupported))
#define SLIM_TKOFF_DOM822M_item	(SLIM_TKOFF_BASE_DOM822M0 + 595)
#define SLIM_TKNAM_DOM822M_item	(SLIM_TKNAM_BASE_DOM822M0 + 595)
#define SLIM_TKLEN_DOM822M_item	(4)
#define SLIM_TOKEN_DOM822M_item	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_item))
#define SLIM_TKOFF_DOM822M_not	(SLIM_TKOFF_BASE_DOM822M0 + 600)
#define SLIM_TKNAM_DOM822M_not	(SLIM_TKNAM_BASE_DOM822M0 + 600)
#define SLIM_TKLEN_DOM822M_not	(3)
#define SLIM_TOKEN_DOM822M_not	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_not))
#define SLIM_TKOFF_DOM822M_or	(SLIM_TKOFF_BASE_DOM822M0 + 604)
#define SLIM_TKNAM_DOM822M_or	(SLIM_TKNAM_BASE_DOM822M0 + 604)
#define SLIM_TKLEN_DOM822M_or	(2)
#define SLIM_TOKEN_DOM822M_or	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_or))
#define SLIM_TKOFF_DOM822M_orderBy	(SLIM_TKOFF_BASE_DOM822M0 + 607)
#define SLIM_TKNAM_DOM822M_orderBy	(SLIM_TKNAM_BASE_DOM822M0 + 607)
#define SLIM_TKLEN_DOM822M_orderBy	(7)
#define SLIM_TOKEN_DOM822M_orderBy	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_orderBy))
#define SLIM_TKOFF_DOM822M_setText	(SLIM_TKOFF_BASE_DOM822M0 + 615)
#define SLIM_TKNAM_DOM822M_setText	(SLIM_TKNAM_BASE_DOM822M0 + 615)
#define SLIM_TKLEN_DOM822M_setText	(7)
#define SLIM_TOKEN_DOM822M_setText	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_setText))
#define SLIM_TKOFF_DOM822M_setValue	(SLIM_TKOFF_BASE_DOM822M0 + 623)
#define SLIM_TKNAM_DOM822M_setValue	(SLIM_TKNAM_BASE_DOM822M0 + 623)
#define SLIM_TKLEN_DOM822M_setValue	(8)
#define SLIM_TOKEN_DOM822M_setValue	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_setValue))
#define SLIM_TKOFF_DOM822M_show	(SLIM_TKOFF_BASE_DOM822M0 + 632)
#define SLIM_TKNAM_DOM822M_show	(SLIM_TKNAM_BASE_DOM822M0 + 632)
#define SLIM_TKLEN_DOM822M_show	(4)
#define SLIM_TOKEN_DOM822M_show	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_show))
#define SLIM_TKOFF_DOM822M_toString	(SLIM_TKOFF_BASE_DOM822M0 + 637)
#define SLIM_TKNAM_DOM822M_toString	(SLIM_TKNAM_BASE_DOM822M0 + 637)
#define SLIM_TKLEN_DOM822M_toString	(8)
#define SLIM_TOKEN_DOM822M_toString	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_toString))
#define SLIM_TKOFF_DOM822M_update	(SLIM_TKOFF_BASE_DOM822M0 + 646)
#define SLIM_TKNAM_DOM822M_update	(SLIM_TKNAM_BASE_DOM822M0 + 646)
#define SLIM_TKLEN_DOM822M_update	(6)
#define SLIM_TOKEN_DOM822M_update	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_update))
#define SLIM_TKOFF_DOM822M_valueOf	(SLIM_TKOFF_BASE_DOM822M0 + 653)
#define SLIM_TKNAM_DOM822M_valueOf	(SLIM_TKNAM_BASE_DOM822M0 + 653)
#define SLIM_TKLEN_DOM822M_valueOf	(7)
#define SLIM_TOKEN_DOM822M_valueOf	(DOM822MethodInfo_GetItem(SLIM_TKID_DOM822M_valueOf))
#define SLIM_TKOFF_BASE_DOM822M1	(SLIM_TKOFF_BASE_DOM822M0 + 661)
#define SLIM_TKNAM_BASE_DOM822M1	(SLIM_TKNAM_BASE_DOM822M0 + SLIM_TKOFF_BASE_DOM822M1)
#define SLIM_TKLEN_TOTAL_DOM822M	SLIM_TKOFF_BASE_DOM822M1

#ifdef SLIM_CONFIG_LOOM
extern SLIM_ROM sii_wchar cSlim_TokenName_DOM822M[SLIM_TKLEN_TOTAL_DOM822M];
extern SLIM_ROM slim_char cSlim_OriginalTokenName_DOM822M[SLIM_TKLEN_TOTAL_DOM822M];

extern SLIM_ROM TDOM822MethodInfo cSlim_Token_DOM822M[SLIM_TOKEN_DOM822M_TOKENS];
#define DOM822MethodInfo_GetItem(id)		((TDOM822MethodInfo *)&cSlim_Token_DOM822M[(id)])
#define DOM822MethodInfo_GetItemName(id)	((sii_wchar *)cSlim_TokenName_DOM822M + ((TToken *)&cSlim_Token_DOM822M[(id)])->fOffset)
#define DOM822MethodInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM822M[(id)])->fLength)
#define DOM822MethodInfo_GetAsciiItemName(id)	((slim_char *)cSlim_OriginalTokenName_DOM822M + ((TToken *)&cSlim_Token_DOM822M[(id)])->fOffset)

TDOM822MethodInfo *DOM822MethodInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen);
TDOM822MethodInfo *DOM822MethodInfo_CaseFindAsciiSS(slim_char *in_s, slim_int in_slen);
#else /* start !SLIM_CONFIG_LOOM */
extern SLIM_ROM slim_char cSlim_TokenName_DOM822M[SLIM_TKLEN_TOTAL_DOM822M];

extern SLIM_ROM TDOM822MethodInfo cSlim_Token_DOM822M[SLIM_TOKEN_DOM822M_TOKENS];
#define DOM822MethodInfo_GetItem(id)		((TDOM822MethodInfo *)&cSlim_Token_DOM822M[(id)])
#define DOM822MethodInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_DOM822M + ((TToken *)&cSlim_Token_DOM822M[(id)])->fOffset)
#define DOM822MethodInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM822M[(id)])->fLength)

TDOM822MethodInfo *DOM822MethodInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif /* end !SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif
