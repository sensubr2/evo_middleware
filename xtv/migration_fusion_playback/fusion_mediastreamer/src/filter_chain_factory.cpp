/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: The filter types in the chain are determined by
the xcon type. If all filters are new, they will be allocated and constructed
before being chained together. If some of the filters already exist in an
Item (e.g. this chain will splice with an existing chain) only the new
filters will be allocated and constructed, after chaining the new filters
to each other an end filter will be attached to the existing chain, either
to a splicer or tee filter.

\*****************************************************************************/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stdlib.h>

/* project include files */
extern "C"{
#include "ms_xdebug.h"
#include "ms_types.h"
}
#include "filter_chain_factory.hpp"
extern "C"{
#include "config_mgr.h"
}
#include "filter.hpp" /* for declaring memory for filters */
#include "memory_mgr.hpp" /* for declaring memory for filters */

#ifdef ENABLE_DYNAMIC
#include "esp.hpp"
#include "injection_limiter.hpp"
#endif

#if defined (ENABLE_STREAM_FROM_NETWORK) || defined (MS_STREAM_IMPORT_FUSION) || defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
#include "pull_netsrc.hpp"
#endif /* (ENABLE_STREAM_FROM_NETWORK) || (MS_STREAM_IMPORT_FUSION) || (ENABLE_UDP_CLIENT) || (ENABLE_IPTV_LIVE)*/

#ifdef ENABLE_IPTV_LIVE
#include "pull_psi.hpp"
#endif /* ENABLE_IPTV_LIVE */

#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE
#include "streaming_sync.hpp"
#include "decoder_sync.hpp"
#endif /*ENABLE_STREAM_FROM_NETWORK*/

#ifndef ENABLE_TRANSCODING
#include "remux.hpp"
#endif


#ifdef ENABLE_STREAM_TO_NETWORK
#ifdef ENABLE_MDI_RECORD_SYNC
#include "indexing_sync.hpp"
#endif
#include "hub.hpp"
#include "netdest.hpp"
#include "GwToHorizontal_transition_controller.hpp"
#include "pmt_injector.hpp"
#include "range_limiter.hpp"
#ifdef ENABLE_TRANSCODING
#include "remuxer.hpp" 
#include "transcoder.hpp"
#include "transcoder_eof_sync.hpp"
#endif /*ENABLE_TRANSCODING*/
#ifdef MS_FUSION_LEGACY_SUPPORTED
#include "descrambler.hpp"
#endif
#endif /*ENABLE_STREAM_TO_NETWORK*/

#ifdef ENABLE_DTT
#include "dtt.hpp"
#endif

#ifdef ENABLE_BLOBS_INJECTION
#include "blob_injector.hpp"
#endif

#if defined (MS_ENABLE_DRM) 
#include "drm_push.hpp"
#if  defined(SYSTEM_TYPE_FUSION)
#include "drm_pull.hpp"
#endif
#endif

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
#include "drm_license_store.hpp"
#include "drm_license_mgr.hpp"
#endif 

#ifdef ENABLE_ABR
#include "abrsrc.hpp"
#endif

#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
#include "decoder_writer.hpp"
#endif

using namespace MSCPP;

/*****************************************************************************\
\Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_chain_factory_FILE_ID, "CHAINFCTRY");

/*****************************************************************************\
\Variables
\*****************************************************************************/

