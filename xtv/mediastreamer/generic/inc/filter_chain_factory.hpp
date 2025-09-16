/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Create a chain of filters according the the given xconnection
   type.

  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef CHAINFCTRY_HPP
#define CHAINFCTRY_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_types.h"
#include "filter.hpp"
#include "buffer_pump.hpp"
#include "diskdest.hpp"
#include "pacer.hpp"
#include "disksrc.hpp"
#include "positioner.hpp"

#if defined(MS_ENABLE_EVOLUTION_DRM_RECORD_PB) || defined(ENABLE_TRANSCODING) 
#include "child_remux.hpp"
#else
#include "remux.hpp"
#endif
#if !defined(ENABLE_SECONDARY_SCRAMBLING) /*  security filter is not used in projects that regular NDS CA is not used */
#include "security.hpp"
#ifdef ENABLE_STREAM_TO_NETWORK
#ifdef ENABLE_TRANSCODING
#include "child_remux.hpp"
#include "transcoder.hpp"
#endif
#include "pmt_injector.hpp"
#include "position_tracker.hpp" /* position_tracker is being used in playabck to net in CA & non CA projects */
#endif /* ENABLE_STREAM_TO_NETWORK */
#else
#include "position_tracker.hpp"
#endif /* ENABLE_SECONDARY_SCRAMBLING */
#ifdef MS_ENABLE_EVOLUTION_DRM_RECORD_PB
#include "position_tracker.hpp"
#endif
#ifdef ENABLE_BDL
#include "bdl.hpp"
#endif /* ENABLE_BDL */
//#include "netsrc.h"
#include "diskdest.hpp"
#include "display_chunk.hpp"

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
#include "uc_parser.hpp"
#include "decoder_writer.hpp"
#endif /* MS_ENABLE_PLAY_FROM_NON_TS */

#ifdef ENABLE_PULL_PACER
#include "pull_pacer.hpp"
#endif /* ENABLE_PULL_PACER */

#ifdef  MS_ENABLE_USB_CAM_LIVE
#include "usb_cam.hpp"
#endif

#ifdef ENABLE_NETWORK_SERVER
#include "netdest.hpp"
#endif /* ENABLE_NETWORK_SERVER */

#ifdef ENABLE_FT
#include "ftsrc.hpp"
#include "pull_pacer.hpp"
#endif /* ENABLE_FT */

#ifdef ENABLE_STREAM_FROM_NETWORK
#include "pull_netsrc.hpp"
#endif /*ENABLE_STREAM_FROM_NETWORK*/

#ifdef ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK
#include "pull_horizontal_netsrc.hpp"
#include "repeater.hpp"
#endif /*ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK*/

#ifdef ENABLE_STREAM_TO_NETWORK
#include "netdest.hpp"
#endif /*ENABLE_STREAM_TO_NETWORK*/

//#undef ENABLE_DIAGNOSTIC_FILTER /* temp - diag filter is still C */

#ifdef ENABLE_DIAGNOSTIC_FILTER
#include "diagnostic.hpp"
#endif /* ENABLE_DIAGNOSTIC_FILTER */

#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_EXPORT_MOR
#include "buff_dest.hpp"
#endif /* (MS_STREAM_EXPORT_FUSION || MS_STREAM_EXPORT_MOR) */

namespace MSCPP
{

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/*#define XDEBUG_CONFIG_COMPILE_LEVEL 7*/

#define ILLEGAL_FILTER_SIZE 0 /* illegal filter size */

/* signals that the attachment is done by order of appearance in the array */
#define FILTER_DESC_PREV_ID_DEFAULT (-1) 

typedef struct _FILTER_DESCRIPTION
{
    MS_FILTER_TYPE type;
    int            prev_id;
    MS_FILTER      *p_filter_instance;
    FILTER_ROLE    role;
} FILTER_DESCRIPTION;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* bufferpump object */
class CHAINFCTRY
{
public:

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Initializes the chain factory.
  also make all necessary memory declarations for all the filters,
  according to the max capabilities of the STB.
  \Parameters: 
  \-  : 
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS CreateChain(_in_out_ ITEM               	 	 *p_item,
 				_in_ ITEM                            *P_linked_item);
/*!<
  \Description: Creates a chain of filters which suits the given xconnection.
  \Parameters: 
  \- p_item : Pointer to item which is building the chain
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static void DestroyChain(_in_	ITEM	  *p_item,
		  _in_ MS_FILTER  *p_chain_src);
/*!<
  \Description: Destroys the given chain of filters.
  \Parameters: 
  \- p_item : Pointer to item requesting the destruction
  \- p_chain_src : Pointer to beginning of filter chain
  \Returns: void
  \*===========================================================================*/
    
/*===========================================================================*/
static void Term(void);
/*!<
  \Description: Terminates the chain factory.
  \*===========================================================================*/
protected:

    static FILTER_DESCRIPTION LocalRecordFilters[];

    static FILTER_DESCRIPTION LocalRecordFiltersCAOnly[];

    static FILTER_DESCRIPTION LocalRecordFiltersDRMOnly[];

