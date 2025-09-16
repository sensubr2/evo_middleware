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

/** @addtogroup ms_esp_proxy_to_icdip ms_esp_proxy_to_icdip
 * @{
 */
/**
 * 
 * @file   ms_esp_proxy_to_icdip.c
 * @author Keren Tal
 * @date   Mon Apr  4 10:18:08 2011
 * 
 * @brief  Proxy to ES Processor device API, using iCDIP (Evolution cdi_proxy).
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ms_esp_proxy_to_mpm.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
#include "ms_esp_proxy.h"
#include "ms_xdebug.h"
#include "ms_types.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ESP_PROXY_FILE_ID, "ICDIP_MS_ESP_PROXY");

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
/*===========================================================================*/
int ESP_PROXY_ESPProcessUntil(XCONNECTION               connection_handle,
			      XBOOL                     has_video,
			      XBOOL                     has_audio,			      
			      const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPProcessUntil");

    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_ESPProcessFrom(XCONNECTION               connection_handle,
			     XBOOL                     has_video,
			     XBOOL                     has_audio,			      
			     const MS_ESP_PROXY_TRIGGER_DATA *p_trigger_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPProcessFrom");

    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_ESPSelectSource(XCONNECTION connection_handle,
			      XBOOL        has_video,
			      XBOOL        has_audio)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPSelectSource");

    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_ESPReset(XCONNECTION connection_handle,
		       XBOOL        has_video,
		       XBOOL        has_audio)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_ESPReset");

    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0;
}

/*===========================================================================*/
int ESP_PROXY_MPMNotifyOffset(XCONNECTION connection_handle,
			      XI64  offset)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifyOffset");

    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0;
}

int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionComplete"); 
    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0 ; 
}

int ESP_PROXY_MPMNotifySubstitutionComplete(XCONNECTION connection_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_PROXY_MPMNotifySubstitutionComplete"); 
    XDEBUG_ASSERT_ZERO("Not Implemented! For tests use ESP Simulator!");
    return 0 ; 
}


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup ms_esp_proxy_to_mpm
 */
