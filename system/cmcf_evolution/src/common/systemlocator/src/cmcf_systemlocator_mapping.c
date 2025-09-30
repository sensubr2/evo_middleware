/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

* Project Name  :   Darwin
* Module Name   :   SYSTEMLOCATOR
* Filename      :   locator_mapping.c
* Author        :   P Matthews

*************************************************************************/

#include "systemlocator_internal.h"

#define SIZE_INT32   (4U)
#define SIZE_INT16   (2U)


static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbNetworkContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiNetworkContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2NetworkContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbTransportStreamContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,  SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiTransportStreamContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2TransportStreamContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbServiceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,  SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,          SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiServiceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,         SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2ServiceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,         SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbProgrammeContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,          SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_EVENT_ID,            SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiProgrammeContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,         SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_EVENT_ID,            SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2ProgrammeContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,        SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};


static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbProgrammeInstanceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,  SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,          SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_EVENT_ID,            SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiProgrammeInstanceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,         SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_EVENT_ID,            SIZE_INT16},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2ProgrammeInstanceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,        SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,         SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiProgrammeCollectionContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SERIES_ID,           SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2ProgrammeCollectionContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_GROUP_ID,            SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2ProgrammeCollectionGroupContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,      SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_uriGenericContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_URI,                 1021U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbServiceComponentContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,  SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,          SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,      247U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbCarouselContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,          SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,       SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,       246U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_oigVodAssetContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,         SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_ASSET_ID,            SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localOutputConnectionContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localIPNetworkPortContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,    SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_PORT_ID,            SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_HOST_NAME,          248U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localSoftwareComponentContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,   SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_uriFileContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_FILE,      255U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localCatalogueItemContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ITEM_ID,    SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_SESSION_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_uriDvbContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_DVB_URI,  255U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localSharedRecordContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ITEM_ID,       SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD, 69U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localVirtualFileContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ITEM_ID,      SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE, 69U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localInputConnectionContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_oigPdlVodItemContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiPushVodItemContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2PushVodItemContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};