FILTER_DESCRIPTION CHAINFCTRY::LocalRecordFilters[] = 
    {
	{E_MS_FILTER_TYPE_REMUX, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if (defined (ENABLE_STREAM_TO_NETWORK) && defined (ENABLE_MDI_RECORD_SYNC))
    {E_MS_FILTER_TYPE_HUB, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_INDEXING_SYNC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},    
#endif
#ifdef ENABLE_BLOBS_INJECTION
	{E_MS_FILTER_TYPE_BLOB_INJECTOR, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#if defined (MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
	{E_MS_FILTER_TYPE_DISK_DEST, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
    };

FILTER_DESCRIPTION CHAINFCTRY::LocalLiveFilters[] =
{
#ifdef ENABLE_DYNAMIC
    {E_MS_FILTER_TYPE_ESP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
   {E_MS_FILTER_TYPE_INJECTION_LIMITER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif /* ENABLE_DYNAMIC */
    {E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

#ifdef ENABLE_BDL
FILTER_DESCRIPTION CHAINFCTRY::LocalBDLRecordFilters[] =
    {
	{E_MS_FILTER_TYPE_REMUX, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_BDL, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_DISK_DEST, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
	
    };
#endif /* ENABLE_BDL */
    
FILTER_DESCRIPTION CHAINFCTRY::LocalPlaybackFilters[] =
    {
	{E_MS_FILTER_TYPE_DISK_SRC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
        {E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
	{E_MS_FILTER_TYPE_POSITIONER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	    
	{E_MS_FILTER_TYPE_BUFFERPUMP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_POSITION_TRACKER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED) 
	{E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef ENABLE_DIAGNOSTIC_FILTER
	{E_MS_FILTER_TYPE_DIAGNOSTIC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef ENABLE_DYNAMIC
    {E_MS_FILTER_TYPE_ESP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_INJECTION_LIMITER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif /* ENABLE_DYNAMIC */
	{E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
    };

FILTER_DESCRIPTION CHAINFCTRY::LocalPlaybackFiltersCAOnly[] =
    {
	{E_MS_FILTER_TYPE_DISK_SRC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_POSITIONER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_BUFFERPUMP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED) 
	{E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#else
	{E_MS_FILTER_TYPE_POSITION_TRACKER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef ENABLE_DIAGNOSTIC_FILTER
	{E_MS_FILTER_TYPE_DIAGNOSTIC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef ENABLE_DYNAMIC
    {E_MS_FILTER_TYPE_ESP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_INJECTION_LIMITER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif /* ENABLE_DYNAMIC */
	{E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
    };

FILTER_DESCRIPTION CHAINFCTRY::LocalPlaybackFiltersDRMOnly[] =
    {
	{E_MS_FILTER_TYPE_DISK_SRC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
        {E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
	{E_MS_FILTER_TYPE_POSITIONER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	    
	{E_MS_FILTER_TYPE_BUFFERPUMP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_POSITION_TRACKER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef ENABLE_DIAGNOSTIC_FILTER
	{E_MS_FILTER_TYPE_DIAGNOSTIC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
	{E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
    };
    
    

FILTER_DESCRIPTION CHAINFCTRY::StreamExportFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFF_DEST, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::PlaybackToNetFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_POSITIONER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_SECURITY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_PACER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}, 
    {E_MS_FILTER_TYPE_NET_DEST, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::DiskCopyFilters[] =
 {
     {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
     {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
     {E_MS_FILTER_TYPE_DISK_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
 };
    
FILTER_DESCRIPTION CHAINFCTRY::FileTransferFilters[] =
 {
     {E_MS_FILTER_TYPE_FT_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
     {E_MS_FILTER_TYPE_PULL_PACER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
     {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
     {E_MS_FILTER_TYPE_DISK_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
 };
    
FILTER_DESCRIPTION CHAINFCTRY::ClientVODFilters[] =
{
    {E_MS_FILTER_TYPE_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_VOD_SECURITY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::UserContentPlaybackFilters[] =
{
    {E_MS_FILTER_TYPE_UC_PARSER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP, 0, NULL, E_FILTER_ROLE_VIDEO_BUFFER_PUMP},
    {E_MS_FILTER_TYPE_DECODER_WRITER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_VIDEO_DECODER_WRITER},
    {E_MS_FILTER_TYPE_BUFFERPUMP, 0, NULL, E_FILTER_ROLE_AUDIO_BUFFER_PUMP},
    {E_MS_FILTER_TYPE_DECODER_WRITER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_AUDIO_DECODER_WRITER},
    {E_MS_FILTER_TYPE_BUFFERPUMP, 0, NULL, E_FILTER_ROLE_SUBTITLES_BUFFER_PUMP},
    {E_MS_FILTER_TYPE_DECODER_WRITER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_SUBTITLES_DECODER_WRITER}
};

FILTER_DESCRIPTION CHAINFCTRY::StreamFromNetworkFilters[] =
{
    {E_MS_FILTER_TYPE_PULL_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	    
#ifdef MS_IP_CLIENT_JITTER_WORKAROUND 
	{E_MS_FILTER_TYPE_DECODER_SYNC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
	{E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_STREAMING_SYNC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef ENABLE_DIAGNOSTIC_FILTER
        {E_MS_FILTER_TYPE_DIAGNOSTIC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::UDPClientFilters[] =
{
    {E_MS_FILTER_TYPE_PULL_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::IPTVRecordFilters[] =
{
    {E_MS_FILTER_TYPE_PULL_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_REMUX, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},

#if defined (MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif

    {E_MS_FILTER_TYPE_DISK_DEST, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

#ifdef ENABLE_IPTV_LIVE
FILTER_DESCRIPTION CHAINFCTRY::IptvLiveFilters[] =
{
    {E_MS_FILTER_TYPE_PULL_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_PULL_PSI, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};
#endif /* ENABLE_IPTV_LIVE */

FILTER_DESCRIPTION CHAINFCTRY::PlaybackFromHorizontalNetworkFilters[] =
    {
	{E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_REPEATER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
    };
    
#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
FILTER_DESCRIPTION CHAINFCTRY::PlaybackCAToNetworkFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_POSITIONER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DESCRAMBLER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_NET_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */

FILTER_DESCRIPTION CHAINFCTRY::PlaybackToNetworkFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_POSITIONER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_POSITION_TRACKER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    /*  E_MS_FILTER_TYPE_PACER,  ---->  pacer should be added back to the chain once its improved for HN*/
    {E_MS_FILTER_TYPE_PMTINJECTOR, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_NET_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::TranscodeToNetworkFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
     {E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	
    {E_MS_FILTER_TYPE_POSITIONER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_POSITION_TRACKER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if !defined(SYSTEM_TYPE_FUSION) || !defined (ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED) 
	{E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}, /* to be replaced with DEMUX filter */
    {E_MS_FILTER_TYPE_TRANSCODER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef SYSTEM_TYPE_FUSION
    {E_MS_FILTER_TYPE_PMTINJECTOR, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA 
    {E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_NET_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};


FILTER_DESCRIPTION CHAINFCTRY::TranscodeCAContentToNetworkFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_POSITIONER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED) 
	{E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#else
	{E_MS_FILTER_TYPE_POSITION_TRACKER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}, /* to be replaced with DEMUX filter */
    {E_MS_FILTER_TYPE_TRANSCODER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef SYSTEM_TYPE_FUSION
    {E_MS_FILTER_TYPE_PMTINJECTOR, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA 
    {E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_NET_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::TranscodeDrmContentToNetworkFilters[] =
{
    {E_MS_FILTER_TYPE_DISK_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
     {E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	
    {E_MS_FILTER_TYPE_POSITIONER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined(SYSTEM_TYPE_FUSION)
    {E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif	
    {E_MS_FILTER_TYPE_BUFFERPUMP,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (SYSTEM_TYPE_FUSION) /* Fusion */
    {E_MS_FILTER_TYPE_POSITION_TRACKER,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#else /* Evolution does not have playback with DRM, so we have security. */
    {E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif 
    {E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}, /* to be replaced with DEMUX filter */
    {E_MS_FILTER_TYPE_TRANSCODER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef SYSTEM_TYPE_FUSION
    {E_MS_FILTER_TYPE_PMTINJECTOR, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA 
    {E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_NET_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::StreamImportFilters[] =
{
    {E_MS_FILTER_TYPE_PULL_NET_SRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_POSITIONER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef MS_ENABLE_DRM_WITH_GPDMA
    {E_MS_FILTER_TYPE_DRM_PULL_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif

    {E_MS_FILTER_TYPE_BUFFERPUMP, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#ifdef ENABLE_SECONDARY_SCRAMBLING
    {E_MS_FILTER_TYPE_POSITION_TRACKER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#else
    {E_MS_FILTER_TYPE_SECURITY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
#ifdef ENABLE_DIAGNOSTIC_FILTER
    {E_MS_FILTER_TYPE_DIAGNOSTIC, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_DISPLAY, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};
FILTER_DESCRIPTION CHAINFCTRY::AdaptiveBitrateLiveFilters[] =
{
	{E_MS_FILTER_TYPE_ABRSRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
	{E_MS_FILTER_TYPE_DISPLAY,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::SmoothStreamingVodFilters[] =
{
    {E_MS_FILTER_TYPE_ABRSRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DECODER_WRITER, 0, NULL, E_FILTER_ROLE_VIDEO_DECODER_WRITER},
    {E_MS_FILTER_TYPE_DECODER_WRITER, 0, NULL, E_FILTER_ROLE_AUDIO_DECODER_WRITER},
    {E_MS_FILTER_TYPE_DECODER_WRITER, 0, NULL, E_FILTER_ROLE_SUBTITLES_DECODER_WRITER}
};

FILTER_DESCRIPTION CHAINFCTRY::SmoothStreamingSegmentedDownloadFilters[] =
{
    {E_MS_FILTER_TYPE_ABRSRC,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_DISK_DEST,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};

FILTER_DESCRIPTION CHAINFCTRY::LiveToNetFilters[] =
{
    {E_MS_FILTER_TYPE_REMUX, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
    {E_MS_FILTER_TYPE_HUB, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#if defined (MS_ENABLE_DRM) && defined(SYSTEM_TYPE_FUSION)
	{E_MS_FILTER_TYPE_DRM_PUSH_FILTER, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT},
#endif
    {E_MS_FILTER_TYPE_NET_DEST, FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}  
};

#ifdef ENABLE_DTT
FILTER_DESCRIPTION CHAINFCTRY::DTTFilters[] =
{
    {E_MS_FILTER_TYPE_DTT,FILTER_DESC_PREV_ID_DEFAULT, NULL, E_FILTER_ROLE_DEFAULT}
};
    
#endif
XULONG CHAINFCTRY::m_filtersSizeArray[E_MS_FILTER_TYPE_LAST];
XLONG  CHAINFCTRY::m_capabilities[MS_XCON_TYPE_LAST];
/*****************************************************\
                 Filter Chain Descriptions
******************************************************/
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS CHAINFCTRY::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CHAINFCTRY_Init");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("CHAINFCTRY_Init: In");
    
    /* Init the static array containing each filter's size */
    InitFilterSizesArray();

    /* Loading the capabilities of the STB. i.e - how many xconnections
       of each type can run simultaneously on this STB */
    ms_status = LoadCapabilities();
    MS_XERR_AB(ms_status == MS_STATUS_OK);


    /* go over filter descriptions and update the prev_id fields*/
    InitFilterDescriptions();

    /* Init the filters (which will result in getting their extra
       memory needed) */
    ms_status = InitAllFilters();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Declare to the memory manager all the needed memory for the filters */
    ms_status = FilterChainsDeclareMemory();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS CHAINFCTRY::CreateChain(ITEM *p_item, _in_ ITEM    *p_linked_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CHAINFCTRY_CreateChain");

    MS_STATUS   	 ms_status 	    = MS_STATUS_OK;
    int                  i;
    void        	*p_allocated_filter = NULL;
    FILTER_DESCRIPTION 	*p_filter_descs;
    int                	 num_descs;
    XULONG               filter_size 	    = ILLEGAL_FILTER_SIZE;
    bool 		 is_shared_filter   = false;

    BUFFERPUMP_FILTER   *p_bufpump 	    = NULL;

#ifdef USING_DEVICES
    DISPLAY_FILTER    	 	*p_display 	  = NULL;
#endif /* USING_DEVICES */

#ifdef ENABLE_DIAGNOSTIC_FILTER
    DIAGNOSTIC_FILTER    	*p_diag_filt      = NULL;
#endif

#ifdef ENABLE_PVR
    REMUX_FILTER      	 	*p_remux 	  = NULL;
#endif /* ENABLE_PVR */

#ifdef ENABLE_TRANSCODING
    TRANSCODER_EOF_SYNC_FILTER  *p_transcoder_eof_sync = NULL; 
#endif

#if defined (MS_ENABLE_DRM) 
    DRM_PUSH_FILTER              *p_drm_push = NULL;
    DRM_PULL_FILTER              *p_drm_pull = NULL;
#endif

#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
    DRM_LICENSE_STORE_FILTER     *p_drm_license_store = NULL;
    DRM_LICENSE_MGR_FILTER       *p_drm_license_mgr = NULL;
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */

#ifdef ENABLE_DISK
    DISKSRC_FILTER    			*p_disk_src 	  	   = NULL;
#endif /* ENABLE_DISK */

#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
    PULL_NETSRC_FILTER   		*p_pull_net_src    	   = NULL;
#endif /* ENABLE_STREAM_FROM_NETWORK || MS_STREAM_IMPORT_FUSION || ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE*/

#ifdef ENABLE_IPTV_LIVE
    PULL_PSI_FILTER                     *p_pull_psi                = NULL;
#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_STREAM_FROM_NETWORK
    DECODER_SYNC_FILTER      *p_decoder_sync = NULL;  
#endif
#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    PULL_HORIZONTAL_NETSRC_FILTER   	*p_pull_horizontal_net_src = NULL;
    REPEATER_FILTER                 	*p_repeater 		   = NULL;
#endif

#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_EXPORT_MOR
    BUFF_DEST_FILTER 	*p_buff_dest = NULL;
#endif /* (MS_STREAM_EXPORT_FUSION || MS_STREAM_EXPORT_MOR) */

#ifdef ENABLE_FT
    FTSRC_FILTER    	 	*p_ft_src 	  = NULL;
#endif 				/* ENABLE_FT */


#ifdef ENABLE_STREAM_TO_NETWORK
    HUB_FILTER                  *p_hub            	= NULL;
    PACER_FILTER      	*p_pacer 	    = NULL;
#ifdef MS_FUSION_LEGACY_SUPPORTED
    DESCRAMBLER_FILTER *p_descrambler = NULL;
#endif /* MS_FUSION_LEGACY_SUPPORTED */
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_BDL
    BDL_FILTER* p_bdl;
#endif /* ENABLE_BDL */

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    UC_PARSER_FILTER *p_uc_parser;
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
    DECODER_WRITER_FILTER *p_decoder_writer;
#endif

#ifdef ENABLE_DYNAMIC
    ESP_FILTER *p_esp;
    INJECTION_LIMITER_FILTER *p_injection_limiter;
#endif
#ifdef	ENABLE_DTT
    DTT_FILTER *p_dtt;	
#endif
	
    XDEBUG_TRACE3_1("IN p_item = 0x%x", p_item);

    ms_status = MapXConToFilterDescForCreation(p_item->GetXconType(),p_item->GetConnectionEncryptionType() , &num_descs, &p_filter_descs);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    for (i=0; i<num_descs; i++)
    {
	/* allocating memory for current filter */
	filter_size = GetFilterSize(p_filter_descs[i].type);
	MS_ASSERT(filter_size != ILLEGAL_FILTER_SIZE);
	p_allocated_filter = MEMORY_MGR::malloc(filter_size);
	MS_XERR_AB(p_allocated_filter != NULL);	

	is_shared_filter = ITEM::IsSharedFilter(p_item->GetXconType(),
						p_filter_descs[i].type);

	switch(p_filter_descs[i].type) 
        {
#ifdef USING_DEVICES
            case E_MS_FILTER_TYPE_DISPLAY:
               	if (is_shared_filter && (p_linked_item != NULL))
		{		    
		    MS_ASSERT(p_linked_item->m_p_display_filter != NULL);
		    p_display = p_linked_item->m_p_display_filter;
		    /* release the allocated memory since we are not using it*/
		    MEMORY_MGR::free(p_allocated_filter);
		    /* set p_allocated_filter to point the shred filter 
		       so ref count will be increased */
		    p_allocated_filter = (void*)p_display;
		}
		else
		{
                    p_display     = (DISPLAY_FILTER*) p_allocated_filter;
                    new(p_display) DISPLAY_FILTER(p_item);
		}
		p_item->m_p_display_filter = (DISPLAY_FILTER*)p_allocated_filter;
#ifdef ENABLE_DYNAMIC
		/*
		  This is done in order to support specific behavior for display chunk in live.
		  As MS is not involved in live, we require a specific distinction
		 */
		if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE)
		{
		    p_item->m_p_display_filter->SetPartOfLiveChain(); 
		}
#endif
		p_filter_descs[i].p_filter_instance = p_display->DestPushCast2Filter();

                break;
#endif /* USING_DEVICES */

#ifdef ENABLE_DYNAMIC
            case E_MS_FILTER_TYPE_ESP:
		if (is_shared_filter && (p_linked_item != NULL))
		{
		    MS_ASSERT(p_linked_item->m_p_esp_filter != NULL);
		    p_esp = p_linked_item->m_p_esp_filter;
		    /* release the allocated memory since we are not using it*/
		    MEMORY_MGR::free(p_allocated_filter);
		    /* set p_allocated_filter to point the shred filter 
		       so ref count will be increased */
		    p_allocated_filter = (void*)p_esp;
		}
		else
		{
		    p_esp = (ESP_FILTER*)p_allocated_filter;
		    new(p_esp) ESP_FILTER(p_item);
		}
		p_item->m_p_esp_filter = (ESP_FILTER*) p_allocated_filter;
		p_filter_descs[i].p_filter_instance = p_esp->SrcPushCast2Filter();
		break;

            case E_MS_FILTER_TYPE_INJECTION_LIMITER:
		if (is_shared_filter && (p_linked_item != NULL))
		{
		    MS_ASSERT(p_linked_item->m_p_injection_limiter != NULL);
		    p_injection_limiter = p_linked_item->m_p_injection_limiter;
		    /* release the allocated memory since we are not using it*/
		    MEMORY_MGR::free(p_allocated_filter);
		    /* set p_allocated_filter to point the shared filter 
		       so ref count will be increased */
		    p_allocated_filter = (void*)p_injection_limiter;
		}
		else
		{
		    p_injection_limiter = (INJECTION_LIMITER_FILTER*)p_allocated_filter;
		    new(p_injection_limiter) INJECTION_LIMITER_FILTER(p_item);
		}
		
		p_item->m_p_injection_limiter = (INJECTION_LIMITER_FILTER*) p_allocated_filter;
		p_filter_descs[i].p_filter_instance = p_injection_limiter->SrcPushCast2Filter();
		break;
#endif /* ENABLE_DYNAMIC */

#ifdef ENABLE_DIAGNOSTIC_FILTER
	    case E_MS_FILTER_TYPE_DIAGNOSTIC:
                p_diag_filt   = (DIAGNOSTIC_FILTER*) p_allocated_filter;
		new(p_diag_filt) DIAGNOSTIC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_diag_filt->DestPushCast2Filter();
                break;
#endif /* ENABLE_DIAGNOSTIC_FILTER */

#ifdef ENABLE_PVR
		
#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED)  /* security filter is not used in projects that the CA is not NDS
   					                                             and then the position_tracker added to the chain*/       
	    case E_MS_FILTER_TYPE_SECURITY:
		p_item->m_p_security = (SECURITY_FILTER*) p_allocated_filter;
		new(p_item->m_p_security) SECURITY_FILTER(p_item);
                MS_XERR_AB(ms_status == MS_STATUS_OK);
		p_filter_descs[i].p_filter_instance  = p_item->m_p_security->SrcPushCast2Filter();
                break;
#endif            
	    case E_MS_FILTER_TYPE_POSITION_TRACKER:
		p_item->m_p_position_tracker = (POSITION_TRACKER_FILTER*) p_allocated_filter;        
		new(p_item->m_p_position_tracker) POSITION_TRACKER_FILTER(p_item);
                MS_XERR_AB(ms_status == MS_STATUS_OK);
		p_filter_descs[i].p_filter_instance  = p_item->m_p_position_tracker->SrcPushCast2Filter();
                break;

#if  defined (MS_ENABLE_DRM) 
	    case E_MS_FILTER_TYPE_DRM_PUSH_FILTER:
		p_drm_push       = (DRM_PUSH_FILTER*) p_allocated_filter;
		new(p_drm_push) DRM_PUSH_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_drm_push->SrcPushCast2Filter();
		break;
#if  defined (SYSTEM_TYPE_FUSION)		
	    case E_MS_FILTER_TYPE_DRM_PULL_FILTER:
		p_drm_pull       = (DRM_PULL_FILTER*) p_allocated_filter;
		new(p_drm_pull) DRM_PULL_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_drm_pull->DestPullCast2Filter();
		break;
#endif
#endif
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
	    case E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER:
                p_drm_license_store       = (DRM_LICENSE_STORE_FILTER*) p_allocated_filter;
                new(p_drm_license_store) DRM_LICENSE_STORE_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_drm_license_store->SrcPushCast2Filter();
                break;
	    case E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER:
                p_drm_license_mgr       = (DRM_LICENSE_MGR_FILTER*) p_allocated_filter;
                new(p_drm_license_mgr) DRM_LICENSE_MGR_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_drm_license_mgr->DestPullCast2Filter();
                break;
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */

#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
	    case E_MS_FILTER_TYPE_DESCRAMBLER:
		p_descrambler = (DESCRAMBLER_FILTER*) p_allocated_filter;
		new(p_descrambler) DESCRAMBLER_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_descrambler->SrcPushCast2Filter();
		break;
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */

	    case E_MS_FILTER_TYPE_REMUX:
	        if (is_shared_filter && (p_linked_item != NULL))
	        {
	            MS_ASSERT(p_linked_item->m_p_source_filter != NULL);
	            p_remux = (REMUX_FILTER*)p_linked_item->m_p_source_filter;
	            /* release the allocated memory since we are not using it*/
		    MEMORY_MGR::free(p_allocated_filter);
		    /* set p_allocated_filter to point the shred filter
		       so ref count will be increased */
	            p_allocated_filter = (void*)p_remux;
	        }
	        else /* need to create a new filter  */
	        {
                    p_remux       = (REMUX_FILTER*) p_allocated_filter;
                    new(p_remux) REMUX_FILTER(p_item);
	        }
		p_filter_descs[i].p_filter_instance = p_remux->SrcPushCast2Filter();
		break;
                
#ifdef ENABLE_STREAM_TO_NETWORK		
	    case E_MS_FILTER_TYPE_HUB:
		if (is_shared_filter && (p_linked_item != NULL))
	        {
	            MS_ASSERT(p_linked_item->m_p_source_filter != NULL);
		    /*@hack currently only one hub in the chain */
	            p_hub = (HUB_FILTER*)p_linked_item->GetFilter(
			E_MS_FILTER_TYPE_HUB);
		    MS_ASSERT(p_hub != NULL);
	            /* release the allocated memory since we are not using it*/
		    MEMORY_MGR::free(p_allocated_filter);
	            /* set p_allocated_filter to point the shred filter
		       so ref count will be increased */
	            p_allocated_filter = (void*)p_hub;
	        }
		else /* need to create a new filter  */
		{
		    p_hub = (HUB_FILTER*) p_allocated_filter;
		    new(p_hub) HUB_FILTER(p_item);
		}
		p_filter_descs[i].p_filter_instance = p_hub->SrcPushCast2Filter();
		break;

#ifdef ENABLE_MDI_RECORD_SYNC
	    case E_MS_FILTER_TYPE_INDEXING_SYNC:
                /* TODO: get these params from item or extended params */
		p_item->m_p_indexing_sync_filter  = (INDEXING_SYNC_FILTER*) p_allocated_filter;
		new(p_item->m_p_indexing_sync_filter) INDEXING_SYNC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_indexing_sync_filter->SrcPushCast2Filter();
		break;
#endif
#endif

#ifdef ENABLE_BLOBS_INJECTION
	    case E_MS_FILTER_TYPE_BLOB_INJECTOR:
		p_item->m_p_blob_injector  = (BLOB_INJECTOR_FILTER*) p_allocated_filter;
		new(p_item->m_p_blob_injector) BLOB_INJECTOR_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_blob_injector->SrcPushCast2Filter();
		break;
#endif            

            case E_MS_FILTER_TYPE_POSITIONER:
                /* TODO: get these params from item or extended params */
		p_item->m_p_pos_filt    = (POSITIONER_FILTER*) p_allocated_filter;
		new(p_item->m_p_pos_filt) POSITIONER_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_pos_filt->DestPullCast2Filter();
            break;
#endif /* ENABLE_PVR */

#ifdef ENABLE_DISK
            case E_MS_FILTER_TYPE_DISK_SRC:
		p_disk_src    = (DISKSRC_FILTER*) p_allocated_filter;
		new(p_disk_src) DISKSRC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_disk_src->SrcPullCast2Filter();
                break;
#ifdef ENABLE_BDL
	    case E_MS_FILTER_TYPE_BDL:
		p_bdl = (BDL_FILTER*) p_allocated_filter;
		new (p_bdl) BDL_FILTER(p_item);
		p_filter_descs[i].p_filter_instance=p_bdl->DestPushCast2Filter();
		break;
#endif /* ENABLE_BDL */
#endif
#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_EXPORT_MOR
            case E_MS_FILTER_TYPE_BUFF_DEST:   
		p_buff_dest   = (BUFF_DEST_FILTER*) p_allocated_filter;
		new (p_buff_dest) BUFF_DEST_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_buff_dest->DestPullCast2Filter();
		break;
#endif /* (MS_STREAM_EXPORT_FUSION || MS_STREAM_EXPORT_MOR) */

#if defined ENABLE_DISK || defined ENABLE_FT
	    case E_MS_FILTER_TYPE_DISK_DEST:
		p_item->m_p_disk_dest   = (DISKDEST_FILTER*) p_allocated_filter;
		/* appending only if params of record requested so */
		new(p_item->m_p_disk_dest) DISKDEST_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_disk_dest->DestPushCast2Filter();
		break;
#endif /* ENABLE_DISK || ENABLE_FT */

            case E_MS_FILTER_TYPE_BUFFERPUMP:
	        if (is_shared_filter && (p_linked_item != NULL))
	        {
	            MS_ASSERT(p_linked_item->m_p_source_filter != NULL);
		    /*@hack currently only one BP in the chain */
	            p_bufpump = (BUFFERPUMP_FILTER*)p_linked_item->GetFilter(
			E_MS_FILTER_TYPE_BUFFERPUMP);
		    MS_ASSERT(p_bufpump != NULL);
	            /* release the allocated memory since we are not using it*/
		    MEMORY_MGR::free(p_allocated_filter);
	            /* set p_allocated_filter to point the shred filter
		       so ref count will be increased */
	            p_allocated_filter = (void*)p_bufpump;

	        }
	        else /* need to create a new filter  */
	        {
         		p_bufpump = (BUFFERPUMP_FILTER*) p_allocated_filter; 
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
			
			if (p_filter_descs[i].role == E_FILTER_ROLE_VIDEO_BUFFER_PUMP) {
			    p_item->m_p_vid_buffer_pump = p_bufpump;
			}
			else if(p_filter_descs[i].role == E_FILTER_ROLE_AUDIO_BUFFER_PUMP) {
			    p_item->m_p_aud_buffer_pump = p_bufpump;
			}
			else if(p_filter_descs[i].role == E_FILTER_ROLE_SUBTITLES_BUFFER_PUMP) {
			    p_item->m_p_sub_buffer_pump = p_bufpump;
			}
			else {
			    MS_ASSERT(p_filter_descs[i].role == E_FILTER_ROLE_DEFAULT);
#endif
			    p_item->m_p_buffer_pump 	= p_bufpump;			
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
			}
#endif
			new(p_bufpump) BUFFERPUMP_FILTER(p_item);
		}
		p_filter_descs[i].p_filter_instance = p_bufpump->DestPullCast2Filter();
		
                break;

#ifdef ENABLE_FT
	    case E_MS_FILTER_TYPE_FT_SRC:
		p_ft_src      = (FTSRC_FILTER*) p_allocated_filter;
		new(p_ft_src) FTSRC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_ft_src->SrcPullCast2Filter();
		break;

 	    /* currently the pull pacer is only defined in FT */
	    case E_MS_FILTER_TYPE_PULL_PACER:
		p_item->m_p_pull_pacer   = (PULL_PACER_FILTER*) p_allocated_filter;
		new (p_item->m_p_pull_pacer) PULL_PACER_FILTER(p_item);
		p_filter_descs[i].p_filter_instance  = p_item->m_p_pull_pacer->SrcPullCast2Filter();
		break;
#endif /* ENABLE_FT */


#ifdef ENABLE_ABR
	    case E_MS_FILTER_TYPE_ABRSRC:
		p_item->m_p_abrsrc   = (ABRSRC_FILTER*) p_allocated_filter;
		new(p_item->m_p_abrsrc) ABRSRC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_abrsrc->SrcPushCast2Filter();
		break;
#endif /* ENABLE_ABR */

#ifdef ENABLE_NETWORK_CLIENT
            case E_MS_FILTER_TYPE_NET_SRC:
		p_item->m_p_netsrc     = (NETSRC_FILTER*) p_allocated_filter;
		new(p_item->m_p_netsrc) NETSRC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_netsrc->DestPushCast2Filter();
                break;

	    case E_MS_FILTER_TYPE_VOD_SECURITY:
		p_item->m_p_vod_security = (VOD_SECURITY_FILTER*)p_allocated_filter;
		new(p_item->m_p_vod_security) VOD_SECURITY_FILTER(p_item);
		p_filter_descs[i].p_filter_instance 	 = p_item->m_p_vod_security->DestPushCast2Filter();
		break;
#endif /* ENABLE_NETWORK_CLIENT */

#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE
            case E_MS_FILTER_TYPE_PULL_NET_SRC:
		p_pull_net_src = (PULL_NETSRC_FILTER*) p_allocated_filter;
		new(p_pull_net_src) PULL_NETSRC_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_pull_net_src->SrcPullCast2Filter();
                break;
#endif /* ENABLE_STREAM_FROM_NETWORK || MS_STREAM_IMPORT_FUSION || ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE*/

#ifdef ENABLE_IPTV_LIVE
            case E_MS_FILTER_TYPE_PULL_PSI:
		p_pull_psi = (PULL_PSI_FILTER*) p_allocated_filter;
		new(p_pull_psi) PULL_PSI_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_pull_psi->SrcPullCast2Filter();
                break;
#endif /* ENABLE_IPTV_LIVE */

#if defined ENABLE_STREAM_FROM_NETWORK
	    case E_MS_FILTER_TYPE_DECODER_SYNC: 
		p_decoder_sync = (DECODER_SYNC_FILTER*) p_allocated_filter;
		new(p_decoder_sync) DECODER_SYNC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_decoder_sync->SrcPullCast2Filter();
		break;

	    case E_MS_FILTER_TYPE_STREAMING_SYNC:
		p_item->m_p_sync_filt = (STREAMING_SYNC_FILTER*) p_allocated_filter;
		new(p_item->m_p_sync_filt) STREAMING_SYNC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_sync_filt->SrcPushCast2Filter();
		break;

#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
            case E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC:
		p_pull_horizontal_net_src = (PULL_HORIZONTAL_NETSRC_FILTER*) p_allocated_filter;
		new(p_pull_horizontal_net_src) PULL_HORIZONTAL_NETSRC_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_pull_horizontal_net_src->SrcPullCast2Filter();
		p_item->m_p_pull_horizontal_netsrc = p_pull_horizontal_net_src;
                break;
 	    /* currently the repeater is only defined in horizontal playback */
	    case E_MS_FILTER_TYPE_REPEATER:
		p_repeater   = (REPEATER_FILTER*) p_allocated_filter;
		new(p_repeater) REPEATER_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_repeater->DestPushCast2Filter();
		break;
#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
            case E_MS_FILTER_TYPE_NET_DEST:
		p_item->m_p_netdest_filter = (NETDEST_FILTER*) p_allocated_filter;
		new(p_item->m_p_netdest_filter) NETDEST_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_netdest_filter->DestPushCast2Filter();
		break;

            case E_MS_FILTER_TYPE_PACER:
                p_pacer = (PACER_FILTER*) p_allocated_filter;
		new(p_pacer) PACER_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_pacer->DestPushCast2Filter();
                break;
#endif /* ENABLE_STREAM_TO_NETWORK */

#ifdef ENABLE_NETWORK_SERVER
            case E_MS_FILTER_TYPE_NET_DEST:
		p_item->m_p_netdest_filter = (NETDEST_FILTER*) p_allocated_filter;
		new(p_item->m_p_netdest_filter) NETDEST_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_netdest_filter->DestPushCast2Filter();
		break;

	    case E_MS_FILTER_TYPE_PACER:
		p_pacer       = (PACER_FILTER*) p_allocated_filter;
		new(p_pacer) PACER_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_pacer->DestPushCast2Filter();    
		break;
#endif /* ENABLE_NETWORK_SERVER */

	    case E_MS_FILTER_TYPE_UC_PARSER:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
		p_uc_parser = (UC_PARSER_FILTER*) p_allocated_filter;
		new(p_uc_parser) UC_PARSER_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_uc_parser->SrcPullCast2Filter();
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
		break;

	    case E_MS_FILTER_TYPE_DECODER_WRITER:
#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
		p_decoder_writer = (DECODER_WRITER_FILTER*) p_allocated_filter;
		new(p_decoder_writer) DECODER_WRITER_FILTER(p_item,p_filter_descs[i].role);
		
		if (p_filter_descs[i].role == E_FILTER_ROLE_VIDEO_DECODER_WRITER) {
		    p_item->m_p_vid_decoder_writer = p_decoder_writer;
		}
		else if(p_filter_descs[i].role == E_FILTER_ROLE_AUDIO_DECODER_WRITER) {
		    p_item->m_p_aud_decoder_writer = p_decoder_writer;
		}
		else if(p_filter_descs[i].role == E_FILTER_ROLE_SUBTITLES_DECODER_WRITER) {
		    p_item->m_p_sub_decoder_writer = p_decoder_writer;
		}
		else {
		    /* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
		    MS_ASSERT_ZERO("Invalid role for decoder writer");
		
		}
		p_filter_descs[i].p_filter_instance = p_decoder_writer->DestPushCast2Filter();
#endif /* defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_ABR) */
		
		break;
	    case E_MS_FILTER_TYPE_DTT:
#ifdef ENABLE_DTT
		p_dtt = (DTT_FILTER*) p_allocated_filter;
		new(p_dtt) DTT_FILTER(p_item);
#ifdef MS_DTT_TEST
		p_item->m_p_display_filter =(DISPLAY_FILTER*) p_allocated_filter;
#endif
                p_filter_descs[i].p_filter_instance = p_dtt;
                break;
#endif
		break;
	    case E_MS_FILTER_TYPE_TRANSCODER:
#ifdef ENABLE_TRANSCODING
		p_item->m_p_transcode_output_buffer = (TRANSCODER_FILTER*) p_allocated_filter;
		new(p_item->m_p_transcode_output_buffer) TRANSCODER_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_transcode_output_buffer->SrcPushCast2Filter();

#endif /* ENABLE_TRANSCODING */
               break;
            case E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC:
#ifdef ENABLE_TRANSCODING
                XDEBUG_TRACE1_0("build transcoder_eof");
		p_transcoder_eof_sync = (TRANSCODER_EOF_SYNC_FILTER*) p_allocated_filter;
		new(p_transcoder_eof_sync) TRANSCODER_EOF_SYNC_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_transcoder_eof_sync->SrcPushCast2Filter();
#endif /* ENABLE_TRANSCODING */
                break; 

	    case E_MS_FILTER_TYPE_PMTINJECTOR:
#ifdef ENABLE_STREAM_TO_NETWORK
		p_item->m_p_pmt_injector = (PMTINJECTOR_FILTER*) p_allocated_filter;
		new(p_item->m_p_pmt_injector) PMTINJECTOR_FILTER(p_item);
		p_filter_descs[i].p_filter_instance = p_item->m_p_pmt_injector->SrcPushCast2Filter();
#endif /* ENABLE_STREAM_TO_NETWORK */
               break;
            case E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER:
#ifdef ENABLE_STREAM_TO_NETWORK
                p_item->m_p_range_limiter = (RANGE_LIMITER_FILTER*) p_allocated_filter;
                new(p_item->m_p_range_limiter) RANGE_LIMITER_FILTER(p_item);
                p_filter_descs[i].p_filter_instance = p_item->m_p_range_limiter->DestPullCast2Filter();
#endif /* ENABLE_STREAM_TO_NETWORK */
		break;

			   
	    default:
		XDEBUG_ERR1_1("unsupported filter type %s",
			      MS_FILTER::TypeToString(p_filter_descs[i].type));
		MS_ASSERT_ZERO("unsupported filter type");
                break;
		
		
	} /* switch on filter type */
	
    } /* for over chain description */
	
    /* Now we have all filters allocated and the pointer to the filter (MS_FILTER) 
       is set in each of the FILTER_DESCRIPTION entries. */

    for (i=0; i<num_descs; i++)
    {
	p_filter_descs[i].p_filter_instance->IncrementRefCount();

	if (p_filter_descs[i].prev_id != FILTER_DESC_PREV_ID_DEFAULT)
	{
	    /* attach destination to source */

	    /* in UserContent, the AVCU READER has multiple buffer pump destinations. Requiers special attachment. */
	    if(p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT && p_filter_descs[i].type == E_MS_FILTER_TYPE_BUFFERPUMP)
	    {
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
		MS_ASSERT(p_filter_descs[p_filter_descs[i].prev_id].type == E_MS_FILTER_TYPE_UC_PARSER);
		
		p_bufpump = (BUFFERPUMP_FILTER*)p_filter_descs[i].p_filter_instance;
		XDEBUG_TRACE1_1("pbuffer = 0x%p", p_bufpump);

		switch(p_filter_descs[i].role)
		{
		    case E_FILTER_ROLE_VIDEO_BUFFER_PUMP:
			((UC_PARSER_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance)->AttachVideoDest((MS_DEST_PULL*)p_bufpump->FilterCast2DestPull());
			break;
		    case E_FILTER_ROLE_AUDIO_BUFFER_PUMP:
			((UC_PARSER_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance)->AttachAudioDest((MS_DEST_PULL*)p_bufpump->FilterCast2DestPull());
			break;
		    case E_FILTER_ROLE_SUBTITLES_BUFFER_PUMP:
			((UC_PARSER_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance)->AttachSubtitlesDest((MS_DEST_PULL*)p_bufpump->FilterCast2DestPull());
			break;
		    default:
			MS_ASSERT_ZERO("unexpecetd role id");
			break;
		}
#else
		MS_ASSERT_ZERO("xcon type MS_XCON_TYPE_PLAY_USER_CONTENT not expected when MS_ENABLE_PLAY_FROM_NON_TS not defined");
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
		
	    }
	    else if(((p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) || (p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE)) && 
		    (p_filter_descs[i].type == E_MS_FILTER_TYPE_DECODER_WRITER))
	    {
#ifdef ENABLE_SMOOTH_STREAMING
		MS_ASSERT(p_filter_descs[p_filter_descs[i].prev_id].type == E_MS_FILTER_TYPE_ABRSRC);
		p_decoder_writer = (DECODER_WRITER_FILTER*)p_filter_descs[i].p_filter_instance;
		XDEBUG_TRACE1_1("p_decoder_writer = 0x%p", p_decoder_writer);
		
		switch(p_filter_descs[i].role)
		{
		    case E_FILTER_ROLE_VIDEO_DECODER_WRITER:
			((ABRSRC_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance)->AttachVideoDest((MS_DEST_PUSH*)p_decoder_writer);
			break;
		    case E_FILTER_ROLE_AUDIO_DECODER_WRITER:
			((ABRSRC_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance)->AttachAudioDest((MS_DEST_PUSH*)p_decoder_writer);
			break;
		    case E_FILTER_ROLE_SUBTITLES_DECODER_WRITER:
			((ABRSRC_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance)->AttachSubtitlesDest((MS_DEST_PUSH*)p_decoder_writer);
			break;
		    default:
			MS_ASSERT_ZERO("unexpecetd role id");
			break;
		}
#else
		MS_ASSERT_ZERO("xcon type MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD or LIVE not expected when ENABLE_ABR not defined");
#endif /* ENABLE_ABR */		
	    }
	    else
	    {
           /* dynamic: filters participating in multiple items:
	       even if we have linked item, we would like to call attach functions
	       in order to make sure that all sources are attached to destinations (and vice versa).
       	    */
                XDEBUG_WARN1_5("i is: %d, attach src  (%s)- (%x ) to dest (%s)- (%x)",
                               i,
                               MS_FILTER::TypeToString(p_filter_descs[p_filter_descs[i].prev_id].type),
                               (MS_FILTER*)p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance,
                               MS_FILTER::TypeToString(p_filter_descs[i].type),
                               (MS_FILTER*)p_filter_descs[i].p_filter_instance);
                
		p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance->AttachFilter(
		    p_item,
		    E_ATTACH_DEST_FILTER,
		    p_filter_descs[i].p_filter_instance);
                
	    }
            
            /* attach source to destination */
            p_filter_descs[i].p_filter_instance->AttachFilter(
                p_item,
                E_ATTACH_SOURCE_FILTER,
                p_filter_descs[p_filter_descs[i].prev_id].p_filter_instance);    
        }
	else /* first filter in chain - no previous filter defined */
	{
	    MS_ASSERT(i==0);
	    p_item->m_p_source_filter = p_filter_descs[i].p_filter_instance;
        }
    } /* for */

    /* the sink filter is only meaningful where there is a single sink. 
       In this case it should be the last. */
    p_item->m_p_sink_filter = p_filter_descs[num_descs-1].p_filter_instance;

    XDEBUG_TRACE2_1("created chain of filters for xcon %d\n", p_item->GetXconnection());

    /* for debug purposes only */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#ifdef TBD
    PrintChain(p_item->m_p_source_filter, p_item);
#endif
#endif

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void CHAINFCTRY::DestroyChain(_in_ ITEM       *p_item,
				     _in_ MS_FILTER  *p_chain_src)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CHAINFCTRY_DestroyChain");

    MS_FILTER  *p_current_filter;
    MS_FILTER  *p_next_filter;
    XUCHAR     num_refs;
    FILTER_DESCRIPTION 	*p_filter_descs;
    int                	 num_descs;
    MS_STATUS            ms_status;
    int                  i;

    XDEBUG_TRACE3_2("IN p_item = 0x%x, p_chain_src = 0x%x\n",
                    p_item, p_chain_src);
    /* point to begining of chain */
    p_current_filter = p_chain_src;
    
    if ((p_item->GetXconType() == MS_XCON_TYPE_PLAY_USER_CONTENT) || 
	(p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD) || 
	(p_item->GetXconType() == MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE))
    {
	ms_status = MapXConToFilterDesc(p_item->GetXconType(), &num_descs, &p_filter_descs);
	MS_ASSERT(ms_status == MS_STATUS_OK);
	
	for (i=0; i<num_descs; i++)
	{
	    p_filter_descs[i].p_filter_instance->~MS_FILTER();
	    MEMORY_MGR::free(p_filter_descs[i].p_filter_instance);
	    XDEBUG_TRACE1_1("filter %p destroyed and freed", p_filter_descs[i].p_filter_instance);
	}
    }
    else
    {
	/*start the whole loop that frees and detaches the filters in the chain */ 
	if (p_current_filter != NULL)  /* check chain isn't empty */
	{
	    /* get next filter */
	    p_next_filter = p_current_filter->GetDest(p_item);

 	    while (p_next_filter != NULL)
	    {
		if((p_item->GetXconType() == MS_XCON_TYPE_LOCAL_RECORD) || 
		   (p_item->GetXconType() == MS_XCON_TYPE_LIVE_TO_NET))
		{
		    DestroySharedFilter(p_item, p_current_filter, p_next_filter);
		}
		else
		{
		    DestroyFilter(p_item, p_current_filter, p_next_filter);
		}
		
		/* advance current pointer */
		p_current_filter = p_next_filter;
		
		/* get next filter */
		p_next_filter = p_current_filter->GetDest(p_item);
	}/* while (haven't reached end of chain) */
	    
	    /* check if last filter can be deleted */
	    p_current_filter->DecrementRefCount();
	    num_refs = p_current_filter->GetNumItemRefs();
	    if (num_refs == 0)
	    {
		p_current_filter->~MS_FILTER();
		MEMORY_MGR::free(p_current_filter);
		XDEBUG_TRACE3_1("filter %p destroyed and freed", p_current_filter);
	    }
	}
    }
    
    return;
}

/*===========================================================================*/
void CHAINFCTRY::Term(void)
{
    int i; /* iteration variable */
    MS_FILTER_TYPE filter;

    /* nullify the static array containing each filter's size */
    for(filter=E_MS_FILTER_TYPE_UNDEFINED; filter < E_MS_FILTER_TYPE_LAST; 
	filter = (MS_FILTER_TYPE)(((int)filter)+1))
    {
	m_filtersSizeArray[filter] = ILLEGAL_FILTER_SIZE;
    }

    /* nullify capabilities array */
    for(i = 0; i < (int)MS_XCON_TYPE_LAST; i++)
    {
	m_capabilities[i] = 0;
    }

    /* Terminate the filters */
    TermAllFilters();
}

/************************  PRIVATE FUNCTIONS  ********************************/

/*---------------------------------------------------------------------------*/
/* only for debug only */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#ifdef TBD
void CHAINFCTRY::PrintChain(_in_ MS_FILTER  *p_chain_src,
			_in_ ITEM       *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CHAINFCTRY_PrintChain");
    MS_FILTER  *p_iter;

    MS_ASSERT(p_item != NULL);

    MS_PRINT(("Chain of filters:\n\n"));

    if (p_chain_src)
    {
	/* print top of box */
	p_iter = p_chain_src;
	while (p_iter != NULL)
	{
	    MS_PRINT(("------------"));
	    /* advance iterator */
	    p_iter = p_iter->GetDest(p_item);
	    if (p_iter != NULL)
	    {
		MS_PRINT(("     "));
	    }
	    else
	    {
		MS_PRINT(("\n"));
		break;
	    }
	}

	/* print filter name */
	p_iter = p_chain_src;
	while (p_iter != NULL)
	{
	    switch(p_iter->GetType())
	    {
		case E_MS_FILTER_TYPE_REMUX:
		    MS_PRINT(("|  REMUX   |"));
		    break;
		case E_MS_FILTER_TYPE_DESCRAMBLER:
		    MS_PRINT(("|  DESCRAMBLER   |"));
		    break;
		case E_MS_FILTER_TYPE_TRANSCODER:
		    MS_PRINT(("|  TRANSCODER   |"));
		    break;
		case E_MS_FILTER_TYPE_PMTINJECTOR:
		    MS_PRINT(("|  PMT_INJECTOR   |"));
		    break;
		case E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER:
                    MS_PRINT(("|  RANGE_LIMITER   |"));
                    break;
		case E_MS_FILTER_TYPE_HUB:
		    MS_PRINT(("|   HUB    |"));
		    break;
		case E_MS_FILTER_TYPE_INDEXING_SYNC:
		    MS_PRINT(("|   INDEXING_SYNC    |"));
		    break;
#ifdef ENABLE_BLOBS_INJECTION
		case E_MS_FILTER_TYPE_BLOB_INJECTOR:
		    MS_PRINT(("|  BLOB_INJECTOR   |"));
		    break;
#endif /* ENABLE_BLOBS_INJECTION */
		case E_MS_FILTER_TYPE_NET_SRC:
		    MS_PRINT(("| NETSRC   |"));
		    break;
		case E_MS_FILTER_TYPE_PULL_NET_SRC:
		    MS_PRINT(("|PULLNETSRC|"));
		    break;
		case E_MS_FILTER_TYPE_PULL_PSI:
		    MS_PRINT(("| PULL_PSI |"));
		    break;
		case E_MS_FILTER_TYPE_STREAMING_SYNC:
		    MS_PRINT(("|STREAMING_SYNC|"));
		    break;
		case E_MS_FILTER_TYPE_DECODER_SYNC:
		    MS_PRINT(("|DECODER_SYNC|"));
		    break;

		case E_MS_FILTER_TYPE_DISK_SRC:
		    MS_PRINT(("|  DISKSRC |"));
		    break;
		case E_MS_FILTER_TYPE_POSITIONER:
		    MS_PRINT(("|POSITIONER|"));
		    break;
		case E_MS_FILTER_TYPE_BUFFERPUMP:
		    MS_PRINT(("| BUF_PUMP |"));
		    break;
		case E_MS_FILTER_TYPE_SECURITY:
		    MS_PRINT(("| SECURITY |"));
		    break;
		case E_MS_FILTER_TYPE_VOD_SECURITY:
		    MS_PRINT(("| VOD SEC  |"));
		    break;
		case E_MS_FILTER_TYPE_POSITION_TRACKER:
		    MS_PRINT(("| POS_TRACK|"));
			break;
		case E_MS_FILTER_TYPE_PACER:
		    MS_PRINT(("|  PACER   |"));
		    break;
		case E_MS_FILTER_TYPE_PULL_PACER:
		    MS_PRINT(("|PULL_PACER|"));
		    break;
		case E_MS_FILTER_TYPE_ABRSRC:
		    MS_PRINT(("|ABRSRC|"));
		    break;
		case E_MS_FILTER_TYPE_DISPLAY:
		    MS_PRINT(("| DISPLAY  |"));
		    break;
		case E_MS_FILTER_TYPE_NET_DEST:
		    MS_PRINT(("| NETDEST  |"));
		    break;
		case E_MS_FILTER_TYPE_DISK_DEST:
		    MS_PRINT(("| DISKDEST |"));
		    break;
		case E_MS_FILTER_TYPE_FT_SRC:
		    MS_PRINT(("|  FTSRC   |"));
		    break;
#ifdef ENABLE_BDL
		case E_MS_FILTER_TYPE_BDL:
			MS_PRINT("|   BDL    |");
			break;
#endif /* ENABLE_BDL */
		case E_MS_FILTER_TYPE_DIAGNOSTIC:
		    MS_PRINT(("|DIAGNOSTIC|"));
		    break;
		case E_MS_FILTER_TYPE_DRM_PUSH_FILTER:
			MS_PRINT(("|  DRM_PUSH |"));
			break;
		case E_MS_FILTER_TYPE_DRM_PULL_FILTER:
			MS_PRINT(("|  DRM_PULL |"));
			break;
		case E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER:
		    MS_PRINT(("|  DRM_LICENSE_STORE |"));
		    break;
		case E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER:
                    MS_PRINT(("|  DRM_LICENSE_MGR |"));
                    break;
		case E_MS_FILTER_TYPE_BUFF_DEST:
		    MS_PRINT(("|  BUFF_DEST |"));
		    break;
		case E_MS_FILTER_TYPE_UC_PARSER:
		    MS_PRINT(("|  UC_PARSER |"));
                    break;
		case E_MS_FILTER_TYPE_DECODER_WRITER:
		    MS_PRINT(("|  DECODER_WRITER |"));
                    break;
		case E_MS_FILTER_TYPE_REPEATER:
		    MS_PRINT(("|  REPEATER  |"));
		    break;
#ifdef ENABLE_DYNAMIC
		case E_MS_FILTER_TYPE_ESP:
		    MS_PRINT(("|ESP|"));
		    break;
		case E_MS_FILTER_TYPE_INJECTION_LIMITER:
		    MS_PRINT(("| INJECTION_LIMITER |"));
		    break;		    
#endif /* ENABLE_DYNAMIC */
		default:
		    MS_ASSERT_ZERO("unsupported filter type");
		    break;
	    }

	    /* advance iterator */
	    p_iter = p_iter->GetDest(p_item);
	    if (p_iter != NULL)
	    {
		MS_PRINT((" --> "));
	    }
	    else
	    {
		MS_PRINT(("\n"));
		break;
	    }
	}


	/* print bottom of box */
	p_iter = p_chain_src;
	while (p_iter != NULL)
	{
	    MS_PRINT(("------------"));
	    /* advance iterator */
	    p_iter = p_iter->GetDest(p_item);
	    if (p_iter != NULL)
	    {
		MS_PRINT(("     "));
	    }
	    else
	    {
		MS_PRINT(("\n"));
		break;
	    }
	}
    }
    else /* chain is empty */
    {
	MS_PRINT(("There are no filters in this chain\n"));
    }
}

/* only for debug */
#endif /* TBD */
#endif  /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


/*---------------------------------------------------------------------------*/
MS_STATUS CHAINFCTRY::InitAllFilters(void)
/*!<
  \Description: call all specific filters' init functions

   NOTE: If any filter has extra memory requirements, it should declare them
   during its init using CHAINFCTRY_DeclareExtraMemory.

  \Returns: MS_STATUS_OK, other in case of error (one of the filters' init
  functions failed)
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InitAllFilters");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* initialize all specific filters */
#ifdef USING_DEVICES
    ms_status = DISPLAY_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* USING_DEVICES */

#ifdef ENABLE_PVR   

#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED)  /*  security filter is not used in projects that regular NDS CA is not used */
    ms_status = SECURITY_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_STREAM_TO_NETWORK  */

    ms_status = POSITION_TRACKER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
#if defined (MS_ENABLE_DRM) 
    ms_status = DRM_PUSH_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#if defined (SYSTEM_TYPE_FUSION)	
    ms_status = DRM_PULL_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif
#endif
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
    ms_status = DRM_LICENSE_STORE_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = DRM_LICENSE_MGR_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */

    ms_status = POSITIONER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifdef ENABLE_TRANSCODING
    ms_status = TRANSCODER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK) ;
    
    ms_status = TRANSCODER_EOF_SYNC_FILTER::Init(); 
    MS_XERR_AB(ms_status == MS_STATUS_OK) ;

#endif /*ENABLE_TRANSCODING*/

    ms_status = REMUX_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_PVR */

#ifdef ENABLE_BLOBS_INJECTION
    ms_status = BLOB_INJECTOR_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif
    
#ifdef ENABLE_DIAGNOSTIC_FILTER
    ms_status = DIAGNOSTIC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_DIAGNOSTIC_FILTER */

#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_EXPORT_MOR
    ms_status = BUFF_DEST_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* (MS_STREAM_EXPORT_FUSION || MS_STREAM_EXPORT_MOR) */

#ifdef ENABLE_DISK
    ms_status = DISKSRC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifdef ENABLE_BDL
    ms_status = BDL_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_BDL */
#endif

    ms_status = BUFFERPUMP_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#if defined ENABLE_DISK || defined ENABLE_FT
    ms_status = DISKDEST_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_DISK || ENABLE_FT */

#ifdef ENABLE_FT
    ms_status = FTSRC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = PULL_PACER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

#ifdef ENABLE_ABR
    ms_status = ABRSRC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);    
#endif

#ifdef ENABLE_NETWORK_CLIENT
    ms_status = NETSRC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = VOD_SECURITY_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_NETWORK_CLIENT */

#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE
    ms_status = PULL_NETSRC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_STREAM_FROM_NETWORK || MS_STREAM_IMPORT_FUSION || ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */

#ifdef ENABLE_IPTV_LIVE
    ms_status = PULL_PSI_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /* ENABLE_IPTV_LIVE */


#ifdef ENABLE_STREAM_FROM_NETWORK
    ms_status = STREAMING_SYNC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    ms_status = DECODER_SYNC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif /*ENABLE_STREAM_FROM_NETWORK*/

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    ms_status = PULL_HORIZONTAL_NETSRC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = REPEATER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);    
#endif /*ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK*/

#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = HUB_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

#ifdef ENABLE_MDI_RECORD_SYNC
    ms_status = INDEXING_SYNC_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif

    ms_status = NETDEST_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = PACER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = PMTINJECTOR_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK) ;

    ms_status = RANGE_LIMITER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK) ;

#ifdef MS_FUSION_LEGACY_SUPPORTED
    ms_status = DESCRAMBLER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK) ;
#endif /*MS_FUSION_LEGACY_SUPPORTED*/
#endif /*ENABLE_STREAM_TO_NETWORK*/

#ifdef ENABLE_DYNAMIC
    ms_status = ESP_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = INJECTION_LIMITER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);    
#endif /* ENABLE_DYNAMIC */


#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    ms_status = UC_PARSER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);    
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
    ms_status = DECODER_WRITER_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK); 
#endif
#ifdef ENABLE_DTT
    ms_status = DTT_FILTER::Init();
    MS_XERR_AB(ms_status == MS_STATUS_OK);    
#endif

XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of InitAllFilters */

/*---------------------------------------------------------------------------*/
void CHAINFCTRY::TermAllFilters(void)
/*!<
  \Description: call all specific filters' term functions
\*---------------------------------------------------------------------------*/
{

#ifdef ENABLE_NETWORK_CLIENT
    NETSRC_FILTER::Term();
#endif /* ENABLE_NETWORK_CLIENT */


#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE
    PULL_NETSRC_FILTER::Term();
#endif /* ENABLE_STREAM_FROM_NETWORK || MS_STREAM_IMPORT_FUSION || ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */

#ifdef ENABLE_IPTV_LIVE
    PULL_PSI_FILTER::Term();
#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_STREAM_FROM_NETWORK
    STREAMING_SYNC_FILTER::Term();
    DECODER_SYNC_FILTER::Term();
#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    PULL_HORIZONTAL_NETSRC_FILTER::Term();
#endif /*ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
    HUB_FILTER::Term();
#ifdef ENABLE_MDI_RECORD_SYNC
    INDEXING_SYNC_FILTER::Term();
#endif
    NETDEST_FILTER::Term();
    PACER_FILTER::Term();
    PMTINJECTOR_FILTER::Term();
    RANGE_LIMITER_FILTER::Term();
#ifdef MS_FUSION_LEGACY_SUPPORTED
    DESCRAMBLER_FILTER::Term();
#endif /*MS_FUSION_LEGACY_SUPPORTED*/
#endif /*ENABLE_STREAM_TO_NETWORK*/

#ifdef ENABLE_PVR
    REMUX_FILTER::Term();
#ifdef ENABLE_TRANSCODING
	TRANSCODER_FILTER::Term();
        TRANSCODER_EOF_SYNC_FILTER::Term(); 
#endif /*TRANSCODING!!!*/

    POSITIONER_FILTER::Term();

#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED)  /* security filter is not used in projects that the CA is not NDS */
    SECURITY_FILTER::Term();
#endif 

    POSITION_TRACKER_FILTER::Term();
    
#endif /* ENABLE_PVR */

#ifdef ENABLE_BLOBS_INJECTION
    BLOB_INJECTOR_FILTER::Term();
#endif /* ENABLE_BLOBS_INJECTION */

#ifdef ENABLE_DISK
    DISKSRC_FILTER::Term();

#ifdef ENABLE_BDL
    BDL_FILTER::Term();
#endif /* ENABLE_BDL */
#endif /* ENABLE_DISK */

    BUFFERPUMP_FILTER::Term();

#if defined ENABLE_DISK || defined ENABLE_FT
    DISKDEST_FILTER::Term();
#endif /* ENABLE_DISK || ENABLE_FT */

#ifdef ENABLE_FT
    FTSRC_FILTER::Term();
#endif

#ifdef ENABLE_ABR
    ABRSRC_FILTER::Term();
#endif

#ifdef USING_DEVICES
    DISPLAY_FILTER::Term();
#endif /* USING_DEVICES */

#ifdef ENABLE_DYNAMIC
    ESP_FILTER::Term();
    INJECTION_LIMITER_FILTER::Term();
#endif /* ENABLE_DYNAMIC */
    
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    UC_PARSER_FILTER::Term();
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
    DECODER_WRITER_FILTER::Term();
#endif
return;
}

/*---------------------------------------------------------------------------*/
void CHAINFCTRY::InitFilterSizesArray(void)
/*!<
  \Description: Init the static array containing each filter's size .

   NOTE: The FiltersSizeArray is not inited statically (based on the order of
   E_MS_FILTER_TYPE) in order to avoid mistakes due to changes in the enum,
   while forgetting to update FiltersSizeArray appropriately
\*---------------------------------------------------------------------------*/

{
    MS_FILTER_TYPE filter;

    for(filter=E_MS_FILTER_TYPE_UNDEFINED; filter<E_MS_FILTER_TYPE_LAST; filter=(MS_FILTER_TYPE)((int)filter+1))
    {
	m_filtersSizeArray[filter] = ILLEGAL_FILTER_SIZE;
    }
#ifdef ENABLE_PVR
    m_filtersSizeArray[E_MS_FILTER_TYPE_REMUX]         = sizeof(REMUX_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_DISK_SRC]      = sizeof(DISKSRC_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_POSITIONER]    = sizeof(POSITIONER_FILTER);
#ifdef ENABLE_TRANSCODING
    m_filtersSizeArray[E_MS_FILTER_TYPE_TRANSCODER]    = sizeof(TRANSCODER_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC]    = sizeof(TRANSCODER_EOF_SYNC_FILTER);
    
#endif /* ENABLE_TRANSCODING */
#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED)  /* security filter is not used in projects that the CA is not NDS */
    m_filtersSizeArray[E_MS_FILTER_TYPE_SECURITY]      = sizeof(SECURITY_FILTER);
#endif

    m_filtersSizeArray[E_MS_FILTER_TYPE_POSITION_TRACKER] = sizeof(POSITION_TRACKER_FILTER);

#if defined (MS_ENABLE_DRM) 
    m_filtersSizeArray[E_MS_FILTER_TYPE_DRM_PUSH_FILTER]               = sizeof(DRM_PUSH_FILTER);
#if  defined (SYSTEM_TYPE_FUSION)	
    m_filtersSizeArray[E_MS_FILTER_TYPE_DRM_PULL_FILTER]               = sizeof(DRM_PULL_FILTER);
#endif
#endif
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
    m_filtersSizeArray[E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER]      = sizeof(DRM_LICENSE_STORE_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER]      = sizeof(DRM_LICENSE_MGR_FILTER);
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
    m_filtersSizeArray[E_MS_FILTER_TYPE_DISK_DEST]     = sizeof(DISKDEST_FILTER);
#endif /* ENABLE_PVR */

#ifdef ENABLE_BLOBS_INJECTION
    m_filtersSizeArray[E_MS_FILTER_TYPE_BLOB_INJECTOR]     = sizeof(BLOB_INJECTOR_FILTER);
#endif /* ENABLE_BLOBS_INJECTION */

#ifdef ENABLE_BDL
    m_filtersSizeArray[E_MS_FILTER_TYPE_BDL]      = sizeof(BDL_FILTER);
#endif /* ENABLE_BDL */
#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE
    m_filtersSizeArray[E_MS_FILTER_TYPE_PULL_NET_SRC]  = sizeof(PULL_NETSRC_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_STREAMING_SYNC]  = sizeof(STREAMING_SYNC_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_DECODER_SYNC]  = sizeof(DECODER_SYNC_FILTER);
    
#endif /*ENABLE_STREAM_FROM_NETWORK*/

#ifdef ENABLE_IPTV_LIVE
    m_filtersSizeArray[E_MS_FILTER_TYPE_PULL_PSI]  = sizeof(PULL_PSI_FILTER);
#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    m_filtersSizeArray[E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC]  = sizeof(PULL_HORIZONTAL_NETSRC_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_REPEATER] = sizeof(REPEATER_FILTER);
#endif /*ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK*/

#ifdef ENABLE_STREAM_TO_NETWORK
    m_filtersSizeArray[E_MS_FILTER_TYPE_HUB]           = sizeof(HUB_FILTER);
#ifdef ENABLE_MDI_RECORD_SYNC
    m_filtersSizeArray[E_MS_FILTER_TYPE_INDEXING_SYNC] = sizeof(INDEXING_SYNC_FILTER);
#endif
    m_filtersSizeArray[E_MS_FILTER_TYPE_NET_DEST]      = sizeof(NETDEST_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_PACER]         = sizeof(PACER_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_PMTINJECTOR]    = sizeof(PMTINJECTOR_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER]    = sizeof(RANGE_LIMITER_FILTER);
#ifdef MS_FUSION_LEGACY_SUPPORTED
    m_filtersSizeArray[E_MS_FILTER_TYPE_DESCRAMBLER]    = sizeof(DESCRAMBLER_FILTER);
#endif /*MS_FUSION_LEGACY_SUPPORTED */
#endif /*ENABLE_STREAM_FROM_NETWORK */

    m_filtersSizeArray[E_MS_FILTER_TYPE_BUFFERPUMP]    = sizeof(BUFFERPUMP_FILTER);

    m_filtersSizeArray[E_MS_FILTER_TYPE_DISPLAY]       = sizeof(DISPLAY_FILTER);
#ifdef ENABLE_FT
    m_filtersSizeArray[E_MS_FILTER_TYPE_FT_SRC]        = sizeof(FTSRC_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_PULL_PACER]    = sizeof(PULL_PACER_FILTER); 
#endif /* ENABLE_FT */

#ifdef ENABLE_ABR
    m_filtersSizeArray[E_MS_FILTER_TYPE_ABRSRC] = sizeof(ABRSRC_FILTER);    
#endif /* ENABLE_ABR */

#ifdef ENABLE_DIAGNOSTIC_FILTER
    m_filtersSizeArray[E_MS_FILTER_TYPE_DIAGNOSTIC]    = sizeof(DIAGNOSTIC_FILTER);
#endif /* ENABLE_DIAGNOSTIC_FILTER */
#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_EXPORT_MOR
    m_filtersSizeArray[E_MS_FILTER_TYPE_BUFF_DEST]      = sizeof(BUFF_DEST_FILTER);
#endif /* (MS_STREAM_EXPORT_FUSION || MS_STREAM_EXPORT_MOR) */
#ifdef ENABLE_DYNAMIC
    m_filtersSizeArray[E_MS_FILTER_TYPE_ESP]           = sizeof(ESP_FILTER);
    m_filtersSizeArray[E_MS_FILTER_TYPE_INJECTION_LIMITER] = sizeof(INJECTION_LIMITER_FILTER);
#endif /* ENABLE_DYNAMIC */
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
    m_filtersSizeArray[E_MS_FILTER_TYPE_UC_PARSER] = sizeof(UC_PARSER_FILTER);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
    
#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
	m_filtersSizeArray[E_MS_FILTER_TYPE_DECODER_WRITER] = sizeof(DECODER_WRITER_FILTER);
#endif

#ifdef ENABLE_DTT
    m_filtersSizeArray[E_MS_FILTER_TYPE_DTT] = sizeof(DTT_FILTER);
#endif

    return;
}

MS_STATUS CHAINFCTRY::MapXConToFilterDescForCreation(_in_  MS_XCON_TYPE                                   xcon_type,
						     _in_  MS_CONNECTION_ENCRYPTION_TYPE                  encryption_type,
						     _out_ int                                           *p_num_descs,
						     _out_ FILTER_DESCRIPTION                           **pp_filter_descs)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MapXConToFilterDescForCreation"); 
    MS_STATUS ms_status = MS_STATUS_ERROR ; 

    ms_status = MapXConToFilterDesc(xcon_type, p_num_descs, pp_filter_descs); 
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if ( MS_XCON_TYPE_LOCAL_PLAYBACK == xcon_type) 
    {
	if ( encryption_type == MS_CONNECTION_ENCRYPTION_TYPE_CA)
	{
	    *pp_filter_descs = LocalPlaybackFiltersCAOnly;
	    *p_num_descs = sizeof(LocalPlaybackFiltersCAOnly)/sizeof(FILTER_DESCRIPTION);  
	    
	}
	else if ( encryption_type == MS_CONNECTION_ENCRYPTION_TYPE_DRM)
	{
	    *pp_filter_descs = LocalPlaybackFiltersDRMOnly;
	    *p_num_descs = sizeof(LocalPlaybackFiltersDRMOnly)/sizeof(FILTER_DESCRIPTION);  
	}
	else
	{
	    XDEBUG_ASSERT_ZERO("undefined encryption type"); 
	    XERR_RAISE(ms_status, MS_STATUS_ERROR); 
	}
    }
#ifdef SYSTEM_TYPE_FUSION /* Evolution uses a profiled TranscodeDrmContentToNetworkFilters */
    else if ( MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET == xcon_type) 
    {
	if ( encryption_type == MS_CONNECTION_ENCRYPTION_TYPE_CA)
	{
	    *pp_filter_descs = TranscodeCAContentToNetworkFilters;
	    *p_num_descs = sizeof(TranscodeCAContentToNetworkFilters)/sizeof(FILTER_DESCRIPTION);  
	    
	}
	else if ( encryption_type == MS_CONNECTION_ENCRYPTION_TYPE_DRM)
	{
	    *pp_filter_descs = TranscodeDrmContentToNetworkFilters;
	    *p_num_descs = sizeof(TranscodeDrmContentToNetworkFilters)/sizeof(FILTER_DESCRIPTION);  
	}
	else
	{
	    XDEBUG_ASSERT_ZERO("undefined encryption type"); 
	    XERR_RAISE(ms_status, MS_STATUS_ERROR); 
	}
    }
#endif
    else
    {
    }

XDEBUG_EXIT_POINT:
    return ms_status ;
}

MS_STATUS CHAINFCTRY::MapXConToFilterDesc(_in_  MS_XCON_TYPE   xcon_type,
					  _out_ int            *p_num_descs,
					  _out_ FILTER_DESCRIPTION **pp_filter_descs)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MapXConToFilterDesc");
    MS_STATUS ms_status = MS_STATUS_OK;

    *p_num_descs = 0;
    *pp_filter_descs = NULL;

    switch (xcon_type)
    {
#ifdef ENABLE_PVR
        case MS_XCON_TYPE_LOCAL_RECORD:
            *pp_filter_descs = LocalRecordFilters;
            *p_num_descs = sizeof(LocalRecordFilters)/sizeof(FILTER_DESCRIPTION);
            break;

	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    *pp_filter_descs = LocalPlaybackFilters;
	    *p_num_descs = sizeof(LocalPlaybackFilters)/sizeof(FILTER_DESCRIPTION);  
            break;

#endif

#ifdef ENABLE_BDL
        case MS_XCON_TYPE_LOCAL_BDL_RECORD:
            *pp_filter_descs = LocalBDLRecordFilters;
            *p_num_descs = sizeof(LocalBDLRecordFilters)/sizeof(FILTER_DESCRIPTION);
            break;
#endif /* ENABLE_BDL */

#ifdef ENABLE_STREAM_FROM_NETWORK
	case MS_XCON_TYPE_STREAM_FROM_NETWORK:
	    *pp_filter_descs = StreamFromNetworkFilters;
	    *p_num_descs = sizeof(StreamFromNetworkFilters)/sizeof(FILTER_DESCRIPTION);
             break;
#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_UDP_CLIENT
	case MS_XCON_TYPE_UDP_CLIENT:
	case MS_XCON_TYPE_UDP_TO_DEMUX:
	    *pp_filter_descs = UDPClientFilters;
	    *p_num_descs = sizeof(UDPClientFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#endif /* ENABLE_UDP_CLIENT */

#ifdef ENABLE_IPTV_LIVE
        case MS_XCON_TYPE_IPTV_LIVE:
            *pp_filter_descs = IptvLiveFilters;
            *p_num_descs = sizeof(IptvLiveFilters)/sizeof(FILTER_DESCRIPTION);
            break;
	case MS_XCON_TYPE_IPTV_RECORD:
            *pp_filter_descs = IPTVRecordFilters;
            *p_num_descs = sizeof(IPTVRecordFilters)/sizeof(FILTER_DESCRIPTION);
            break;
#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_STREAM_TO_NETWORK
	case MS_XCON_TYPE_PLAYBACK_TO_NETWORK:
	    *pp_filter_descs = PlaybackToNetworkFilters;
	    *p_num_descs = sizeof(PlaybackToNetworkFilters)/sizeof(FILTER_DESCRIPTION);
             break;

#ifdef MS_FUSION_LEGACY_SUPPORTED
	case MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK:
	    *pp_filter_descs = PlaybackCAToNetworkFilters;
	    *p_num_descs = sizeof(PlaybackCAToNetworkFilters)/sizeof(FILTER_DESCRIPTION);
             break;
#endif

	case MS_XCON_TYPE_LIVE_TO_NET:
	    *pp_filter_descs = LiveToNetFilters;
	    *p_num_descs = sizeof(LiveToNetFilters)/sizeof(FILTER_DESCRIPTION);
	    break;

	case MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET:
	    *pp_filter_descs = TranscodeToNetworkFilters;
	    *p_num_descs = sizeof(TranscodeToNetworkFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#endif

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
	case MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER:
	    *pp_filter_descs = PlaybackFromHorizontalNetworkFilters;
	    *p_num_descs = sizeof(PlaybackFromHorizontalNetworkFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#endif

	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    *pp_filter_descs = PlaybackToNetFilters;
	    *p_num_descs = sizeof(PlaybackToNetFilters)/sizeof(FILTER_DESCRIPTION);
             break;

#ifdef MS_ENABLE_PLAY_FROM_NON_TS	    
	case MS_XCON_TYPE_PLAY_USER_CONTENT:
	    *pp_filter_descs = UserContentPlaybackFilters;
	    *p_num_descs = sizeof(UserContentPlaybackFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

	case MS_XCON_TYPE_DISK_COPY:
            *pp_filter_descs = DiskCopyFilters;
            *p_num_descs = sizeof(DiskCopyFilters)/sizeof(FILTER_DESCRIPTION);
	    break;

#ifdef ENABLE_FT
	case MS_XCON_TYPE_FILE_TRANSFER:
	    *pp_filter_descs = FileTransferFilters;
	    *p_num_descs = sizeof(FileTransferFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#endif

	case MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE:
	case MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD:
	    *pp_filter_descs = AdaptiveBitrateLiveFilters;
	    *p_num_descs = sizeof(AdaptiveBitrateLiveFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD:
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE:
	    *pp_filter_descs = SmoothStreamingVodFilters;
	    *p_num_descs = sizeof(SmoothStreamingVodFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
	case MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD:
	    *pp_filter_descs = SmoothStreamingSegmentedDownloadFilters;
	    *p_num_descs = sizeof(SmoothStreamingSegmentedDownloadFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
        case MS_XCON_TYPE_SERVER_EXPORT:
            *pp_filter_descs = StreamExportFilters;
            *p_num_descs = sizeof(StreamExportFilters)/sizeof(FILTER_DESCRIPTION);
            break;

        case MS_XCON_TYPE_CLIENT_IMPORT:
            *pp_filter_descs = StreamImportFilters;
            *p_num_descs = sizeof(StreamImportFilters)/sizeof(FILTER_DESCRIPTION);
            break;
	    
	case MS_XCON_TYPE_IP_CLIENT_VOD:
	    XDEBUG_ASSERT_ZERO("MS_XCON_TYPE_IP_CLIENT_VOD is obsolete. It should be replaced "
			       "with MS_XCON_TYPE_UDP_CLIENT - currently done silently at ms.c");
	    break;
	    
	case MS_XCON_TYPE_LOCAL_LIVE:
		*pp_filter_descs = LocalLiveFilters;
		*p_num_descs =
			sizeof(LocalLiveFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#ifdef ENABLE_DTT
	case MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX:
	    *pp_filter_descs = DTTFilters;
	    *p_num_descs =
		sizeof(DTTFilters)/sizeof(FILTER_DESCRIPTION);
	    break;
#endif
	case MS_XCON_TYPE_SERVER_LIVE:
	    MS_ASSERT_ZERO("server live chain not implemented yet...");
	    *p_num_descs = 0;
	    break;

	case MS_XCON_TYPE_INVALID:
	case MS_XCON_TYPE_LAST:
	default:
            /*MS_ASSERT_ZERO("Unknown xconnection type");*/
            break;
    }

    if (*pp_filter_descs == NULL)
    {
	XDEBUG_WARN1_0("Couldn't find filters chain to match the xcon type.");
	return MS_STATUS_ERROR;
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS CHAINFCTRY::LoadCapabilities(void)
/*!<
  \Description: Loads the capabilities of the STB. i.e - how many xconnections
   of each type can run simultaneously on this STB
  \Returns: MS_STATUS_OK, other in case of error
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadCapabilities");
    MS_STATUS ms_status = MS_STATUS_OK;   
    XLONG num_substitution;


    /* init capabilities array */
    memset(m_capabilities, 0, sizeof(m_capabilities));

    /* Loading Box's Capabilities */

    /* load MaxLocalPlayBacks */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalPlaybacks",
					       &m_capabilities[MS_XCON_TYPE_LOCAL_PLAYBACK]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_LOCAL_PLAYBACK] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalRecordings",
					       &m_capabilities[MS_XCON_TYPE_LOCAL_RECORD]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_LOCAL_RECORD] >= 0);

    /* 
       load MAX_SUBSTITUTED_PLAYBACKS  TBD it should be loaded from : 
       SYSTEMCOMMON_F42.2.REL.0_SYSTEMCOMMON_MAIN_WP408	\
    */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MAX_SUBSTITUTED_PLAYBACKS",
					       &num_substitution);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(num_substitution >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalBDLRecordingsFromTotal", 
		       &m_capabilities[MS_XCON_TYPE_LOCAL_BDL_RECORD]);
    MS_XERR_AB(ms_status == MS_STATUS_OK)
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_LOCAL_BDL_RECORD] >= 0);

    /* load MaxStreamsFromNetwork */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxStreamsFromNetwork",
					       &m_capabilities[MS_XCON_TYPE_STREAM_FROM_NETWORK]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_STREAM_FROM_NETWORK] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxUDPClients",
					       &m_capabilities[MS_XCON_TYPE_UDP_CLIENT]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_UDP_CLIENT] >= 0);
    /* using the same value */
    m_capabilities[MS_XCON_TYPE_UDP_TO_DEMUX] = m_capabilities[MS_XCON_TYPE_UDP_CLIENT];

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxPlaybacksFromHorizontalNetwork",
					       &m_capabilities[MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxPlaybacksToNetwork",
					       &m_capabilities[MS_XCON_TYPE_PLAYBACK_TO_NETWORK]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_PLAYBACK_TO_NETWORK] >= 0);


#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxPlaybacksToNetwork",
					       &m_capabilities[MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK] >= 0);
#else
    m_capabilities[MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK] = 0;
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLiveToNetwork",
					       &m_capabilities[MS_XCON_TYPE_LIVE_TO_NET]);   
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_LIVE_TO_NET] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxTranscodePlaybacksToNetwork",
					       &m_capabilities[MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxFileTransfers",
		     &m_capabilities[MS_XCON_TYPE_FILE_TRANSFER]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_FILE_TRANSFER] >= 0);
    
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxAdaptiveBitrateLives",
					       &m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE] >= 0);
	      
    /* using the same config values for ABR live and VOD */
    m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD] = m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE];

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxSmoothStreamingVods",
					       &m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxSegmentedDownloads",
					       &m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    MS_ASSERT((m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD] >= 0));

    m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_LIVE] = m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD];

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxServersStreamExport",
					       &m_capabilities[MS_XCON_TYPE_SERVER_EXPORT]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_SERVER_EXPORT] >= 0);
    
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxClientStreamImport",
					       &m_capabilities[MS_XCON_TYPE_CLIENT_IMPORT]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_CLIENT_IMPORT] >= 0);
    
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxUserContentPlaybacks",
					       &m_capabilities[MS_XCON_TYPE_PLAY_USER_CONTENT]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_PLAY_USER_CONTENT] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxDTTConnections",
					       &m_capabilities[MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalIPTVLive",
                                               &m_capabilities[MS_XCON_TYPE_IPTV_LIVE]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_IPTV_LIVE] >= 0);

    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxIPTVRecord",
                                               &m_capabilities[MS_XCON_TYPE_IPTV_RECORD]);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(m_capabilities[MS_XCON_TYPE_IPTV_RECORD] >= 0);


    /* Following connection types are not supported. No need to read from config file. */
    m_capabilities[MS_XCON_TYPE_SERVER_PLAYBACK] = 0;
    m_capabilities[MS_XCON_TYPE_CLIENT_VOD] = 0;
    m_capabilities[MS_XCON_TYPE_DISK_COPY] = 0;    
    
    /* for connection types which are only enabled under define, warn if define is not set and 
       capabilities in the config file has positive value. In addition set capability to 0. */

#ifndef ENABLE_PVR
    if (m_capabilities[MS_XCON_TYPE_LOCAL_PLAYBACK] > 0)
    {
	XDEBUG_WARN1_1("ENABLE_PVR is not defined but MaxLocalPlaybacks is set to %d. Overiding to zero.", 
		       m_capabilities[MS_XCON_TYPE_LOCAL_PLAYBACK]);
    }

    if (m_capabilities[MS_XCON_TYPE_LOCAL_RECORD] > 0)
    {
	XDEBUG_WARN1_1("ENABLE_PVR is not defined but MaxLocalRecordings is set to %d. Overiding to zero.", 
		       m_capabilities[MS_XCON_TYPE_LOCAL_RECORD]);
    }
    m_capabilities[MS_XCON_TYPE_LOCAL_PLAYBACK] = 0;
    m_capabilities[MS_XCON_TYPE_LOCAL_RECORD] = 0;
#endif
    
#ifdef ENABLE_DYNAMIC
    MS_ASSERT(num_substitution >= 0);
    m_capabilities[MS_XCON_TYPE_LOCAL_PLAYBACK] += num_substitution;
#else
    if( num_substitution > 0)
    {
	XDEBUG_WARN1_1("ENABLE_DYNAMIC is not defined but MAX_SUBSTITUTED_PLAYBACKS is set to %d. Overiding to zero.",
		       num_substitution);
    }    
#endif

    
#ifndef ENABLE_BDL
    if (m_capabilities[MS_XCON_TYPE_LOCAL_BDL_RECORD] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_BDL is not defined but MaxLocalBDLRecordingsFromTotal is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_LOCAL_BDL_RECORD]);
    }
    m_capabilities[MS_XCON_TYPE_LOCAL_BDL_RECORD] = 0;
#endif /* ENABLE_BDL */

#ifndef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
    if (m_capabilities[MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER] > 0)
    {
	XDEBUG_WARN1_1("ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK is not defined but MaxPlaybacksFromHorizontalNetwork is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER]);
    }
    m_capabilities[MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER]=0;
#endif

    /* load MaxFileTransfers */
#ifndef ENABLE_FT
    if (m_capabilities[MS_XCON_TYPE_FILE_TRANSFER] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_FT is not defined but MaxFileTransfers is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_FILE_TRANSFER]);
    }
    m_capabilities[MS_XCON_TYPE_FILE_TRANSFER]=0;
#endif


#ifndef ENABLE_ABR
    if (m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_ABR is not defined but MaxAdaptiveBitrateLives is set to %d. Overiding both ABR live and ABR vod to zero.",
		       m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE]);
    }
    m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE]=0;
    m_capabilities[MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD]=0;
#endif    

#ifndef ENABLE_SMOOTH_STREAMING
    if (m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_SMOOTH_STREAMING is not defined but MaxSegmenedDownloads is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD]);
    }
    m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_SEGMENTED_DOWNLOAD]=0;

    if (m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_SMOOTH_STREAMING is not defined but MaxSmoothStreamingVods is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD]);
    }
    m_capabilities[MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD]=0;
#endif

#ifndef MS_STREAM_EXPORT_FUSION 
#ifndef MS_STREAM_EXPORT_MOR
    if(m_capabilities[MS_XCON_TYPE_SERVER_EXPORT] > 0)
    {
        XDEBUG_WARN1_1("MS_STREAM_EXPORT_FUSION and MS_STREAM_EXPORT_MOR are not defined but MaxServersStreamExport is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_SERVER_EXPORT]);
    }
    m_capabilities[MS_XCON_TYPE_SERVER_EXPORT]=0;
#endif
#endif

#ifndef MS_STREAM_IMPORT_FUSION
    if(m_capabilities[MS_XCON_TYPE_CLIENT_IMPORT] > 0)
    {
        XDEBUG_WARN1_1("MS_STREAM_IMPORT_FUSION is not defined but MaxClientStreamImport is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_CLIENT_IMPORT]);
    }
    m_capabilities[MS_XCON_TYPE_CLIENT_IMPORT]=0;
#endif

#ifndef MS_ENABLE_PLAY_FROM_NON_TS
    if(m_capabilities[MS_XCON_TYPE_PLAY_USER_CONTENT] > 0)
    {
        XDEBUG_WARN1_1("MS_ENABLE_PLAY_FROM_NON_TS  is not defined but MaxUserContentPlaybacks is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_PLAY_USER_CONTENT]);
    }
    m_capabilities[MS_XCON_TYPE_PLAY_USER_CONTENT] = 0;
#endif

#ifndef ENABLE_DTT
    if(m_capabilities[MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_DTT is not defined but MaxDTTConnections is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX]);
    }
    m_capabilities[MS_XCON_TYPE_STREAM_USBTUNER_TO_DEMUX] = 0;
#endif

#ifndef ENABLE_IPTV_LIVE
    if(m_capabilities[MS_XCON_TYPE_IPTV_LIVE] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_IPTV_LIVE is not defined but MaxLocalIPTVLive is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_IPTV_LIVE]);
    }
    m_capabilities[MS_XCON_TYPE_IPTV_LIVE] = 0;

    if(m_capabilities[MS_XCON_TYPE_IPTV_RECORD] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_IPTV_LIVE is not defined but MaxIPTVRecord is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_IPTV_RECORD]);
    }
    m_capabilities[MS_XCON_TYPE_IPTV_RECORD] = 0;
#endif

#ifndef ENABLE_STREAM_TO_NETWORK
    if(m_capabilities[MS_XCON_TYPE_PLAYBACK_TO_NETWORK] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_STREAM_TO_NETWORK is not defined but MaxPlaybacksToNetwork is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_PLAYBACK_TO_NETWORK]);
    }
    m_capabilities[MS_XCON_TYPE_PLAYBACK_TO_NETWORK] = 0;
    m_capabilities[MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK] = 0;

    if(m_capabilities[MS_XCON_TYPE_LIVE_TO_NET] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_STREAM_TO_NETWORK is not defined but MaxLiveToNetwork is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_LIVE_TO_NET]);
    }
    m_capabilities[MS_XCON_TYPE_LIVE_TO_NET] = 0;

    if(m_capabilities[MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_STREAM_TO_NETWORK is not defined but MaxTranscodePlaybacksToNetwork is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET]);
    }
    m_capabilities[MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET] = 0;
#endif

#ifndef ENABLE_UDP_CLIENT
    if(m_capabilities[MS_XCON_TYPE_UDP_CLIENT] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_STREAM_TO_NETWORK is not defined but MaxUDPClients is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_UDP_CLIENT]);
    }
    m_capabilities[MS_XCON_TYPE_UDP_CLIENT] = 0;

    if(m_capabilities[MS_XCON_TYPE_UDP_TO_DEMUX] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_STREAM_TO_NETWORK is not defined but MaxUDPClients is set to %d. Overiding to zero.",
                       m_capabilities[MS_XCON_TYPE_UDP_TO_DEMUX]);
    }
    m_capabilities[MS_XCON_TYPE_UDP_TO_DEMUX] = 0;
#endif

#ifndef ENABLE_STREAM_FROM_NETWORK
    if(m_capabilities[MS_XCON_TYPE_STREAM_FROM_NETWORK] > 0)
    {
        XDEBUG_WARN1_1("ENABLE_STREAM_FROM_NETWORK is not defined but MaxStreamsFromNetwork is set to %d. Overiding to zero.",
		       m_capabilities[MS_XCON_TYPE_STREAM_FROM_NETWORK]);
    }
    m_capabilities[MS_XCON_TYPE_STREAM_FROM_NETWORK] = 0;
#endif

XDEBUG_EXIT_POINT:
   return ms_status;
}


void CHAINFCTRY::InitSingleFilterDescList(FILTER_DESCRIPTION *desc, int num_elems)
{
    int i;

    for (i=0; i< num_elems; i++)
    {
	desc[i].p_filter_instance = NULL;
	if(desc[i].prev_id == FILTER_DESC_PREV_ID_DEFAULT)
	{
	    desc[i].prev_id = i-1;
	}
    }
}

void CHAINFCTRY::InitFilterDescriptions(void)
{
    InitSingleFilterDescList(LocalRecordFilters, sizeof(LocalRecordFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(LocalPlaybackFilters, sizeof(LocalPlaybackFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(LocalPlaybackFiltersCAOnly, sizeof(LocalPlaybackFiltersCAOnly)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(LocalPlaybackFiltersDRMOnly, sizeof(LocalPlaybackFiltersDRMOnly)/sizeof(FILTER_DESCRIPTION));


#ifdef ENABLE_BDL
    InitSingleFilterDescList(LocalBDLRecordFilters, sizeof(LocalBDLRecordFilters)/sizeof(FILTER_DESCRIPTION));
#endif /* ENABLE_BDL */

    InitSingleFilterDescList(StreamExportFilters, sizeof(StreamExportFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(StreamImportFilters, sizeof(StreamImportFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(PlaybackToNetFilters, sizeof(PlaybackToNetFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(DiskCopyFilters, sizeof(DiskCopyFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(FileTransferFilters, sizeof(FileTransferFilters)/sizeof(FILTER_DESCRIPTION));    
    InitSingleFilterDescList(ClientVODFilters, sizeof(ClientVODFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(UserContentPlaybackFilters, sizeof(UserContentPlaybackFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(StreamFromNetworkFilters, sizeof(StreamFromNetworkFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(UDPClientFilters, sizeof(UDPClientFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(IPTVRecordFilters, sizeof(IPTVRecordFilters)/sizeof(FILTER_DESCRIPTION));

#ifdef ENABLE_IPTV_LIVE
    InitSingleFilterDescList(IptvLiveFilters, sizeof(IptvLiveFilters)/sizeof(FILTER_DESCRIPTION));
#endif /* ENABLE_IPTV_LIVE */

    InitSingleFilterDescList(PlaybackFromHorizontalNetworkFilters, sizeof(PlaybackFromHorizontalNetworkFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(PlaybackToNetworkFilters, sizeof(PlaybackToNetworkFilters)/sizeof(FILTER_DESCRIPTION));
#if defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED)
    InitSingleFilterDescList(PlaybackCAToNetworkFilters, sizeof(PlaybackCAToNetworkFilters)/sizeof(FILTER_DESCRIPTION));
#endif /* defined(ENABLE_STREAM_TO_NETWORK) && defined(MS_FUSION_LEGACY_SUPPORTED) */
    InitSingleFilterDescList(LiveToNetFilters, sizeof(LiveToNetFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(LocalLiveFilters, sizeof(LocalLiveFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(AdaptiveBitrateLiveFilters, sizeof(AdaptiveBitrateLiveFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(SmoothStreamingVodFilters, sizeof(SmoothStreamingVodFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(SmoothStreamingSegmentedDownloadFilters, sizeof(SmoothStreamingSegmentedDownloadFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(TranscodeToNetworkFilters, sizeof(TranscodeToNetworkFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(TranscodeCAContentToNetworkFilters, sizeof(TranscodeCAContentToNetworkFilters)/sizeof(FILTER_DESCRIPTION));
    InitSingleFilterDescList(TranscodeDrmContentToNetworkFilters, sizeof(TranscodeDrmContentToNetworkFilters)/sizeof(FILTER_DESCRIPTION));
#ifdef ENABLE_DTT
    InitSingleFilterDescList(DTTFilters,sizeof(DTTFilters)/sizeof(FILTER_DESCRIPTION));
#endif
}

/*---------------------------------------------------------------------------*/
XULONG CHAINFCTRY::GetFilterSize(_in_ MS_FILTER_TYPE filter_type)
/*!<
  \Description: get the size in bytes of the filter
  \Parameters:
  \- filter_type: enum type of the filter
  \Returns: the size in bytes of the given filter, or ILLEGAL_FILTER_SIZE
  in case of error
\*---------------------------------------------------------------------------*/
{
    if ((filter_type >= E_MS_FILTER_TYPE_LAST) ||
	(filter_type <= E_MS_FILTER_TYPE_UNDEFINED))
    {
	return ILLEGAL_FILTER_SIZE;
    }
    return m_filtersSizeArray[filter_type];
}

/*---------------------------------------------------------------------------*/
MS_STATUS CHAINFCTRY::FiltersDeclareMemory(_in_ MS_FILTER_TYPE filter_type, _in_ int num_instances)
/*!<
  \Description: Allow each filter type to declare the memory it will need internally.
  \Returns: MS_STATUS_OK, other in case of error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FiltersDeclareMemory");

    MS_STATUS ms_status = MS_STATUS_OK;

    switch(filter_type)
    {
#ifdef ENABLE_PVR
	case E_MS_FILTER_TYPE_REMUX:
	    ms_status = REMUX_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_DISK_SRC:
	    ms_status = DISKSRC_FILTER::DeclareMemory(num_instances);
	    break;
#if !defined(ENABLE_SECONDARY_SCRAMBLING) || defined(MS_FUSION_LEGACY_SUPPORTED)  /* security filter is not used in projects that the CA is not NDS
										     and then the position_tracker added to the chain*/       
	case E_MS_FILTER_TYPE_SECURITY:
	    ms_status = SECURITY_FILTER::DeclareMemory(num_instances);
	    break;
#endif 
	case E_MS_FILTER_TYPE_POSITION_TRACKER:
	    ms_status = POSITION_TRACKER_FILTER::DeclareMemory(num_instances);
	    break;


	case E_MS_FILTER_TYPE_DISK_DEST:
	    ms_status = DISKDEST_FILTER::DeclareMemory(num_instances);
	    break;	    	    

	case E_MS_FILTER_TYPE_POSITIONER:
	    ms_status = POSITIONER_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_PVR */

#ifdef ENABLE_TRANSCODING
	case E_MS_FILTER_TYPE_TRANSCODER:
	    ms_status = TRANSCODER_FILTER::DeclareMemory(num_instances);
	    break;
        case E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC:
	    ms_status = TRANSCODER_EOF_SYNC_FILTER::DeclareMemory(num_instances);
            break; 
#endif /* ENABLE_TRANSCODING*/

#ifdef ENABLE_BLOBS_INJECTION
	case E_MS_FILTER_TYPE_BLOB_INJECTOR:
	    ms_status = BLOB_INJECTOR_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_BLOBS_INJECTION */
	    
#if defined ENABLE_STREAM_FROM_NETWORK || defined MS_STREAM_IMPORT_FUSION || defined ENABLE_UDP_CLIENT || defined ENABLE_IPTV_LIVE
	case E_MS_FILTER_TYPE_PULL_NET_SRC:
	    ms_status = PULL_NETSRC_FILTER::DeclareMemory(num_instances);
	    break;
#endif /*ENABLE_STREAM_FROM_NETWORK || MS_STREAM_IMPORT_FUSION || ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */

#ifdef ENABLE_IPTV_LIVE
	case E_MS_FILTER_TYPE_PULL_PSI:
	    ms_status = PULL_PSI_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_IPTV_LIVE */

#ifdef ENABLE_STREAM_FROM_NETWORK
	case E_MS_FILTER_TYPE_STREAMING_SYNC:
	    ms_status = STREAMING_SYNC_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_DECODER_SYNC:
	    ms_status = DECODER_SYNC_FILTER::DeclareMemory(num_instances);
	    break;
	    
#endif /* ENABLE_STREAM_FROM_NETWORK */

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
	case E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC:
	    ms_status = PULL_HORIZONTAL_NETSRC_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_REPEATER:
	    ms_status = REPEATER_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK */

#ifdef ENABLE_STREAM_TO_NETWORK
	case E_MS_FILTER_TYPE_HUB:
	    ms_status = HUB_FILTER::DeclareMemory(num_instances);
	    break;
#ifdef ENABLE_MDI_RECORD_SYNC
	case E_MS_FILTER_TYPE_INDEXING_SYNC:
	    ms_status = INDEXING_SYNC_FILTER::DeclareMemory(num_instances);
	    break;
#endif
	case E_MS_FILTER_TYPE_NET_DEST:
	    ms_status = NETDEST_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_PACER:
	    ms_status = PACER_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_PMTINJECTOR:
	    ms_status = PMTINJECTOR_FILTER::DeclareMemory(num_instances);
	    break;
        case E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER:
            ms_status = RANGE_LIMITER_FILTER::DeclareMemory(num_instances);
            break;
        case E_MS_FILTER_TYPE_DESCRAMBLER:
#ifdef MS_FUSION_LEGACY_SUPPORTED
            ms_status = DESCRAMBLER_FILTER::DeclareMemory(num_instances);
#endif /* MS_FUSION_LEGACY_SUPPORTED */
            break;
#endif /* ENABLE_STREAM_TO_NETWORK */
	    
	case E_MS_FILTER_TYPE_BUFFERPUMP:
	    ms_status = BUFFERPUMP_FILTER::DeclareMemory(num_instances);
	    break;
	
#if defined (MS_ENABLE_DRM) 
	case E_MS_FILTER_TYPE_DRM_PUSH_FILTER:
	    ms_status = DRM_PUSH_FILTER::DeclareMemory(num_instances);
	    break;
#if defined (SYSTEM_TYPE_FUSION)		
	case E_MS_FILTER_TYPE_DRM_PULL_FILTER:
	    ms_status = DRM_PULL_FILTER::DeclareMemory(num_instances);
	    break;
#endif
#endif
#if defined (MS_ENABLE_DRM_WITH_CRYPTO_DMA) && defined (SYSTEM_TYPE_FUSION)
	case E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER:
            ms_status = DRM_LICENSE_STORE_FILTER::DeclareMemory(num_instances);
            break;
	case E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER:
            ms_status = DRM_LICENSE_MGR_FILTER::DeclareMemory(num_instances);
            break;
#endif /* MS_ENABLE_DRM_WITH_CRYPTO_DMA */
#ifdef ENABLE_NETWORK_CLIENT
	case E_MS_FILTER_TYPE_VOD_SECURITY:
	    ms_status = VOD_SECURITY_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_NET_SRC:
	    ms_status = NETSRC_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_NETWORK_CLIENT */

	case E_MS_FILTER_TYPE_DISPLAY:
	    ms_status = DISPLAY_FILTER::DeclareMemory(num_instances);
	    break;
	    
#ifdef ENABLE_FT
	case E_MS_FILTER_TYPE_FT_SRC:
	    ms_status = FTSRC_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_PULL_PACER:
	    ms_status = PULL_PACER_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_FT */
	    
#ifdef ENABLE_DIAGNOSTIC_FILTER
	case E_MS_FILTER_TYPE_DIAGNOSTIC:
	    ms_status = DIAGNOSTIC_FILTER::DeclareMemory(num_instances);
	break;
#endif /* ENABLE_DIAGNOSTIC_FILTER */
	
#ifdef ENABLE_BDL
	case E_MS_FILTER_TYPE_BDL:
	    ms_status = BDL_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_BDL */
	
#ifdef ENABLE_ABR
	case E_MS_FILTER_TYPE_ABRSRC:
	    ms_status = ABRSRC_FILTER::DeclareMemory(num_instances);
	    break;
#endif /* ENABLE_ABR */

#ifdef ENABLE_DYNAMIC
	case E_MS_FILTER_TYPE_ESP:
	    ms_status = ESP_FILTER::DeclareMemory(num_instances);
	    break;
	case E_MS_FILTER_TYPE_INJECTION_LIMITER:
	    ms_status = INJECTION_LIMITER_FILTER::DeclareMemory(num_instances);
	    break;	    
#endif /* ENABLE_DYNAMIC */
        case E_MS_FILTER_TYPE_UC_PARSER:
#ifdef MS_ENABLE_PLAY_FROM_NON_TS
            ms_status = UC_PARSER_FILTER::DeclareMemory(num_instances);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
	    break;


        case E_MS_FILTER_TYPE_DECODER_WRITER:
#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined (ENABLE_SMOOTH_STREAMING)
            ms_status = DECODER_WRITER_FILTER::DeclareMemory(num_instances);
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */
	    break;
        case E_MS_FILTER_TYPE_BUFF_DEST:
#if defined(MS_STREAM_EXPORT_FUSION)
            ms_status = BUFF_DEST_FILTER::DeclareMemory(num_instances);
#endif /* MS_STREAM_EXPORT_FUSION ||  */
            break;
	case E_MS_FILTER_TYPE_DTT:
#ifdef ENABLE_DTT
	    ms_status = DTT_FILTER::DeclareMemory(num_instances);
	    break;
#endif
	default:
	    MS_ASSERT_ZERO("Unknown filter type");
	    break;
    }
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void CHAINFCTRY::DestroyFilter(ITEM *p_item, MS_FILTER *p_current_filter, MS_FILTER *p_next_filter)
/*!<
  \Description: Destroy the given filter - detach it from it dest, and it dest from it
  and incase no item is using it, destruct it
  \Returns: void 
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DestroyFilter");
    XUCHAR     num_refs;

    p_current_filter->DecrementRefCount();
		
    /* disconnect current-->next connection */
    p_current_filter->DetachFilter(p_item,
				   E_ATTACH_DEST_FILTER);
    
    /* disconnect current <-- next connection */
    p_next_filter->DetachFilter(p_item,
				E_ATTACH_SOURCE_FILTER);
    
    /* check if current filter can be dettached and deleted */
    num_refs = p_current_filter->GetNumItemRefs();
    if (num_refs == 0)  /* current has finished it's role */
    {
	/* Destruct & free current filter */
	p_current_filter->~MS_FILTER();
	MEMORY_MGR::free(p_current_filter);
	XDEBUG_TRACE3_1("filter %p destroyed and freed.",
			p_current_filter);
    }
}


/*---------------------------------------------------------------------------*/
void CHAINFCTRY::DestroySharedFilter(ITEM *p_item, MS_FILTER *p_current_filter, MS_FILTER *p_next_filter)
/*!<
  \Description: incase no item is using it destroy the given filter - detach it from it dest, and it dest from it
  and destruct it
  \Returns: void
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DestroySharedFilter");
    /* 
       @note the big differnet between this function and DestroyFilter function is that this function 
       act only in case no item is using the filter - in case of remux sharing, when one item is destructed it should NOT effect 
       the chain structure (detach filters) and only the last item should detruct the entire chain.
    */
    XUCHAR     num_refs;

    p_current_filter->DecrementRefCount();    

    /* check if no chainis using this filter  */
    num_refs = p_current_filter->GetNumItemRefs();
    if (num_refs == 0)  /* there is no chain that uses this filter now - it can be detached and destroyed */
    {
	/* disconnect current-->next connection */
	p_current_filter->DetachFilter(p_item,
				       E_ATTACH_DEST_FILTER);
	
	/* disconnect current <-- next connection */
	p_next_filter->DetachFilter(p_item,
				    E_ATTACH_SOURCE_FILTER);

	/* Destruct & free current filter */
	p_current_filter->~MS_FILTER();
	MEMORY_MGR::free(p_current_filter);
	XDEBUG_TRACE3_1("filter %p destroyed and freed.",
			p_current_filter);
    }
    else
    {
	/* 
	   @hack in remux shring (WP1386) some filters (remux, hub) are shared
	   but we still need to detach the dest from it hub, 
	   and be carfull not to detach the hub from remux (it will harm the other shared connection).
	   current solution it quite a patch, a better solution might be to add new function to 
	   ms_filter IsAttachedToSource() and according to it resonse on netdest we will know to detach the netdest from prev filter (hub)
	 */
	if(p_current_filter->GetType() == E_MS_FILTER_TYPE_HUB)
	{
	    XDEBUG_WARN1_0("destoring hub - detach dest from it");
	    /* disconnect current-->next connection */
	    p_current_filter->DetachFilter(p_item,
					   E_ATTACH_DEST_FILTER);
	}

    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS CHAINFCTRY::FilterChainsDeclareMemory(void)
/*!<
  \Description: Declare the memory needed (filter types, number and their sizes)
   foreach of the filter chains.
  \Returns: MS_STATUS_OK, other in case of error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FilterChainsDeclareMemory");

    MS_STATUS ms_status = MS_STATUS_OK;
    MS_XCON_TYPE xcon_type; /* iterating over capabilities. i.e. -
			       amount of max supported simultaneous xconnections
			       types */
    int i; /* iterating over filters in filter chain */
    int num_filters = 0; /* numbers of filter in chain */
    FILTER_DESCRIPTION *p_filter_descs = NULL;
    XULONG filter_size = ILLEGAL_FILTER_SIZE;

    

    /* iterating over all the STB's capabilities (max simultaneous xcon types) */
    for(xcon_type = MS_XCON_TYPE_INVALID; xcon_type < MS_XCON_TYPE_LAST;
	xcon_type = (MS_XCON_TYPE)(((int)xcon_type)+1))
    {
	/* skipping capabilities that STB does not support */
	if (m_capabilities[xcon_type] == 0)
	{
	    continue;
	}
	XDEBUG_TRACE1_2("Capabilities[%u]= %ld.\n", xcon_type, m_capabilities[xcon_type]);

	ms_status = MapXConToFilterDesc(xcon_type, &num_filters, &p_filter_descs);
	MS_ASSERT(ms_status == MS_STATUS_OK);

	/* Declare needed memory for each filter in chain, with the amount
	   matching the max supported simultaneous chain of this chain */
	for (i = 0; i < num_filters; i++)
	{
	    /* get filter size from precalculated m_filtersSizeArray */
	    filter_size = GetFilterSize(p_filter_descs[i].type);

	    XDEBUG_TRACE1_4("i is: %d, filter type: %s, size: %lu,"
			    " amount needed: %lu\n",
			    i, MS_FILTER::TypeToString(p_filter_descs[i].type), 
			    filter_size, m_capabilities[xcon_type]);

	    MS_ASSERT(filter_size != ILLEGAL_FILTER_SIZE); 

	    ms_status = MEMORY_MGR::DeclareNeededMemory(
		            filter_size, m_capabilities[xcon_type]);

	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    /* Allow filters to declare memory they will need internally */
	    ms_status = FiltersDeclareMemory(
		p_filter_descs[i].type, m_capabilities[xcon_type]);

	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
	
    }

    XDEBUG_TRACE3_0("FilterChainsDeclareMemory - finished\n");

XDEBUG_EXIT_POINT:
    return ms_status;
}

