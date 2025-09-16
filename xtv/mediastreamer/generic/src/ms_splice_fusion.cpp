/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:

  this file includes all the implementation for the MS_DEVICEMAN API. it simply calls the 
  relevant function in ms_fusion.cpp for all calls.
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#include "ms_fusion.hpp"

using namespace MSCPP;

extern "C"
{
#include "ms_splicer.h"
    
    SYSTEM_STATUS MS_SPLICER_Init(void)
    {
	return MS_FUSION::SPLICER_Init();
    }
    SYSTEM_STATUS MS_SPLICER_Term(void)
    {
	return MS_FUSION::SPLICER_Term();
    }
    
    SYSTEM_STATUS MS_SPLICER_Halt(MCM_MEDIACONN_HANDLE main_asset_mcon,
				  MSM_SPLICER_HALT_CALLBACK halt_callback,
				  const void *p_private_data)
    {
	return MS_FUSION::SPLICER_Halt(main_asset_mcon, halt_callback, p_private_data); 
    }
    
    SYSTEM_STATUS MS_SPLICER_Resume(MCM_MEDIACONN_HANDLE main_asset_mcon)
    {
	return MS_FUSION::SPLICER_Resume(main_asset_mcon); 
    }
    
    SYSTEM_STATUS MS_SPLICER_RegisterEventListener(MSM_SPLICER_EVENT_LISTENER event_listener)
    {
	return MS_FUSION::SPLICER_RegisterEventListener(event_listener); 
    }
    SYSTEM_STATUS MS_SPLICER_SwitchPointDef(
	MCM_MEDIACONN_HANDLE           main_asset_mcon,
	MSM_SPLICER_SWITCH_DEFINITION *p_switch_point_def)
    {
	return MS_FUSION::SPLICER_SwitchPointDef(main_asset_mcon, p_switch_point_def); 
    }
    
    SYSTEM_STATUS MS_SPLICER_SubstitutionReset(MCM_MEDIACONN_HANDLE main_asset_mcon)
    {
	return MS_FUSION::SPLICER_SubstitutionReset(main_asset_mcon); 
    }
    SYSTEM_STATUS MS_SPLICER_CancelSwitchPointDef(MCM_MEDIACONN_HANDLE main_asset_mcon, 
						  uint32_t             from_playlist_entry_id,
						  uint32_t             to_playlist_entry_id)
    {
	return MS_FUSION::SPLICER_CancelSwitchPointDef(main_asset_mcon, from_playlist_entry_id, to_playlist_entry_id); 
    }
    SYSTEM_STATUS MS_SPLICER_IsSwitchPointDefTooLate(MCM_MEDIACONN_HANDLE             main_asset_mcon,
						     uint32_t                         from_playlist_entry_id,
						     uint32_t                         to_playlist_entry_id,
						     MSM_SHREC_POSITION_MSEC          shrec_msec_position,
						     MSM_SHREC_POSITION_PACKET_NUM    shrec_packet_number,
						     MSM_SPLICER_IS_TOO_LATE_CALLBACK callback)
    {
	return MS_FUSION::SPLICER_IsSwitchPointDefTooLate(main_asset_mcon, 
							  from_playlist_entry_id, 
							  to_playlist_entry_id,
							  shrec_msec_position,
							  shrec_packet_number,
							  callback); 
    }

    SYSTEM_STATUS MS_SPLICER_SetStartLiveInSubstitionParameters(MCM_MEDIACONN_HANDLE     main_asset_mcon,
								uint32_t                 starting_subst_entry_id,
								XBOOL                    is_start_subst_offset_valid, 
								MSM_SHREC_POSITION_MSEC  shrec_msec_position)
    {
	return MS_FUSION::SPLICER_SetStartLiveInSubstitionParameters(main_asset_mcon,
								     starting_subst_entry_id,
								     is_start_subst_offset_valid, 
								     shrec_msec_position); 
    }

} /* extern C  */