static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiProgrammeInstanceTrackerContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,        SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsi2ProgrammeInstanceTrackerContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_xsiSeriesContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_SERIES_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_oigPdlClassificationContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_oigPdlRankContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_RANK_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbBdlContentEventContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,  SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,          SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_EVENT_ID,            SIZE_INT16},
                    {SYSTEMLOCATOR_PROPID_I_CONTENT_TYPE_ID,     SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_CONTENT_ID,          SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_dvbPushVodItemContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localVFList[] = {
                    {SYSTEMLOCATOR_PROPID_I_ITEM_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_VFILE_LIST, 69U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_avPresentationContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,      SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaVodAssetContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_CRID_URI, 70U},
                    {SYSTEMLOCATOR_PROPID_S_IMI_URI, 70U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};
static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaProgrammeInstanceContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_CRID_URI, 70U},
                    {SYSTEMLOCATOR_PROPID_S_IMI_URI, 70U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localNetworkDestinationContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_PEER_CONNECTION_MANAGER,  255U},
                    {SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS, 255U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localNetworkSourceContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_S_URI,  255U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_localCDSContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_CDS_ID, 255U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaContentContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_CRID_URI, 70U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaVodProductContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, 70U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaVodProposalContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,  70U},
                    {SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID, 70U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaEntitlementVodAssetContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_ENTITLEMENT_VOD_ASSET_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaContentGroupIdContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, 70U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_tvaVodTrailerContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_MEDIA_URI, 75U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_cmdcServiceContents[] = {
                    {SYSTEMLOCATOR_PROPID_S_CMDC_SERVICE_ID, 127U},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_oigPdlChronologicalContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_RANK_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_headendVodAssetContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CONTENT_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_headendPdlVodItemContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CONTENT_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_headendPdlClassificationContents[] = {
                    {SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID, SIZE_INT32},
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};

/* CQ1296886 */
static const SYSTEMLOCATOR_CONTENTS g_SYSTEMLOCATOR_genericId[] = {
                    {SYSTEMLOCATOR_PROPID_S_GENERIC_ID, (SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID - 1) },/* 1 byte for the header */
                    {SYSTEMLOCATOR_PROP_ID_INVALID, 0U}
};


/* Note - When editing this table, do not change the index of any element, or
   currently serialised locators will not deserialise properly. Add new locators (and
   new versions of existing locators) to the end of the table... */

SYSTEMLOCATOR_MAPPING systemlocator_map_table[] =
{
    { SYSTEMLOCATOR_TYPE_NETWORK,               SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbNetworkContents},
    { SYSTEMLOCATOR_TYPE_NETWORK,               SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiNetworkContents},
    { SYSTEMLOCATOR_TYPE_NETWORK,               SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2NetworkContents},

    { SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM,      SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbTransportStreamContents},
    { SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM,      SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiTransportStreamContents},
    { SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM,      SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2TransportStreamContents},

    { SYSTEMLOCATOR_TYPE_SERVICE,               SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbServiceContents},
    { SYSTEMLOCATOR_TYPE_SERVICE,               SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiServiceContents},
    { SYSTEMLOCATOR_TYPE_SERVICE,               SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2ServiceContents},

    { SYSTEMLOCATOR_TYPE_PROGRAMME,             SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbProgrammeContents},
    { SYSTEMLOCATOR_TYPE_PROGRAMME,             SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiProgrammeContents},
    { SYSTEMLOCATOR_TYPE_PROGRAMME,             SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2ProgrammeContents},

    { SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,    SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbProgrammeInstanceContents },
    { SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,    SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiProgrammeInstanceContents },
    { SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,    SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2ProgrammeInstanceContents },

    { SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,  SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiProgrammeCollectionContents },
    { SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,  SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2ProgrammeCollectionContents },

    { SYSTEMLOCATOR_TYPE_COLLECTION_GROUP,      SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2ProgrammeCollectionGroupContents},

    { SYSTEMLOCATOR_TYPE_URI_RESOURCE,          SYSTEMLOCATOR_PROTOCOL_URI,     1U,  g_SYSTEMLOCATOR_uriGenericContents },

    { SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS,    SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbServiceComponentContents },

    { SYSTEMLOCATOR_TYPE_CAROUSEL_OBJECT,       SYSTEMLOCATOR_PROTOCOL_DVB,     1U,  g_SYSTEMLOCATOR_dvbCarouselContents },

    { SYSTEMLOCATOR_TYPE_VOD_ASSET,             SYSTEMLOCATOR_PROTOCOL_OIG,     1U,  g_SYSTEMLOCATOR_oigVodAssetContents },

    { SYSTEMLOCATOR_TYPE_SOFTWARE_COMPONENT,    SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localSoftwareComponentContents },

    { SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION,     SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localOutputConnectionContents },

    { SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT,       SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localIPNetworkPortContents },

    { SYSTEMLOCATOR_TYPE_FILE,                  SYSTEMLOCATOR_PROTOCOL_URI,     1U,  g_SYSTEMLOCATOR_uriFileContents },

    { SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,        SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localCatalogueItemContents },

    { SYSTEMLOCATOR_TYPE_DVB_SI,                SYSTEMLOCATOR_PROTOCOL_URI,     1U,  g_SYSTEMLOCATOR_uriDvbContents },

    { SYSTEMLOCATOR_TYPE_SHREC,                 SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localSharedRecordContents },
    { SYSTEMLOCATOR_TYPE_VFILE,                 SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localVirtualFileContents },

    { SYSTEMLOCATOR_TYPE_INPUT_CONNECTION,      SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localInputConnectionContents },

    { SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,          SYSTEMLOCATOR_PROTOCOL_OIG,     1U,  g_SYSTEMLOCATOR_oigPdlVodItemContents },

    { SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM,         SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiPushVodItemContents },
    { SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM,         SYSTEMLOCATOR_PROTOCOL_XSI2,    1U,  g_SYSTEMLOCATOR_xsi2PushVodItemContents },


    { SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE_TRACKER, SYSTEMLOCATOR_PROTOCOL_XSI,  1U,  g_SYSTEMLOCATOR_xsiProgrammeInstanceTrackerContents },
    { SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE_TRACKER, SYSTEMLOCATOR_PROTOCOL_XSI2, 1U,  g_SYSTEMLOCATOR_xsi2ProgrammeInstanceTrackerContents },

    { SYSTEMLOCATOR_TYPE_SERIES,                    SYSTEMLOCATOR_PROTOCOL_XSI,     1U,  g_SYSTEMLOCATOR_xsiSeriesContents },

    { SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM,   SYSTEMLOCATOR_PROTOCOL_OIG,     1U,  g_SYSTEMLOCATOR_oigPdlClassificationContents},
    { SYSTEMLOCATOR_TYPE_PDL_RANKING_ITEM,          SYSTEMLOCATOR_PROTOCOL_OIG,     1U,  g_SYSTEMLOCATOR_oigPdlRankContents},

    { SYSTEMLOCATOR_TYPE_BDL_CE_ITEM,           SYSTEMLOCATOR_PROTOCOL_DVB,     1U, g_SYSTEMLOCATOR_dvbBdlContentEventContents },
    { SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM,         SYSTEMLOCATOR_PROTOCOL_DVB,     1U, g_SYSTEMLOCATOR_dvbPushVodItemContents },

    { SYSTEMLOCATOR_TYPE_VFLIST,                    SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U,  g_SYSTEMLOCATOR_localVFList},

    { SYSTEMLOCATOR_TYPE_AV_PRESENTATION,       SYSTEMLOCATOR_PROTOCOL_LOCAL,   1U, g_SYSTEMLOCATOR_avPresentationContents },
    { SYSTEMLOCATOR_TYPE_VOD_ASSET,             SYSTEMLOCATOR_PROTOCOL_TVA,     1U, g_SYSTEMLOCATOR_tvaVodAssetContents },
    { SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,    SYSTEMLOCATOR_PROTOCOL_TVA,     1U, g_SYSTEMLOCATOR_tvaProgrammeInstanceContents },

    { SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION,   SYSTEMLOCATOR_PROTOCOL_LOCAL,     1U, g_SYSTEMLOCATOR_localNetworkDestinationContents },
    { SYSTEMLOCATOR_TYPE_NETWORK_SOURCE,        SYSTEMLOCATOR_PROTOCOL_LOCAL,     1U, g_SYSTEMLOCATOR_localNetworkSourceContents },
    { SYSTEMLOCATOR_TYPE_CDS,                   SYSTEMLOCATOR_PROTOCOL_LOCAL,     1U, g_SYSTEMLOCATOR_localCDSContents},

    { SYSTEMLOCATOR_TYPE_SERVICE,               SYSTEMLOCATOR_PROTOCOL_URI,     1U,  g_SYSTEMLOCATOR_uriGenericContents},
    { SYSTEMLOCATOR_TYPE_VOD_ASSET,             SYSTEMLOCATOR_PROTOCOL_URI,     1U,  g_SYSTEMLOCATOR_uriGenericContents},

    { SYSTEMLOCATOR_TYPE_CONTENT,               SYSTEMLOCATOR_PROTOCOL_TVA,     1U,   g_SYSTEMLOCATOR_tvaContentContents},

    { SYSTEMLOCATOR_TYPE_VOD_PRODUCT,           SYSTEMLOCATOR_PROTOCOL_TVA,     1U, g_SYSTEMLOCATOR_tvaVodProductContents},
    { SYSTEMLOCATOR_TYPE_VOD_PROPOSAL,          SYSTEMLOCATOR_PROTOCOL_TVA,     1U, g_SYSTEMLOCATOR_tvaVodProposalContents},
    { SYSTEMLOCATOR_TYPE_ENTITLEMENT_VOD_ASSET, SYSTEMLOCATOR_PROTOCOL_TVA,     1U, g_SYSTEMLOCATOR_tvaEntitlementVodAssetContents},

    { SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,  SYSTEMLOCATOR_PROTOCOL_TVA,     1U,  g_SYSTEMLOCATOR_tvaContentGroupIdContents},
    { SYSTEMLOCATOR_TYPE_VOD_TRAILER,           SYSTEMLOCATOR_PROTOCOL_TVA,     1U, g_SYSTEMLOCATOR_tvaVodTrailerContents},

    { SYSTEMLOCATOR_TYPE_SERVICE,               SYSTEMLOCATOR_PROTOCOL_CMDC,     1U, g_SYSTEMLOCATOR_cmdcServiceContents},

    { SYSTEMLOCATOR_TYPE_PDL_CHRONOLOGICAL_ITEM,SYSTEMLOCATOR_PROTOCOL_OIG,     1U, g_SYSTEMLOCATOR_oigPdlChronologicalContents},


    { SYSTEMLOCATOR_TYPE_VOD_ASSET,           SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,     1U, g_SYSTEMLOCATOR_headendVodAssetContents},
    { SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,        SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,     1U, g_SYSTEMLOCATOR_headendPdlVodItemContents},
    { SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM, SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,     1U, g_SYSTEMLOCATOR_headendPdlClassificationContents},

/* CQ 1296886 */
    { SYSTEMLOCATOR_TYPE_GENERIC_ID,            SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,     1U, g_SYSTEMLOCATOR_genericId},

    { SYSTEMLOCATOR_TYPE_INVALID,               SYSTEMLOCATOR_PROTOCOL_INVALID, 0U,  NULL }

};



