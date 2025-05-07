#ifndef BOXTYPE_CONFIG_PARAMS_H
#define BOXTYPE_CONFIG_PARAMS_H

#define MAX_AMS_DESC_SIZE  32
#define MIN_AMS_DESC_SIZE  1

#include "x37_client.h"
/* for PscClient::Init(...) */
const int AMS_XCLIENT_MSG_GROUPS =	F_XCLIENT_MSG_GROUP_CATALOG_DELETE |
									F_XCLIENT_MSG_GROUP_CATALOG_RECORD |
									F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER |
									F_XCLIENT_MSG_GROUP_PVR_PLAY;

/* If project included dtune module set "true", otherwise standby events not always recorded after power on (CQ408026). */
const bool	DTUNE_IN_PROJECT = false;

#ifdef MW_MAX_TUNERS
#define AMS_MAX_TUNERS  MW_MAX_TUNERS
#else
#define AMS_MAX_TUNERS  4
#endif

#define LARGEST_RECORD     30
#define MAX_COMPACTORS		3



#endif

