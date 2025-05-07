/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : cdi_animagik.h
*  Description     : It contains prototypes for animagik
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef CDI_ANIMAGIK_H_INCLUDED
#define CDI_ANIMAGIK_H_INCLUDED

#ifdef FEATURE_ANIMAGIK
#define MAX_MULTI_OP_SUPPORTED (4)
#ifdef DAVINCI_DYNAMIC_OSD_PLANES
#define Y_COORDINATE_CORRECTION_SHIFT (0)   // With onscreen offscreen removal the shift is not required
#else
#define Y_COORDINATE_CORRECTION_SHIFT (4)
#endif

/* Ax Renderer stores all the context variables required for animagik rendering. */

typedef struct tag_cdi_ax_renderer
{
    USHORT nOp;
    DavinciCanvas *srcCanvas;
    DavinciCanvas *dstCanvas;
    BlitterBufferEx anisrc;
    BlitterBufferEx aniDst;
    BlitterBufferEx *srcBlitterBufEx;
    BlitterBufferEx *srcBlitterBufEx1;
    BlitterBufferEx *dstBlitterBufEx;
    CDISurface *cdiSurface;
    OperationArea opArea;
    ULONG blendmode;
    ULONG blitmode;
    int16_t hShift;
    DavinciOSDRenderingMode curOSDMode;
    DavinciStereoscopicOSDRenderingModel curS3DModel;
    AX_BLIT_STRUCT *aeBlit;

}CdiAxRenderer;

#ifdef FEATURE_ANIMAGIK_V3
BOOLEAN IsActiveAnimationsAvailable(void);
#endif
extern uint8_t InitAnimationEngine(void);
extern int RenderPendingAnimationFrames( void);
extern void clearAnimPlane(void);
extern BOOLEAN isAnimationPlaneRequired(void);
extern BlitterBufferEx* animagik_getPointerToAnimationBuffEx(void);
extern BOOLEAN animagik_isAnimationBufferDirty(void);
#ifndef FEATURE_ANIMAGIK_V3
extern AX_REFRESH_FLAG animagik_getAnimationPlaneRefreshStatus(void);
#endif
extern int32_t DAL_PopulateAnimationData(BlitterBufferEx* srcBuf,
                                  BlitterBufferEx* dstBuf, OperationArea* opArea,
                                  uint32_t color, uint8_t global_blend_factor,
                                  uint32_t blend_rule, uint32_t operation,
                                  DavinciCanvas *srcCanvasToRelease,
                                  DavinciCanvas *dstCanvasToRelease);


#define NUMBER_OF_ANIMATION_PLANES (isAnimationPlaneRequired()? (1) : (0))

#else
#define NUMBER_OF_ANIMATION_PLANES 0
#endif /* FEATURE_ANIMAGIK */

#endif

