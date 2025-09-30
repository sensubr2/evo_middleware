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
*  File Name           :  wm_api.h
*  Description         :  API's for accessing the module                      *
*..Author              :  pmahimai and muthb
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_API_H
#define _WM_API_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/


#define WM_COMP_ID                           (0xAB)

/* currently byte 1&2 not used, shall be used if required in future */
#define WM_MAKE_ERR_CODE(ERR_VALUE)         ((WM_COMP_ID << 24) | (ERR_VALUE & 0xFF))

#define     WM_STATUS_SUCCESS               (WM_MAKE_ERR_CODE(0))
#define     WM_STATUS_FAILED                (WM_MAKE_ERR_CODE(1))
#define     WM_STATUS_INVALID_PARAMS        (WM_MAKE_ERR_CODE(2))
#define     WM_STATUS_NOT_SUPPORTED         (WM_MAKE_ERR_CODE(3))
#define     WM_STATUS_NO_MEMORY             (WM_MAKE_ERR_CODE(4))
#define     WM_STATUS_IMAGE_RENDER_FAILED   (WM_MAKE_ERR_CODE(5))
#define     WM_STATUS_CANVAS_CREATE_FAILED  (WM_MAKE_ERR_CODE(6))
#define     WM_STATUS_UNKNOWN_EVENT         (WM_MAKE_ERR_CODE(7))

#define     PROP_VER_WM_CONTROL_TAG_DATA_LENGTH         1

/*watermark Error codes for Application display*/
#define WM_CIVOL_ERR_NONE                                  0
#define WM_CIVOL_ERR_NULL_POINTER                          0x00000001
#define WM_CIVOL_ERR_INVALID_PARAMETER                     0x00000002
#define WM_CIVOL_ERR_CALLED_TWICE                          0x00000004
#define WM_CIVOL_ERR_STBID_NOT_SET                         0x00000008
#define WM_CIVOL_ERR_TIMECODE_NOT_SET                      0x00000010
#define WM_CIVOL_ERR_SURFACEPARAM_NOT_SET                  0x00000020
#define WM_CIVOL_ERR_OPERATION_FAILED                      0x00000040

/*watermark API codes for Application diplay*/
#define WM_CIVOL_API_ERR_CREATE                            0x00000001
#define WM_CIVOL_API_ERR_DESTROY                           0x00000002
#define WM_CIVOL_API_ERR_SET_SETTINGS                      0x00000004
#define WM_CIVOL_API_ERR_SET_SURFACE_PARAMS                0x00000008
#define WM_CIVOL_API_ERR_UPDATE_STBID                      0x00000010
#define WM_CIVOL_API_ERR_UPDATE_TIMECODE                   0x00000020
#define WM_CIVOL_API_ERR_SET_ACTIVE                        0x00000040
#define WM_CIVOL_API_ERR_SET_STUB_EMDEDDING                0x00000080
#define WM_CIVOL_API_ERR_UPDATE_SIGNAL                     0x00000100
#define WM_CIVOL_API_ERR_PROCESS_SURFACE                   0x00000200
#define WM_CIVOL_API_ERR_LOG_REGISTRATION                  0x00000400

typedef struct wm_pl_watermark_Err
{
    ULONG   wm_api;
    ULONG   wm_err;
} WM_PL_CIVOL_ERROR;

typedef enum _wm_model
{
    WM_MODE_CIVOL,
    WM_MODE_RWM
} WM_MODEL;

/*******************************************************************************
 *                               typedefs                                      *
 ******************************************************************************/
/* in future, if required change STATUS to uint32_t or uint16_t */
typedef uint32_t WM_STATUS;


/*******************************************************************************
 *  Function Name : WaterMark_Init
 *  Description   : creates the logging , memory pool , Event queue and watermark task
 *  Parameters    : None
 *  Returns       : WM_STATUS
 ******************************************************************************/
WM_STATUS WaterMark_Init(void);

/*******************************************************************************
*  Function Name : WM_API_Terminate
*  Description   : disables the watermark and deletes the event queue
*                  (as of now WaterMark_Terminate not used,
*                    so when it is being used need to care of all edge scenarios)
*  Parameters    : none
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_Terminate(void);

/*******************************************************************************
 *  Function Name : WaterMark_API_Trigger_Wm
 *  Description   : trigger watermark module to init or reconfigure the plane
 *  Parameters    : param
 *  Returns       : WM_STATUS
 ******************************************************************************/
WM_STATUS WaterMark_API_Trigger_Wm(uint32_t param);

/*******************************************************************************
*  Function Name : WaterMark_API_Enable_Wm
*  Description   : enables the watermark and also sets the alarm to update watermark
*                  and to update timecode
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Enable_Wm(uint32_t param);

/*******************************************************************************
*  Function Name : WaterMark_API_Disable_Wm
*  Description   : disables the watermark and also cancels the alarm
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Disable_Wm(uint32_t param);

/*******************************************************************************
*  Function Name : WaterMark_API_Notify_Time_Available
*  Description   : when new TOT and TOD received this api gets notified
*                  and it will update the STB time to watermarking
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Notify_Time_Available(uint32_t param);

/*******************************************************************************
*  Function Name : WaterMark_API_GetPresentationID
*  Description   : check/returns unique presentation id w.r.t xconnection.
*  Parameters    : param
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_GetPresentationID(uint8_t* buff, uint32_t buff_length, uint32_t* bytes_copied);

/*******************************************************************************
*  Function Name : WaterMark_API_SetUniqueIdentifier
*  Description   : to update the smart card ID on bootup/on the fly.
*  Parameters    : unique_id - smart card ID
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_SetUniqueIdentifier(uint32_t    unique_id);

/*******************************************************************************
*  Function Name : WaterMark_API_CivolDynamicUpdate
*  Description   : to process dynamic water mark index.
*  Parameters    : wm_index - watermark index
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_CivolDynamicUpdate(uint8_t wm_index);

/*******************************************************************************
*  Function Name : WaterMark_API_UpdateComponentStatus
*  Description   : To render rwm image based on video component status.
                    For RWM, we need to render the image only when video is running.
                    In other cases, we need to disable rendering.
                    This is not supported for civolution watermarking.
*  Parameters    : PL_COMPONENT_STATUS *payload
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_UpdateComponentStatus(void *payload);

/*******************************************************************************
*  Function Name : WaterMark_API_Set_Watermarking_Model
*  Description   : Set the Civolution/RWM watermarking model from HE trigger
*  Parameters    : New watermarking model to set
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_API_Set_Watermarking_Model(WM_MODEL new_wm_model);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_API_H */

