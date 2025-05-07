/* ***************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       overtfp.h
 * Author          :       Sindhurap
 * Creation Date   :       22/6/2012
 *
 * Description     :       
 *
 ************************************************************************** */

  
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
#define IS_VIDEO_RUNNING_IN_FULLSCREEN (getViewportWindowWidth() == osdresolution_getInputScreenWidth()&& getViewportWindowHeight() == osdresolution_getInputScreenHeight())

typedef struct tagFpParams
{
    BOOLEAN fpPending; /*FP state*/
    uint8_t fpSafeAreaflag;
    void* fpBitmapTag; /*it is planeid in case of CDI platform and it will be canvas in case of hdi platform*/
    void* goTag;
    DavinciRect fpSafeArea;
    DavinciRect fpArea;
}FpParameters;

#ifdef FEATURE_ANIMAGIK_V3

typedef struct _tagAnimPropsFp
{
    AX_POSITION start_pos;
    AX_POSITION end_pos;
    AX_INT32    anim_duration;
    SHORT       width;
    SHORT       height;
}AnimPropsFP;

#endif /*FEATURE_ANIMAGIK_V3*/

typedef struct graphic_object_fp
{
    GRAPHIC_OBJ_PROPS properties;    /* colour depth, num colours, num bitmaps */
    OSDAREA           osdarea;       /* Contains coords, colour depth, etc. */
    GRAPHIC_OBJ_TYPE  go_type;       /* Either subtitle or fingerprint */
    TAG               go_tag;        /* Unique identifier */
    TAG               mem_tag;       /* Deprecated: Pointer to CMM tag for the palette + bitmap */
    BOOLEAN           sent;          /* Has the bitmap been sent to the EPG yet */
    BOOLEAN           mem_owned;
    TAG               area_tag;      /* Holds the area tag where the subtitles are drawn */
    BOOLEAN           fp_scrollable;
#ifdef FEATURE_ANIMAGIK_V3
    AnimPropsFP       fp_anim_props;
#endif
} GRAPHIC_OBJECT_FP;

int32_t FingerPrint_SetSafeArea(FingerprintSafeArea *fpSafeareaData);
int32_t FingerPrint_Renderer(void);
#ifdef FEATURE_ANIMAGIK_V3
int32_t FingerPrint_Anim_Renderer(void);
void FingerPrint_Anim_Destroy(void);
#endif
int32_t FingerPrint_SetParams(BOOLEAN fpState,void* goTag, void* fpBitmapTag,DavinciRect *fpArea);
#ifdef ENABLE_LP64_SUPPORT
void FingerPrint_GetTagAndPlaneID(uintptr_t* goTag, uintptr_t* PlaneID);
#else
void FingerPrint_GetTagAndPlaneID(int32_t* goTag, int32_t* PlaneID);
#endif /* ENABLE_LP64_SUPPORT */

STATUS daVinciFingerPrintSetSafeArea(FingerprintSafeArea *fpSafeareaData);
STATUS daVinciFingerPrintRender(void);

FpParameters* getFPParameters(void);
GRAPHIC_OBJECT_FP *GuiGetGraphicObject(TAG goTag);












