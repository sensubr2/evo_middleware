/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark API's
*  File Name           :  wm_civolution.h
*  Description         :  API's for accessing the civolution module           *
*..Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_CIVOLUTION_H
#define _WM_CIVOLUTION_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

typedef enum _wm_civol_timer_type_enum_
{
    WM_CIVOL_TIMER_TYPE_SURFACE_UPDATE,
    WM_CIVOL_TIMER_TYPE_TIME_CODE_UPDATE,
    WM_CIVOL_TIMER_TYPE_MAX
}WM_CIVOL_TIMER_TYPE;

typedef struct _wm_civol_state_info_
{
    void*                    wm_civol_instance;      /* watermark instance */
    uint32_t                 timer_handles[WM_CIVOL_TIMER_TYPE_MAX];   /* Timer alarm Handles */
    bool                     is_client_initialized;  /* whether the client is initialized or not*/
    bool                     is_bootuptime_updated;  /* bootup time need to be updated */
    uint32_t                 unique_id;              /* unique_id (Smart card ID) for watermarking */
}WM_CIVOL_STATE_INFO;

/*******************************************************************************
*  Function Name : WmCivol_ProcessSurfaceUpdate
*  Description   : Surface Update event handling function for watermark image update
*                  Image update would happen for every 80ms.
*  Parameters    : unused
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_ProcessSurfaceUpdate(uint32_t event, void* payload);

/*******************************************************************************
*  Function Name : WmCivol_ProcessTimeCodeUpdate
*  Description   : Time code Update event handling function to update the STB
*                   time to the NGPTV module for every 30mins
*  Parameters    : unused
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_ProcessTimeCodeUpdate(uint32_t event, void* payload);

/*******************************************************************************
*  Function Name : WmCivol_PlaneInitCompleted
*  Description   : MW init process is completed, and to init/enable the civolution
*                   engine for image generation.
*  Parameters    : unused
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_PlaneInitCompleted(void);

/*******************************************************************************
*  Function Name : WmCivol_ProcessUpdateBootupTime
*  Description   : Bootup Time Update event handling function to update the STB
*                   time at the bootup to the NGPTV module
*  Parameters    : unused
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_ProcessUpdateBootupTime(uint32_t event, void* payload);

/*******************************************************************************
*  Function Name : WmCivol_TermWaterMarking
*  Description   : Interface to terminating the civolution watermarking image generation.
*  Parameters    : unused
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_TermWaterMarking(void);

/*******************************************************************************
*  Function Name : WmCivol_ProcessUniqueIdentifier
*  Description   : Interface to update the smart card identifier to the NGPTV
*  Parameters    : payload - smart card ID
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_ProcessUniqueIdentifier(uint32_t event, void* payload);

/*******************************************************************************
*  Function Name : WmCivol_IsTimeCodeUpdated
*  Description   : returns true to update timecode
*  Parameters    : none
*  Returns       : uint8_t - true if timecode is updated to NGPTV once.
******************************************************************************/
uint8_t WmCivol_IsTimeCodeUpdated(void);

/*******************************************************************************
*  Function Name : WmCivol_EnableCivolWaterMarking
*  Description   : Enable the civolution watermarking image generation, internal API
*  Parameters    : wm_new_state - new state change after Enabling watermark
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_EnableCivolWaterMarking(WATERMARK_STATE   wm_new_state);

/*******************************************************************************
*  Function Name : WmCivol_DisableCivolWaterMarking
*  Description   : Disable the civolution watermarking image generation, internal API
*  Parameters    : wm_new_state - new state change after Disabling watermark
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_DisableCivolWaterMarking(WATERMARK_STATE   wm_new_state);

/*******************************************************************************
*  Function Name : WmCivol_ProcessDynamicUpdate
*  Description   : Interface to process the Dynamic watermark update
*  Parameters    : event - unused, index - dynamic update value
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_ProcessDynamicUpdate(uint32_t event, uint8_t index);

/*******************************************************************************
*  Function Name : WmCivol_RestartCivolWatermarking
*  Description   : Interface to restart the civolution watermarking
*  Parameters    : none
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivol_RestartCivolWatermarking(void);


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_CIVOLUTION_H */

