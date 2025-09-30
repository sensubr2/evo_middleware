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
*  Task/Module Name    :  Civolution interface API's
*  File Name           :  wm_civolution.h
*  Description         :  Utlity functionality for civolution API's           *
*..Author              :  pmahimai and muthb
*                      :                                                      *
*                                                                             *
*******************************************************************************/


#ifndef WM_CIVOLUTION_IF_H_
#define WM_CIVOLUTION_IF_H_

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*******************************************************************************
*  Function Name : WmCivolIF_Init
*  Description   : creates the memory required and creates the civolution plane
*                  creates the surfaces,log registration and updates stbid and stb time.
*  Parameters    : WATERMARK_STATE
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_Init(int32_t s_width, int32_t s_height, void** wm_civol_instance);

/*******************************************************************************
*  Function Name : WmCivolIF_Destroy
*  Description   : Destroys the civolution watermark embedder
*  Parameters    : Civolution instance handle
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_Destroy(void** wm_civol_instance);

/*******************************************************************************
*  Function Name : WmCivolIF_EnableCivolution
*  Description   : enables the watermark depending on the parameter passed.
*  Parameters    : WATERMARK_INFO, boolean
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_EnableCivolution(void* wm_civol_instance, bool enable);

/*******************************************************************************
*  Function Name : WmCivolIF_SetTimecode
*  Description   : gets the POSIX time and updates the civolution time_code
*  Parameters    : Civolution instance handle
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_SetTimecode(void* wm_civol_instance, uint32_t posix_time);

/*******************************************************************************
*  Function Name : WmCivolIF_Copy
*  Description   : updates the civolution data to the surface
*  Parameters    : Civolution instance handle
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_Copy(void* wm_civol_instance);

/*******************************************************************************
*  Function Name : WmCivolIF_UpdateUniqueIdentifier
*  Description   : update the civolution with the new unique identifier
*  Parameters    : wm_civol_instance - civolution instance, unique_id - new card id
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_UpdateUniqueIdentifier(void* wm_civol_instance, uint32_t unique_id);

/*******************************************************************************
*  Function Name : WmCivolIF_SetDynamicUpdate
*  Description   : update the civolution with the new unique identifier
*  Parameters    : wm_civol_instance - civolution instance, unique_id - new card id
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmCivolIF_SetDynamicUpdate(void* wm_civol_instance, uint8_t index);

#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* WM_CIVOLUTION_IF_H_ */

