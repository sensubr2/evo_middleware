/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/**
 * 
 * @file   ms_es_filter_proxy_to_fusion.c
 * @author Gal Moshitch
 * @date   Tue May  1 11:16:03 2007
 * 
 * @brief  Implements the ES filter proxy through Fusion.
 *          
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_es_filter_proxy.h" 
#include "ms_xdebug.h"
#include "ms_types.h"


#include <MhapDemux.h>


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ES_FILTER_PROXY_FILE_ID, 
			"MHA_MS_ES_FILTER_PROXY");

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*===========================================================================*/
int ES_FILTER_PROXY_StartVideo(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ES_FILTER_PROXY_StartVideo");
    int status = 1;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    XDEBUG_TRACE1_1("arm_id=0x%x", arm_id);
    
    status = MHAP_StartElementaryStreamFilter (arm_id, VIDEO_ELEMENTARY_STREAM);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int ES_FILTER_PROXY_StopVideo(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ES_FILTER_PROXY_StopVideo");
    int status = 1;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    XDEBUG_TRACE1_1("arm_id=0x%x", arm_id);
    
    status = MHAP_StopElementaryStreamFilter (arm_id, VIDEO_ELEMENTARY_STREAM);
    //status = MHAP_DestroyElementaryStreamFilter (arm_id, VIDEO_ELEMENTARY_STREAM);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}

/*===========================================================================*/
int ES_FILTER_PROXY_StartAudio(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ES_FILTER_PROXY_StartAudio");
    int 		status = 1;
    MhapArmId_t 	arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    XDEBUG_TRACE1_1("arm_id=0x%x", arm_id);
    
    status = MHAP_StartElementaryStreamFilter (arm_id, AUDIO_ELEMENTARY_STREAM);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}


/*===========================================================================*/
int ES_FILTER_PROXY_StopAudio(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ES_FILTER_PROXY_StopAudio");
    int status = 1;
    MhapArmId_t arm_id = (MhapArmId_t)connection_handle;
    
    XERR_GO(arm_id != MHAP_ARM_ERROR);
    
    XDEBUG_TRACE1_1("arm_id=0x%x", arm_id);
    
    status = MHAP_StopElementaryStreamFilter (arm_id, AUDIO_ELEMENTARY_STREAM);
    //status = MHAP_DestroyElementaryStreamFilter (arm_id, AUDIO_ELEMENTARY_STREAM);
    XERR_GO (status == 0);
    
XDEBUG_EXIT_POINT:
    
    return status;
}
