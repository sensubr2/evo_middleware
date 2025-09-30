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
*  Task/Module Name    :  Watermark core functionality
*  File Name           :  wm_task.h
*  Description         :  Internal function of watermark                      *
*  Author              :  pmahimai and muthb
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef WM_TASK_H
#define WM_TASK_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/
typedef enum _wm_event
{
    //WM_EVENT_BASE = 0x57000000 ???
    WM_EVENT_INIT_WM_PLANE    = 1,
    WM_EVENT_PLANE_INIT_COMPLETED,
    WM_EVENT_RESOLUTION_CHANGE,
    WM_EVENT_ENABLE_WATERMARK,
    WM_EVENT_DISABLE_WATERMARK,
    WM_EVENT_BOOTUP_TIME_UPDATE,
    WM_EVENT_TIME_CODE_UPDATE,
    WM_EVENT_SURFACE_UPDATE,
    WM_EVENT_NEW_IMAGE_ARRIVED,
    WM_EVENT_GET_PRESENTATION_ID,
    WM_EVENT_NEW_UNIQUE_IDENTIFIER,
    WM_EVENT_TERMINATE_THREAD,
    WM_EVENT_DYNAMIC_UPDATE,
    WM_EVENT_DESTROY_WM_PLANE,
    WM_EVENT_SWITCH_WM_MODEL,
    WM_EVENT_MAX
} WM_EVENT;

/*******************************************************************************
 *                            Typedefs                                         *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

typedef struct
{
    XCONNECTION xconnection;
}WM_PL_GET_PRESENTATION_ID;

typedef struct
{
    WM_STATUS status;
    void*     priv_data;
}WM_PL_SYNC_RETURN;

typedef struct
{
    uint32_t pres_id;
} RWM_PL_NEW_IMAGE_ARRIVED;

typedef struct
{
    uint8_t index_id;
} WM_PL_CIVOL_DYNAMIC_INDEX_UPDATE;

typedef struct
{
    WM_MODEL wm_model;
} WM_PL_SWITCH_WM_MODEL;


/*******************************************************************************
*  Function Name : WaterMarkTask
*  Description   : watermark thread to handle all the events posted to it.
*  Parameters    : pdata not used
*  Returns       : None
*******************************************************************************/
void WaterMarkTask(void *pdata);

/******************************************************************************
*  Function Name : WaterMark_PostEventToWmThread
*  Description   : posts events to the handlers
*  Parameters    : None
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WaterMark_PostEventToWmThread(uint32_t event, const void* payload, uint32_t payload_length);

/*******************************************************************************
*  Function Name : WaterMark_SyncPostEventToWmThread
*  Description   : Sync posts events to the handlers
*  Parameters    : None
*  Returns       : WM_STATUS
*******************************************************************************/
WM_STATUS WaterMark_SyncPostEventToWmThread (uint32_t event,void* payload,uint32_t payload_len, void* ret_pl, uint32_t ret_pl_len);


#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* _WM_TASK_H */


