/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native Util Module                                  *
*  File Name           :  NatUtil.c                                           *
*  Author              :  Senapathy T                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Util                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************/


/* System common headers */
#include <string.h>
#include "type.h"

#include "engineutil.h"

extern void com_nds_core_epg_service_shutdown(void);
extern void com_nds_core_epg_system_shutdown(void);
#ifdef FEATURE_GIRGIT_1_0
extern void com_nds_core_epg_ResPool_shutdown(void);
#endif

#ifdef FEATURE_BMAIL
extern void com_nds_core_epg_videoguard_bmail_shutdown(void);
#endif /* FEATURE_BMAIL */
extern void com_nds_core_epg_videoguard_shutdown(void);
extern void com_nds_core_epg_purchase_shutdown(void);
extern void com_nds_core_epg_stream_shutdown(void);
extern void com_nds_core_epg_xtvsi_shutdown(void);
extern void com_nds_core_epg_setup_shutdown(void);
#ifdef FEATURE_CAM
extern void com_nds_core_epg_cam_shutdown(void);
#endif /* FEATURE_CAM */
#ifdef FEATURE_BISS
extern void com_nds_core_epg_biss_shutdown(void);
#endif /* FEATURE_BISS */
extern void com_nds_core_epg_system_data2ird_shutdown(void);

#ifdef FEATURE_IP_PDL
extern void com_nds_core_epg_session_shutdown(void);
#endif
extern void com_nds_core_epg_system_pin_shutdown(void);
#ifdef FEATURE_EPG_ADS
extern void com_nds_core_epg_epgads_shutdown(void);
#endif
#ifdef FEATURE_GLOBAL_SEARCH
extern void com_nds_core_epg_globalsearch_shutdown(void);
#endif

#ifdef FEATURE_RICH_METADATA
extern void com_nds_core_epg_metadata_shutdown(void);
#endif

#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
extern void com_nds_core_epg_system_remoteaction_shutdown(void);
#endif

#ifdef FEATURE_METADATA_IMAGE_CACHING
extern void com_nds_core_epg_metadata_imagecaching_shutdown(void);
#endif

extern void com_nds_core_epg_playercontext_shutdown(void);

#ifdef FEATURE_DUPM_SUPPORT
extern void com_nds_core_epg_upm_shutdown(void);
#endif /* FEATURE_DUPM_SUPPORT */

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
extern void com_nds_core_epg_ppm_shutdown();
#endif/* FEATURE_UNIFIED_PLANNER_SUPPORT */

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
extern void com_nds_core_epg_rcm_shutdown(void);
#endif/* FEATURE_UNIFIED_CONFLICT_HANDLING */

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
extern void com_nds_core_epg_gateway_shutdown(void);
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */

#ifdef FEATURE_CONTENT_PREDICTION
 extern void com_nds_core_epg_prediction_shutdown();
#endif /* FEATURE_CONTENT_PREDICTION */

#ifdef FEATURE_IP_CMDC_CLIENT
extern void com_nds_core_epg_diagnostics_shutdown(void);
#endif /* FEATURE_IP_CMDC_CLIENT */

void EPG_Platform_shutdown()
{
  /*
    In case of any new package or features enabled for interactive app support,
    please add it in both FEATURE_JVM_FOR_CMAF_INTERACTIVE_ONLY and the else case also.
    */
#ifdef FEATURE_JVM_FOR_CMAF_INTERACTIVE_ONLY
        com_nds_core_epg_videoguard_shutdown();
        com_nds_core_epg_setup_shutdown();
#else
        com_nds_core_epg_service_shutdown();
        com_nds_core_epg_system_shutdown();
#ifdef FEATURE_GIRGIT_1_0
        com_nds_core_epg_ResPool_shutdown();
#endif

#ifdef FEATURE_BMAIL
        com_nds_core_epg_videoguard_bmail_shutdown();
#endif /* FEATURE_BMAIL */

        com_nds_core_epg_videoguard_shutdown();
        com_nds_core_epg_purchase_shutdown();
        com_nds_core_epg_stream_shutdown();
        com_nds_core_epg_xtvsi_shutdown();
		com_nds_core_epg_setup_shutdown();

#ifdef FEATURE_CAM
		com_nds_core_epg_cam_shutdown();
#endif /* FEATURE_CAM */

#ifdef FEATURE_BISS
		com_nds_core_epg_biss_shutdown();
#endif /* FEATURE_BISS */
		com_nds_core_epg_system_data2ird_shutdown();
#ifdef FEATURE_IP_PDL
		com_nds_core_epg_session_shutdown();
#endif
#ifdef FEATURE_EPG_ADS
    com_nds_core_epg_epgads_shutdown();
#endif
        com_nds_core_epg_system_pin_shutdown();
#ifdef FEATURE_GLOBAL_SEARCH
    com_nds_core_epg_globalsearch_shutdown();
#endif

#ifdef FEATURE_RICH_METADATA
    com_nds_core_epg_metadata_shutdown();
#endif

#ifdef FEATURE_METADATA_IMAGE_CACHING
    com_nds_core_epg_metadata_imagecaching_shutdown();
#endif


#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
    com_nds_core_epg_system_remoteaction_shutdown();
#endif

#ifdef EPGENGINE_PLAYER_CONTEXT_SUPPORTED
    com_nds_core_epg_playercontext_shutdown();
#endif

#ifdef FEATURE_DUPM_SUPPORT
    com_nds_core_epg_upm_shutdown();
#endif /* FEATURE_DUPM_SUPPORT */

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    com_nds_core_epg_ppm_shutdown();
#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    com_nds_core_epg_rcm_shutdown();
#endif/* FEATURE_UNIFIED_CONFLICT_HANDLING */

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    com_nds_core_epg_gateway_shutdown();
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */

#ifdef FEATURE_CONTENT_PREDICTION
    com_nds_core_epg_prediction_shutdown();
#endif /* FEATURE_CONTENT_PREDICTION */

#ifdef FEATURE_IP_CMDC_CLIENT
    com_nds_core_epg_diagnostics_shutdown();
#endif /* FEATURE_IP_CMDC_CLIENT */

#endif /* FEATURE_JVM_FOR_CMAF_INTERACTIVE_ONLY */

}