    static FILTER_DESCRIPTION LocalLiveFilters[];
    
    static FILTER_DESCRIPTION LocalBDLRecordFilters[];

    static FILTER_DESCRIPTION SubstitutionFilters[];

    static FILTER_DESCRIPTION LocalPlaybackFilters[];

	static FILTER_DESCRIPTION LocalPlaybackFiltersCAOnly[];

	static FILTER_DESCRIPTION LocalPlaybackFiltersDRMOnly[];

    static FILTER_DESCRIPTION LocalPlaybackSimpleFilters[];

    static FILTER_DESCRIPTION StreamExportFilters[];
    
    static FILTER_DESCRIPTION PlaybackToNetFilters[];
    
    static FILTER_DESCRIPTION DiskCopyFilters[];
    
    static FILTER_DESCRIPTION FileTransferFilters[];
    
    static FILTER_DESCRIPTION ClientVODFilters[];
     
    static FILTER_DESCRIPTION UserContentPlaybackFilters[];
    
    static FILTER_DESCRIPTION StreamFromNetworkFilters[];
    
    static FILTER_DESCRIPTION IpClientVodFilters[];

    static FILTER_DESCRIPTION PlaybackFromHorizontalNetworkFilters[];

    static FILTER_DESCRIPTION PlaybackToNetworkFilters[];
    
    static FILTER_DESCRIPTION StreamImportFilters[];

    static FILTER_DESCRIPTION AdaptiveBitrateLiveFilters[];    
    
    static FILTER_DESCRIPTION SmoothStreamingVodFilters[];    
    
    static FILTER_DESCRIPTION SmoothStreamingSegmentedDownloadFilters[]; 

    static FILTER_DESCRIPTION LiveToNetFilters[];    
	
	static FILTER_DESCRIPTION LiveToHorizontalClientFilters[];

    static FILTER_DESCRIPTION PlaybackToCDFilters[];

    static FILTER_DESCRIPTION TranscodeDrmContentToNetworkFilters[];
	
    static FILTER_DESCRIPTION TranscodeCAContentToNetworkFilters[];

    static FILTER_DESCRIPTION TranscodeContentToNetworkFilters[];

    static FILTER_DESCRIPTION TranscodeContentToDiskFilters[];
    static FILTER_DESCRIPTION TranscodeCAContentToDiskFilters[];
    static FILTER_DESCRIPTION TranscodeDrmContentToDiskFilters[];

    static FILTER_DESCRIPTION LocalPlaybackWithPacerFilters[];
    
    static FILTER_DESCRIPTION LocalPlaybackTest2Filters[];
    
    static FILTER_DESCRIPTION LocalRecordTestFilters[];

    static FILTER_DESCRIPTION UDPClientFilters[];

    static FILTER_DESCRIPTION IPTVRecordFilters[];

    static FILTER_DESCRIPTION TransferToNetFilters[];

    static FILTER_DESCRIPTION DTTFilters[];

    static FILTER_DESCRIPTION USBCAMLiveFilters[];

/* array holding each filter's size. indexed according to E_MS_FILTER_TYPE */
    static XULONG m_filtersSizeArray[E_MS_FILTER_TYPE_LAST];
    
/* box Capabilities. e.g. - max local recordings, max local playback */
    static XLONG m_capabilities[MS_XCON_TYPE_LAST];
   
   
private:
    

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

    static void      InitFilterSizesArray(void);
    static MS_STATUS FilterChainsDeclareMemory(void);
    static MS_STATUS FiltersDeclareMemory(_in_ MS_FILTER_TYPE filter_type, _in_ int num_instances);
    static MS_STATUS LoadCapabilities(void);
    static MS_STATUS InitAllFilters(void);
    static void      TermAllFilters(void);
    static XULONG    GetFilterSize(_in_ MS_FILTER_TYPE filter_type);
    
    static MS_STATUS MapXConToFilterDesc(_in_  MS_XCON_TYPE   xcon_type,
					 _out_ int            *p_num_descs,
					 _out_ FILTER_DESCRIPTION **pp_filter_descs);
    
    static void InitFilterDescriptions(void);
    static void InitSingleFilterDescList(FILTER_DESCRIPTION *desc, int num_elems);

    static void DestroySharedFilter(ITEM *p_item, MS_FILTER *p_current_filter, MS_FILTER *p_next_filter);
    static void DestroyFilter(ITEM *p_item, MS_FILTER *p_current_filter, MS_FILTER *p_next_filter);

    static MS_STATUS MapXConToFilterDescForCreation(_in_  MS_XCON_TYPE               xcon_type,
                                                    _in_  MS_CONTENT_ENCRYPTION_TYPE encryption_type,
                                                    _out_ int                       *p_num_descs,
                                                    _out_ FILTER_DESCRIPTION       **pp_filter_descs);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#ifdef TBD
    static void      PrintChain(_in_ MS_FILTER  *p_chain_src,
				_in_ ITEM       *p_item);
#endif /* TBD */
#endif
    
};
};    
#endif /* CHAINFCTRY_H */

