/*
	wv_peer_cehtml.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"

/* NetFront Engine specific headers */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "netfrontdebug.h"

#include <ebl.h>
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#include <slim/app/ce_apppeer.h>

slim_int
ceaExtSetBrowserCapabilityPeer(TCEACapability *in_capability)
{
    NF_ENTRY_DBG(("ceaExtSetBrowserCapabilityPeer"));
    NF_EXIT_DBG(("ceaExtSetBrowserCapabilityPeer"));
    return SLIM_E_OK;
}

slim_int
ceaExtGetUserAgentProfilePeer(slim_char *out_profile, slim_int in_max_length)
{
    NF_ENTRY_DBG(("ceaExtGetUserAgentProfilePeer"));
    NF_EXIT_DBG(("ceaExtGetUserAgentProfilePeer"));
    return SLIM_E_OK;
}

slim_int
ceaExtGetURIPeer(slim_char *out_uri, slim_int in_max_length, slim_int in_type)
{
    NF_ENTRY_DBG(("ceaExtGetURIPeer"));
    NF_EXIT_DBG(("ceaExtGetURIPeer"));
    return SLIM_E_OK;
}


slim_int
ceaExtGetFontInfoPeer(TCEAFont *out_fFont)
{
    NF_ENTRY_DBG(("ceaExtGetFontInfoPeer"));
    NF_EXIT_DBG(("ceaExtGetFontInfoPeer"));
    return SLIM_E_OK;
}

slim_int
ceaExtGetFontInfoSizePeer(slim_int *out_fontsize)
{
    NF_ENTRY_DBG(("ceaExtGetFontInfoSizePeer"));
    NF_EXIT_DBG(("ceaExtGetFontInfoSizePeer"));
    return SLIM_E_OK;
}

slim_int
ceaExtGetVKeyInfoPeer(slim_int *out_vkey)
{
    NF_ENTRY_DBG(("ceaExtGetVKeyInfoPeer"));
    NF_EXIT_DBG(("ceaExtGetVKeyInfoPeer"));
    return SLIM_E_OK;
}

slim_int
ceaExtGetVKeyInfoSizePeer(slim_int *out_vkeysize)
{
    NF_ENTRY_DBG(("ceaExtGetVKeyInfoSizePeer"));
    NF_EXIT_DBG(("ceaExtGetVKeyInfoSizePeer"));
    return SLIM_E_OK;
}

slim_int
ceaExtGetOverlayInfoPeer(slim_bool in_islocal, slim_int *out_type)
{
    NF_ENTRY_DBG(("ceaExtGetOverlayInfoPeer"));
    NF_EXIT_DBG(("ceaExtGetOverlayInfoPeer"));
    return SLIM_E_OK;
}

void
ceaExt3PNPollingNotifyPeer(slim_int in_status)
{
    NF_ENTRY_DBG(("ceaExt3PNPollingNotifyPeer"));
    NF_EXIT_DBG(("ceaExt3PNPollingNotifyPeer"));
}

slim_int
ceaExt3PNMultiCGetInfoPeer(slim_char *out_info, slim_int in_type)
{
    NF_ENTRY_DBG(("ceaExt3PNMultiCGetInfoPeer"));
    NF_EXIT_DBG(("ceaExt3PNMultiCGetInfoPeer"));
    return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

