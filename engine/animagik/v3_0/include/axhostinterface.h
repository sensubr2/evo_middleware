/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Host interfacing
*  File Name           :  axhostinterface.h
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/

#ifndef __AX_HOST_INTERFACE_HPP__
#define __AX_HOST_INTERFACE_HPP__

#include "axtype.h"

#ifdef __cplusplus
extern "C"
{            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

    /*
     *  Initilizes the animation engine
     *  Caller : Host (Graphics)
     *  The below function pointers has to be implemented by the Host.
     *
     *  Parameters    :
     *                  <IN>   pfRenderImageList : BLIT functionlity which support BLIT(Alpha Blending), RESIZE BLIT(Alpha Blending), FILL.
     *                  <IN>  pfMalloc  : API to allocate memory for a given size 
     *                  <IN>  pfFree  : API to allocate free memory for a given pointer 
     *                  <IN>  pfExclusiveLock  : Animation objects need to be protected from concurrent access. The API provides mutually exclusive access to the caller.  
     *                  <IN>  pfExclusiveUnLock  : Animation objects need to be protected from concurrent access. The API provides mutually exclusive access to the caller.  
     *                  <IN>  maxNoOfClient  : Max no of clients to be supported      
     *                  <IN>  isSharedSurface  : If the animation plane provided is shared by Application, then Animagik would take care of not to clear areas other than animated area.
     *                                           i.e the optimization of clearing all previous frames with unioned rectangle will be disabled.
     *                                          Note: Animagik will take care of the area where the animation is happening.
     *                                           So Application has to ensure that there is no overlap of Animation object and OSD content.
     *                  <IN>  isClearBufReqd  : Whether to clear previous Animation frames or not. 
     *                                           If AX_TRUE, then Animagik will clear the previous Animation frames before rendering the new Animation frame set.
     *                                           If AX_FALSE, then it's the Graphics components responsibility to clear the previous dirty rect area,
     *                                           before requesting for next set of frames to render (i.e before calling "AXHost_RenderAnimationObjects()").
     */
    AX_ERROR_CODE AXHost_InitAnimEngine(_in_ AX_FUNPTR_RENDER_IMAGE_LIST  pfRenderImageList,
                                        _in_ AX_FUNPTR_MALLOC pfMalloc,
                                        _in_ AX_FUNPTR_FREE pfFree,
                                        _in_ AX_FUNPTR_ANIMATION_LOCK pfExclusiveLock,
                                        _in_ AX_FUNPTR_ANIMATION_UNLOCK pfExclusiveUnLock,
                                        _in_ AX_UINT32 maxNoOfClient,
                                        _in_ AX_BOOL isSharedSurface,
                                        _in_ AX_BOOL isClearBufReqd,
                                        _in_ AX_FUNPTR_GET_DESTINATION_PARAMS pfGetDestinationProp);

    /**
     * Shutdowns the animation engine
     * Caller : Host (Graphics)
     */
    AX_ERROR_CODE AXHost_ShutdownAnimEngine(void);                                        

    /**
     * To set a function get the current OS time in ticks
     * Caller : Host (Graphics)
     */
    AX_ERROR_CODE AXOSHost_setOSFunctionality(_in_ AX_FUNPTR_GET_CURRENT_OS_TIME pfOSTime);

    /*
     * To create a animation client
     */
    AX_ERROR_CODE AXHost_CreateAnimationClient(_out_ AX_CLIENT_HANDLE *client);

    /*
     * To destroy the animation client
     */
    AX_ERROR_CODE AXHost_DestroyAnimationClient(_in_ AX_CLIENT_HANDLE handle);

    /*
     * API to BLIT the src bitmap to destination
     * Graphics Blit API - called by AE to render images
     * Caller : Animagik
     */
    AX_ERROR_CODE AXHost_RenderImageList(_in_ AX_BLIT_STRUCT *axBlitStructArray, _in_ AX_UINT8 numOfOps);

    /*
     * Computes the next refresh cycle and stores the current and previous rectangle
     * Caller : From Refresh Task Context (Host)
     */
    AX_ERROR_CODE AXHost_AdvanceRefreshCycle(_in_ AX_CLIENT_HANDLE client);

    /*
     * API to render the computed next set of animation objects by Animation Engine
     * Caller : From Refresh Task Context (Host)
     */
    AX_ERROR_CODE AXHost_RenderAnimationObjects(_in_ AX_CLIENT_HANDLE client, _in_ AX_IMAGE_HANDLE planeToRender);

    /*
     * Gets the dirty rectangle, has to be called after AXHost_AdvanceRefreshCycle()
     * Caller : From Refresh Task Context (Host)
     */
    AX_ERROR_CODE AXHost_GetDirtyRect(_in_ AX_CLIENT_HANDLE client, _out_ AX_RECT *rect);

    /*
     * Method to get any alive animations. Has to be called after AXHost_AdvanceRefreshCycle()
     * Caller : From Refresh Task Context (Host)
     */
    AX_ERROR_CODE AXHost_IsActiveAnimationsAvailable(_in_ AX_CLIENT_HANDLE client, _out_ AX_BOOL *availableStatus);

    /*Set the default animation rendering plane to animation engine*/
    AX_ERROR_CODE AXHost_SetDefaultAnimDestination(_in_ AX_IMAGE_STRUCT animDestination);

    /*Clear the animation plane*/
    AX_ERROR_CODE AXHost_ClearAnimPlane(_in_ AX_CLIENT_HANDLE client);

#ifdef __cplusplus
}
#endif

#endif /* !__AX_HOST_INTERFACE_HPP__*/

